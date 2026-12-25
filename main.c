#include "flint.h"

struct editorConfig E;
volatile sig_atomic_t winch_flag = 0;

void initEditor(void) {
	E.cx = 0;
	E.cy = 0;
	E.rx = 0;
	E.wantrx = -1;
	E.rowoff = 0;
	E.coloff = 0;
	E.numrows = 0;
	E.row = NULL;
	E.dirty = 0;
	E.filename = NULL;
	E.statusmsg[0] = '\0';
	E.statusmsg_time = 0;
	E.syntax = NULL;
	E.abspath = NULL;
	E.xoff = 0;
	E.linenum = LINES_OFF;
	E.gutter = 0;
	E.helprows = 0;
	E.help_ctx = HELP_EDITOR;
	const char *term = getenv("TERM");
	E.nerd = !getenv("FLINT_PLAIN") && !(term && !strcmp(term, "linux"));

	E.fm.visible = 0;
	E.fm.focused = 0;
	E.fm.width = FM_DEFAULT_WIDTH;
	E.fm.dragging = 0;
	E.fm.show_hidden = 0;
	E.fm.root = NULL;
	E.fm.entries = NULL;
	E.fm.count = 0;
	E.fm.cursor = 0;
	E.fm.scroll = 0;
	E.fm.pending = NULL;

	if (getWindowSize(&E.termrows, &E.termcols) == -1) die("getWindowSize");
	E.screencols = E.termcols;

	struct sigaction sa;
	sa.sa_handler = handleSigwinch;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGWINCH, &sa, NULL);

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
	struct stat st;
	if (argc >= 2 && stat(argv[1], &st) == 0 && S_ISDIR(st.st_mode)) {
		fmSetRoot(argv[1]);
		E.fm.visible = 1;
		E.fm.focused = 1;
		editorUpdateLayout();
	} else if (argc >= 2) {
		if (editorOpen(argv[1]) == -1) {
			if (errno != ENOENT) die(argv[1]);
			free(E.filename);
			E.filename = strdup(argv[1]);
			editorUpdateAbsPath();
			editorSelectSyntaxHighlight();
			editorSetStatusMessage("New file");
		}
	} else {
		E.fm.visible = 1;
		E.fm.focused = 1;
		editorUpdateLayout();
	}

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