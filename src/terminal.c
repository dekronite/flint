#include "flint.h"

static void editorHandleResize(void);

static int winch_pipe[2] = {-1, -1};

void termWrite(const char *buf, int len) {
	while (len > 0) {
		ssize_t n = write(STDOUT_FILENO, buf, len);
		if (n == -1) {
			if (errno == EINTR) continue;
			if (errno == EAGAIN) {
				struct pollfd p = { STDOUT_FILENO, POLLOUT, 0 };
				poll(&p, 1, -1);
				continue;
			}
			return;
		}
		buf += n;
		len -= n;
	}
}

#define TERM_ENTER "\x1b[?1049h\x1b[?1002h\x1b[?1006h\x1b[?2004h"
#define TERM_LEAVE "\x1b[?2004l\x1b[?1006l\x1b[?1002l\x1b[?25h\x1b[?1049l"
#define CLEAR_SCREEN "\x1b[m\x1b[H\x1b[2J"

static int entered;

/* Runs once, so a message printed after it is not cleared away again. */
static void leaveScreen(void) {
	if (!entered) return;
	entered = 0;
	termWrite(TERM_LEAVE, sizeof TERM_LEAVE - 1);
	/* the console has no alternate screen to switch back from */
	if (E.console) termWrite(CLEAR_SCREEN, sizeof CLEAR_SCREEN - 1);
}

void die(const char *s) {
	int e = errno;
	leaveScreen();
	errno = e;
	perror(s);
	exit(1);
}

static void handleFatalSignal(int sig) {
	leaveScreen();
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios);
	signal(sig, SIG_DFL);
	raise(sig);
}

static void disableRawMode(void) {
	leaveScreen();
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

	if (pipe(winch_pipe) == -1) die("pipe");
	for (int i = 0; i < 2; i++) {
		fcntl(winch_pipe[i], F_SETFL, O_NONBLOCK);
		fcntl(winch_pipe[i], F_SETFD, FD_CLOEXEC);
	}

	struct sigaction sa;
	sa.sa_handler = handleFatalSignal;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGTERM, &sa, NULL);
	sigaction(SIGHUP, &sa, NULL);
	sigaction(SIGQUIT, &sa, NULL);

	termWrite(TERM_ENTER, sizeof TERM_ENTER - 1);
	entered = 1;
}

static char waitByte(void) {
	struct pollfd p[2] = {
		{ STDIN_FILENO, POLLIN, 0 },
		{ winch_pipe[0], POLLIN, 0 }
	};
	for (;;) {
		if (winch_flag) {
			winch_flag = 0;
			editorHandleResize();
			editorRefreshScreen();
		}
		if (poll(p, 2, -1) == -1) {
			if (errno != EINTR) die("poll");
			continue;
		}
		if (p[1].revents & POLLIN) {
			char drain[16];
			while (read(winch_pipe[0], drain, sizeof drain) > 0);
		}
		if (!p[0].revents) continue;

		char c;
		int nread = read(STDIN_FILENO, &c, 1);
		if (nread == 1) return c;
		if (nread == -1 && errno != EAGAIN && errno != EINTR) die("read");
		if (p[0].revents & (POLLHUP | POLLERR | POLLNVAL)) exit(0);
	}
}

int editorReadKey(void) {
	char c = waitByte();

	if (c == '\0') return MARK_KEY;     /* Ctrl-Space */
	if (c != '\x1b') return (unsigned char)c;

	char first;
	if (read(STDIN_FILENO, &first, 1) != 1) return '\x1b';

	if (first == 'O') {
		char f;
		if (read(STDIN_FILENO, &f, 1) != 1) return '\x1b';
		switch (f) {
			case 'A': return ARROW_UP;
			case 'B': return ARROW_DOWN;
			case 'C': return ARROW_RIGHT;
			case 'D': return ARROW_LEFT;
			case 'H': return HOME_KEY;
			case 'F': return END_KEY;
		}
		return IGNORED_KEY;
	}
	/* some terminals send Alt as a second escape */
	int alt = 0;
	if (first == '\x1b') {
		alt = 1;
		if (read(STDIN_FILENO, &first, 1) != 1) return IGNORED_KEY;
	}
	if (first != '[') return IGNORED_KEY;

	char buf[32];
	int n = 0;
	char final = 0;
	while (n < (int)sizeof(buf) - 1) {
		char ch;
		if (read(STDIN_FILENO, &ch, 1) != 1) return IGNORED_KEY;
		buf[n++] = ch;
		if (ch >= 0x40 && ch <= 0x7e) {
			final = ch;
			break;
		}
	}
	buf[n] = '\0';
	if (!final) return IGNORED_KEY;

	if (buf[0] == '<') {
		int mb, mx, my;
		if ((final != 'M' && final != 'm') ||
				sscanf(buf + 1, "%d;%d;%d", &mb, &mx, &my) != 3)
			return IGNORED_KEY;
		E.mouse_b = mb;
		E.mouse_x = mx;
		E.mouse_y = my;
		E.mouse_press = (final == 'M');
		return MOUSE_EVENT;
	}

	char *semi = strchr(buf, ';');
	int shift = semi && ((atoi(semi + 1) - 1) & 1);
	if (semi && ((atoi(semi + 1) - 1) & 2)) alt = 1;
	int key = IGNORED_KEY;

	switch (final) {
		case 'A': key = ARROW_UP; break;
		case 'B': key = ARROW_DOWN; break;
		case 'C': key = ARROW_RIGHT; break;
		case 'D': key = ARROW_LEFT; break;
		case 'H': key = HOME_KEY; break;
		case 'F': key = END_KEY; break;
		case 'Z': return SHIFT_TAB;
		case '~':
			switch (atoi(buf)) {
				case 1: case 7: key = HOME_KEY; break;
				case 3: return DEL_KEY;
				case 4: case 8: key = END_KEY; break;
				case 5: key = PAGE_UP; break;
				case 6: key = PAGE_DOWN; break;
				case 200: return PASTE_START;
			}
	}
	if (alt && (key == ARROW_UP || key == ARROW_DOWN))
		return key == ARROW_UP ? ALT_UP : ALT_DOWN;
	if (!shift) return key;

	switch (key) {
		case ARROW_UP: return SHIFT_UP;
		case ARROW_DOWN: return SHIFT_DOWN;
		case ARROW_LEFT: return SHIFT_LEFT;
		case ARROW_RIGHT: return SHIFT_RIGHT;
		case HOME_KEY: return SHIFT_HOME;
		case END_KEY: return SHIFT_END;
		case PAGE_UP: return SHIFT_PAGE_UP;
		case PAGE_DOWN: return SHIFT_PAGE_DOWN;
	}
	return key;
}

static int getCursorPosition(int *rows, int *cols) {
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
	int e = errno;
	winch_flag = 1;
	if (write(winch_pipe[1], "w", 1) == -1) {
	}
	errno = e;
}

void editorUpdateLayout(void) {
	E.helprows = (E.termrows >= FLINT_HELP_MIN_TERMROWS) ? FLINT_HELP_ROWS : 0;
	E.screenrows = E.termrows - 2 - E.helprows;
	if (E.screenrows < 1) E.screenrows = 1;

	if (E.fm.visible && E.termcols < FM_MIN_WIDTH + FM_MIN_EDITOR_COLS + 1) {
		E.fm.visible = 0;
		E.fm.focused = 0;
		editorSetStatusMessage("Terminal too narrow for the explorer");
	}

	int maxw = E.termcols - FM_MIN_EDITOR_COLS - 1;
	if (maxw < FM_MIN_WIDTH) maxw = FM_MIN_WIDTH;
	if (E.fm.width > maxw) E.fm.width = maxw;
	if (E.fm.width < FM_MIN_WIDTH) E.fm.width = FM_MIN_WIDTH;

	winLayout(E.fm.visible ? E.fm.width + 1 : 0);
}

static void editorHandleResize(void) {
	struct winsize ws;
	if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0 || ws.ws_row == 0) return;
	E.termrows = ws.ws_row;
	E.termcols = ws.ws_col;
	editorUpdateLayout();
	imageInvalidate();
	winRedraw();
	termWrite("\x1b[2J", 4);
}