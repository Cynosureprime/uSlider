VERSION=1.3

CC      ?= gcc
CC_WIN  ?= x86_64-w64-mingw32-gcc
CC_FUZZ ?= afl-clang-lto

CFLAGS_COMMON = -Wall -Wextra -O3 -mssse3
CFLAGS        = $(CFLAGS_COMMON) -s
CFLAGS_WIN    = $(CFLAGS) -D_WINDOWS
CFLAGS_FUZZ   = $(CFLAGS_COMMON) -ggdb

TMPDIR=/tmp/uslider-$(VERSION)

all: uslider

win: uslider.exe

clean:
	rm -f uslider uslider.exe uslider.fuzz uslider-$(VERSION).zip

fuzz: uslider.fuzz

uslider: main.c utf8.c
	$(CC) $(CFLAGS) -o $@ $^

uslider.exe: main.c utf8.c
	$(CC_WIN) $(CFLAGS_WIN) -o $@ $^

uslider.fuzz: main.c utf8.c
	$(CC_FUZZ) $(CFLAGS_FUZZ) -o $@ $^

release: clean uslider win
	mkdir -p $(TMPDIR)
	cp uslider uslider.exe $(TMPDIR)
	7z a uslider-$(VERSION).zip $(TMPDIR)