#include "flint.h"

/* Writes to the terminal; there is nothing sensible to do if it fails. */
void termWrite(const char *buf, int len) {
	if (write(STDOUT_FILENO, buf, len) == -1) return;
}

void die(const char *s) {
	termWrite("\x1b[2J", 4);
	termWrite("\x1b[H", 3);

	perror(s);
	exit(1);
}

void disableRawMode(void) {
	termWrite("\x1b[?1006l\x1b[?1002l", 16);
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios) == -1)
		die("tcsetattr");
}

void enableRawMode(void) {
	if (tcgetattr(STDIN_FILENO, &E.orig_termios) == -1) die("tcgetattr");
	atexit(disableRawMode);

	struct termios raw = E.orig_termios;
	raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
	raw.c_oflag &= ~(OPOST);
	raw.c_cflag |= (CS8);
	raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
	raw.c_cc[VMIN] = 0;
	raw.c_cc[VTIME] = 1;

	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) die("tcsetattr");

	/* mouse reporting: button + drag events, SGR encoding */
	termWrite("\x1b[?1002h\x1b[?1006h", 16);
}
