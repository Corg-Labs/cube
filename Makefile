CC     = gcc
CFLAGS = -O3 -Wall
LDLIBS = -lm
SDL    = $(shell sdl2-config --cflags --libs)

cube: cube.c
	$(CC) $(CFLAGS) cube.c -o cube $(SDL) $(LDLIBS)

run: cube
	./cube

clean:
	rm -f cube

.PHONY: run clean
