CC      ?= cc
CFLAGS  ?= -Wall -Wextra -pedantic -O2
TARGET  := flint

SRCS    := $(wildcard *.c)

all: $(TARGET)

$(TARGET): $(SRCS) flint.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean