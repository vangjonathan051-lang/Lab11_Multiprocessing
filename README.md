# Lab11_Multiprocessing
command lines:
make
./mandel 
to make one .jpg
list of opperations:
printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-o <file>   Set output file. (default=mandel.bmp)\n");
	printf("-h          Show this help text.\n");

./mandelMovie to make 50 .jpgs or more
   printf("-n <procs>  Max simultaneous child processes (default=1)\n");
    printf("-f <frames> Number of frames (default=50)\n");
    printf("-x <coord>  X center of zoom (default=-0.743643887037151)\n");
    printf("-y <coord>  Y center of zoom (default=0.131825904205330)\n");
    printf("-s <scale>  Starting scale (default=4)\n");
    printf("-e <scale>  Ending scale (default=0.0001)\n");
    printf("-m <max>    Max iterations per point (default=1000)\n");
    printf("-W <pixels> Image width (default=500)\n");
    printf("-H <pixels> Image height (default=500)\n");
    printf("-h          Show this help\n");

    then use:
    make movie
    to make a .mpg
