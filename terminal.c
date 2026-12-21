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

int editorReadKey(void) {
	int nread;
	char c;
	while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
		if (nread == -1 && errno != EAGAIN && errno != EINTR) die("read");
		if (winch_flag) {
			winch_flag = 0;
			editorHandleResize();
			editorRefreshScreen();
		}
	}

	if (c == '\x1b') {
		char seq[3];

		if (read(STDIN_FILENO, &seq[0], 1) != 1) return '\x1b';
		if (read(STDIN_FILENO, &seq[1], 1) != 1) return '\x1b';

		if (seq[0] == '[') {
			if (seq[1] == '<') {
				char mbuf[32];
				int mi = 0;
				char mfinal = 0;
				while (mi < (int)sizeof(mbuf) - 1) {
					if (read(STDIN_FILENO, &mbuf[mi], 1) != 1) break;
					if (mbuf[mi] == 'M' || mbuf[mi] == 'm') {
						mfinal = mbuf[mi];
						break;
					}
					mi++;
				}
				mbuf[mi] = '\0';
				int mb, mx, my;
				if (!mfinal || sscanf(mbuf, "%d;%d;%d", &mb, &mx, &my) != 3)
					return '\x1b';
				E.mouse_b = mb;
				E.mouse_x = mx;
				E.mouse_y = my;
				E.mouse_press = (mfinal == 'M');
				return MOUSE_EVENT;
			} else if (seq[1] >= '0' && seq[1] <= '9') {
				if (read(STDIN_FILENO, &seq[2], 1) != 1) return '\x1b';
				if (seq[2] == '~') {
					switch (seq[1]) {
						case '1': return HOME_KEY;
						case '3': return DEL_KEY;
						case '4': return END_KEY;
						case '5': return PAGE_UP;
						case '6': return PAGE_DOWN;
						case '7': return HOME_KEY;
						case '8': return END_KEY;
					}
				}
			} else {
				switch (seq[1]) {
					case 'A': return ARROW_UP;
					case 'B': return ARROW_DOWN;
					case 'C': return ARROW_RIGHT;
					case 'D': return ARROW_LEFT;
					case 'H': return HOME_KEY;
					case 'F': return END_KEY;
				}
			}
		} else if (seq[0] == 'O') {
			switch (seq[1]) {
				case 'H': return HOME_KEY;
				case 'F': return END_KEY;
			}
		}

		return '\x1b';
	} else {
		return c;
	}
}

int getCursorPosition(int *rows, int *cols) {
	char buf[32];
	unsigned int i = 0;

	if (write(STDOUT_FILENO, "\x1b[6n", 4) != 4) return -1;

	while (i < sizeof(buf) - 1) {
		if (read(STDIN_FILENO, &buf[i], 1) != 1) break;
		if (buf[i] == 'R') break;
		i++;
	}
	buf[i] = '\0';

	if (buf[0] != '\x1b' || buf[1] != '[') return -1;
	if (sscanf(&buf[2], "%d;%d", rows, cols) != 2) return -1;

	return 0;
}

int getWindowSize(int *rows, int *cols) {
	struct winsize ws;

	if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
		if (write(STDOUT_FILENO, "\x1b[999C\x1b[999B", 12) != 12) return -1;
		return getCursorPosition(rows, cols);
	} else {
		*cols = ws.ws_col;
		*rows = ws.ws_row;
		return 0;
	}
}

void handleSigwinch(int sig) {
	(void)sig;
	winch_flag = 1;
}

/* Works out how the terminal is split up: vertically between the text
 * area and the bottom bars, horizontally between the sidebar and the text
 * area. E.screenrows / E.screencols are always the size available to the
 * editor. */
void editorUpdateLayout(void) {
	/* bottom: status bar + message bar, plus the shortcut rows if they fit */
	E.helprows = (E.termrows >= FLINT_HELP_MIN_TERMROWS) ? FLINT_HELP_ROWS : 0;
	E.screenrows = E.termrows - 2 - E.helprows;

	if (E.fm.visible && E.termcols < FM_MIN_WIDTH + FM_MIN_EDITOR_COLS + 1) {
		E.fm.visible = 0;
		E.fm.focused = 0;
		editorSetStatusMessage("Terminal too narrow for the explorer");
	}

	int maxw = E.termcols - FM_MIN_EDITOR_COLS - 1;
	if (maxw < FM_MIN_WIDTH) maxw = FM_MIN_WIDTH;
	if (E.fm.width > maxw) E.fm.width = maxw;
	if (E.fm.width < FM_MIN_WIDTH) E.fm.width = FM_MIN_WIDTH;

	E.xoff = E.fm.visible ? E.fm.width + 1 : 0;
	E.screencols = E.termcols - E.xoff;
	if (E.screencols < 1) E.screencols = 1;
}

void editorHandleResize(void) {
	struct winsize ws;
	if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) return;
	E.termrows = ws.ws_row;
	E.termcols = ws.ws_col;
	editorUpdateLayout();
	termWrite("\x1b[2J", 4);
}