/*
  Name:       Jonathan Vang
  Assignment: CPE 2600 Lab 12 - Multithreading

  Lab 12 change: compute_image() now splits the image into horizontal
  bands and gives each band to its own pthread (-t option, 1 to 20).
*/
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include "jpegwr.h"

#define MIN_THREADS 1
#define MAX_THREADS 20

// Everything one thread needs to compute its band of the image.
// A pthread function takes a single void* argument, so we pack the
// variables into this struct and pass a pointer to it.
typedef struct {
	imgRawImage *img;   // shared image (threads write to different pixels)
	double xmin, xmax;  // math-plane range covered by the WHOLE image
	double ymin, ymax;
	int max;            // max iterations per point
	int row_start;      // first pixel row this thread computes (inclusive)
	int row_end;        // last pixel row this thread computes (exclusive)
} thread_args;

// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static void compute_image( imgRawImage *img, double xmin, double xmax,
									double ymin, double ymax, int max,
									int num_threads );
static void *compute_rows( void *arg );
static void show_help();


int main( int argc, char *argv[] )
{
	int c;   // int (not char) so getopt's -1 works on every platform

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = "mandel.jpg";
	double xcenter = 0;
	double ycenter = 0;
	double xscale = 4;
	double yscale = 0; // calc later
	int    image_width = 1000;
	int    image_height = 1000;
	int    max = 1000;
	int    num_threads = 1;   // Lab 12: threads used to compute this image

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:t:h"))!=-1) {
		switch(c)
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 'o':
				outfile = optarg;
				break;
			case 't':
				num_threads = atoi(optarg);
				break;
			case 'h':
				show_help();
				exit(1);
				break;
		}
	}

	// Keep the thread count inside the supported range (1 to 20).
	if (num_threads < MIN_THREADS) num_threads = MIN_THREADS;
	if (num_threads > MAX_THREADS) num_threads = MAX_THREADS;

	// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
	yscale = xscale / image_width * image_height;

	// Display the configuration of the image.
	printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d threads=%d outfile=%s\n",xcenter,ycenter,xscale,yscale,max,num_threads,outfile);

	// Create a raw image of the appropriate size.
	imgRawImage* img = initRawImage(image_width,image_height);

	// Fill it with a black
	setImageCOLOR(img,0);

	// Compute the Mandelbrot image
	compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max,num_threads);

	// Save the image in the stated file.
	storeJpegImageFile(img,outfile);

	// free the mallocs
	freeRawImage(img);

	return 0;
}




/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
}

/*
Thread function: compute the pixel rows [row_start, row_end) of the image.
Each thread works on its own rows, so no two threads ever write the same
pixel and no locks are needed (Mandelbrot is "embarrassingly parallel").
Returns NULL (required pthread signature).
*/
void *compute_rows( void *arg )
{
	thread_args *a = (thread_args *)arg;

	int width = a->img->width;
	int height = a->img->height;

	for(int j = a->row_start; j < a->row_end; j++) {

		for(int i = 0; i < width; i++) {

			// Determine the point in x,y space for that pixel.
			double x = a->xmin + i*(a->xmax - a->xmin)/width;
			double y = a->ymin + j*(a->ymax - a->ymin)/height;

			// Compute the iterations at that point.
			int iters = iterations_at_point(x, y, a->max);

			// Set the pixel in the bitmap.
			setPixelCOLOR(a->img, i, j, iteration_to_color(iters, a->max));
		}
	}

	return NULL;
}

/*
Compute an entire Mandelbrot image, writing each point to the given bitmap.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max".
The rows of the image are split into num_threads bands; one pthread
computes each band, and this function joins them all before returning.
*/

void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int num_threads )
{
	int height = img->height;

	// Never use more threads than there are rows.
	if (num_threads > height) num_threads = height;
	if (num_threads < 1) num_threads = 1;

	pthread_t threads[MAX_THREADS];
	thread_args args[MAX_THREADS];
	int started[MAX_THREADS] = {0};

	// Split rows as evenly as possible: the first (height % n) threads
	// get one extra row.
	int base = height / num_threads;
	int extra = height % num_threads;
	int row = 0;

	for (int t = 0; t < num_threads; t++) {
		int rows_for_this = base + (t < extra ? 1 : 0);

		args[t].img = img;
		args[t].xmin = xmin;
		args[t].xmax = xmax;
		args[t].ymin = ymin;
		args[t].ymax = ymax;
		args[t].max = max;
		args[t].row_start = row;
		args[t].row_end = row + rows_for_this;
		row += rows_for_this;

		// Start the thread. If it cannot be created, fall back to
		// computing that band here in the main thread so the image
		// is still complete.
		if (pthread_create(&threads[t], NULL, compute_rows, &args[t]) == 0) {
			started[t] = 1;
		} else {
			fprintf(stderr, "mandel: pthread_create failed, computing band %d in main thread\n", t);
			compute_rows(&args[t]);
		}
	}

	// Wait for every thread to finish before the image is saved.
	for (int t = 0; t < num_threads; t++) {
		if (started[t]) {
			pthread_join(threads[t], NULL);
		}
	}
}


/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/
int iteration_to_color( int iters, int max )
{
	int color = 0xFFFFFF*iters/(double)max;
	return color;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-t <threads> Number of threads used to compute the image, 1 to 20. (default=1)\n");
	printf("-o <file>   Set output file. (default=mandel.jpg)\n");
	printf("-h          Show this help text.\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100 -t 4\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}