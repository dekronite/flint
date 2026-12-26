CC      ?= cc
CFLAGS  ?= -Wall -Wextra -pedantic -O2
TARGET  := flint

SRCS    := $(wildcard src/*.c)

all: $(TARGET)

$(TARGET): $(SRCS) src/flint.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

test: $(TARGET)
	PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -v

clean:
	rm -f $(TARGET)

.PHONY: all clean test