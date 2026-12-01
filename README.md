CPE 2600 Systems Programming – Labs 11 & 12: Mandelbrot Multiprocessing and Multithreading

Name: <YOUR NAME>
Assignment: Lab 11 (Multiprocessing) and Lab 12 (Multithreading)
Section: <YOUR SECTION>

Files
File	Purpose
mandel.c, jpegrw.c, jpegrw.h	Draws one Mandelbrot image (-t splits the work across threads)
mandelmovie.c	Runs mandel once per frame using child processes (-n)
Makefile	make builds both programs, make movie builds the video, make clean cleans up
benchmark.sh	Times every threads × processes combination (Lab 12)
mandel.mpg	The finished movie
Build and run
make
./mandelmovie -n 5 -t 4        # 5 processes at once, 4 threads in each
make movie                     # ffmpeg -i mandel%d.jpg mandel.mpg

mandelmovie options: -n processes, -t threads per process, -f frames (default 50), -x -y zoom point, -s start scale, -e end scale, -m max iterations, -W -H image size, -h help. The movie zooms into the Mandelbrot set at x = -0.743643887037151, y = 0.131825904205330.

Lab 11 – Multiprocessing
Implementation overview

mandelmovie reads its options with getopt, then loops over the 50 frames. For each frame it computes a scale that shrinks geometrically from 4 to 0.0001 (a smooth, constant-rate zoom), builds the output name (mandel1.jpg … mandel50.jpg), then calls fork(). The child replaces itself with the unchanged mandel program using execl() and draws one image. A counter tracks how many children are alive; once it reaches -n, the parent blocks in wait() until one finishes before starting the next frame. After the last frame the parent keeps calling wait() until every child is done. Because each frame is independent, no pipes are needed.

Runtime vs. processes
runtime for 50 frames vs. number of processes
Processes (N)	Time (s)	
1	            31.70
2	            14.50
5	            7.02
10	            3.84
20	            3.48	



Discussion

More processes do not always speed things up. The time falls steeply from 1 to 10 processes (31.7 s to 3.84 s) and then almost stops improving: going from 10 to 20 processes saves only 0.36 s. The test machine reports 14 logical processors (nproc), so once about 14 children are running, every processor is busy and extra children can only wait their turn. The 2-process result is slightly better than a perfect halving (14.5 s vs. 15.85 s), which is most likely run-to-run variation or CPU boost behavior rather than a real superlinear effect. Efficiency (speedup divided by processes) drops from about 0.9 at 5 processes to about 0.46 at 20.
![Process graph](image-1.png)

Lab 12 – Multithreading
Implementation overview

mandel has a new -t <threads> option (1 to 20, default 1). compute_image() splits the image rows into -t horizontal bands (any leftover rows go to the first few bands) and starts one pthread per band with pthread_create(). Each thread runs compute_rows(), which contains the original pixel loops limited to that thread's rows. A thread_args struct carries each thread's variables (shared image, coordinate range, max iterations, first and last row), because a pthread function accepts only one void * argument. The main thread calls pthread_join() on every thread before the image is saved. No locks are needed: each thread writes only its own pixels, so Mandelbrot is "embarrassingly parallel". The image is identical for any thread count. mandelmovie gained a -t option that it forwards to every mandel child, so -n and -t combine. All Lab 11 features are unchanged.
Threads per process with 4 processes running:

Runtime vs. threads (4 processes)
Threads (T)	Time (s)	Speedup vs. 1 thread
1	        8.41	
2	        5.59	
5	        3.51	
10	        3.49	
20	        3.40	

Discussion

Which technique impacted runtime more, multithreading or multiprocessing? In these measurements multiprocessing produced the largest overall change: from the 1-process, 1-thread baseline of 31.7 s down to 3.48 s with 20 processes, a 9.1× speedup. Adding threads to 4 processes improved 8.41 s to 3.40 s (2.5×), but that comparison starts from a run that was already using four processors, so there was less room left to improve. Processes likely have the edge for two reasons. First, the parent hands out whole frames dynamically, so whenever a child finishes, the next frame starts and processors stay busy even though frames take different amounts of time. Second, threads split each image into fixed bands; the middle rows of the Mandelbrot image need many more iterations than the edge rows, so some threads finish early and sit idle. Creating the image and writing the JPEG also remain single-threaded work in each process. Threads are cheaper to start than processes, but for frames that take about a second each, start-up cost is small compared with the computation.
![Threads graph](image.png)