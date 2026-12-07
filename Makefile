# Re:Lost Silver runner.  Native:  make        Cross (aarch64): make CROSS=aarch64-linux-gnu-
CROSS ?=
CC := $(CROSS)gcc
CFLAGS ?= -O2 -w
SRC := src/rt.c src/win.c src/audio.c
SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS := $(shell sdl2-config --libs 2>/dev/null)
all: lostsilver
lostsilver: $(SRC) src/main_sdl.c src/*.c src/*.h third_party/stb_vorbis.c third_party/stb_image.h
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -Isrc -rdynamic -g1 -o $@ src/rt.c src/win.c src/audio.c src/main_sdl.c $(SDL_LIBS) -lbz2 -lm
test: lostsilver_test
lostsilver_test: $(SRC) src/main_test.c src/*.c src/*.h
	$(CC) $(CFLAGS) -Isrc -o $@ src/rt.c src/win.c src/audio_stub.c src/main_test.c -lbz2 -lm
clean:
	rm -f lostsilver lostsilver_test
