#include "flint.h"

struct editorConfig E;
volatile sig_atomic_t winch_flag = 0;

static void initEditor(void) {
	E.wantrx = -1;
	const char *term = getenv("TERM");
	E.nerd = !getenv("FLINT_PLAIN") && !(term && !strcmp(term, "linux"));
	E.fm.width = FM_DEFAULT_WIDTH;

	if (getWindowSize(&E.termrows, &E.termcols) == -1) die("getWindowSize");
	E.screencols = E.termcols;

	struct sigaction sa;
	sa.sa_handler = handleSigwinch;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGWINCH, &sa, NULL);

	bufInit();
	winInit();
	fmSetRoot(".");
	editorUpdateLayout();
}

static int inputPending(void) {
	struct pollfd p = { STDIN_FILENO, POLLIN, 0 };
	return poll(&p, 1, 0) > 0;
}

static long long nowMs(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

int main(int argc, char *argv[]) {
	enableRawMode();
	initEditor();
	int files = 0;
	for (int i = 1; i < argc; i++) {
		struct stat st;
		if (stat(argv[i], &st) == 0 && S_ISDIR(st.st_mode)) {
			fmSetRoot(argv[i]);
			E.fm.visible = 1;
		} else {
			if (bufOpen(argv[i]) == -1) die(argv[i]);
			files++;
		}
	}
	bufSwitch(0);
	if (files == 0) {
		E.fm.visible = 1;
		E.fm.focused = 1;
	}
	editorUpdateLayout();

	long long last = 0;
	while (1) {
		long long now = nowMs();
		if (!inputPending() || now - last > 100) {
			bracketsMark();
			editorRefreshScreen();
			bracketsRestore();
			last = now;
		}
		editorProcessKeypress();
	}

	return 0;
}