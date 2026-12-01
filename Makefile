CC=gcc
CFLAGS=-c -Wall -g -pthread
LDFLAGS=-ljpeg -pthread
SOURCES= mandel.c jpegrw.c
OBJECTS=$(SOURCES:.c=.o)
EXECUTABLE=mandel

MOVIE_SOURCES= mandelMovie.c
MOVIE_OBJECTS=$(MOVIE_SOURCES:.c=.o)
MOVIE_EXECUTABLE=mandelMovie

all: $(SOURCES) $(MOVIE_SOURCES) $(EXECUTABLE) $(MOVIE_EXECUTABLE)

# pull in dependency info for *existing* .o files
-include $(OBJECTS:.o=.d)
-include $(MOVIE_OBJECTS:.o=.d)

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(MOVIE_EXECUTABLE): $(MOVIE_OBJECTS)
	$(CC) $(MOVIE_OBJECTS) -lm -o $@

.c.o:
	$(CC) $(CFLAGS) $< -o $@
	$(CC) -MM $< > $*.d

movie:
	ffmpeg -y -i mandel%d.jpg mandel.mpg

clean:
	rm -rf $(OBJECTS) $(MOVIE_OBJECTS) $(EXECUTABLE) $(MOVIE_EXECUTABLE) *.d *.jpg

.PHONY: all clean movie
