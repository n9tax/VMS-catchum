# Makefile - POSIX/Unix development build for VAX Catchum.
# The real target is OpenVMS/VAX (see BUILD.COM); this build is for testing
# the game logic on a modern Unix box.
#
#   make        build ./catchum
#   make run
#   make clean

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra -std=c89 -pedantic
SRCDIR   = src

GAME_SRC = $(SRCDIR)/game.c $(SRCDIR)/maze.c $(SRCDIR)/term.c \
           $(SRCDIR)/score.c $(SRCDIR)/scorefile.c $(SRCDIR)/notify_posix.c \
           $(SRCDIR)/config.c $(SRCDIR)/plat_posix.c
CONF_SRC = $(SRCDIR)/catconf.c $(SRCDIR)/config.c

all: catchum catconf

catchum: $(GAME_SRC) $(SRCDIR)/catchum.h $(SRCDIR)/term.h $(SRCDIR)/plat.h
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $@ $(GAME_SRC)

catconf: $(CONF_SRC) $(SRCDIR)/catchum.h
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $@ $(CONF_SRC)

run: catchum
	./catchum

clean:
	rm -f catchum catconf

.PHONY: all run clean
