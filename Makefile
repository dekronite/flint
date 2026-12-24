CC      ?= cc
CFLAGS  ?= -Wall -Wextra -pedantic -O2
TARGET  := flint

SRCS    := main.c terminal.c syntax.c row.c edit.c fileio.c find.c replace.c abuf.c \
           output.c input.c fm.c fm_ui.c undo.c image.c

all: $(TARGET)

$(TARGET): $(SRCS) flint.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean