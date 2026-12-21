#include "flint.h"

struct editorConfig E;
volatile sig_atomic_t winch_flag = 0;

void initEditor(void) {
	E.cx = 0;
	E.cy = 0;
	E.rx = 0;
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

int main(int argc, char *argv[]) {
	enableRawMode();
	initEditor();
	if (argc >= 2) {
		if (editorOpen(argv[1]) == -1) die("fopen");
	} else {
		/* no file given: start with the explorer open so one can be picked */
		E.fm.visible = 1;
		E.fm.focused = 1;
		editorUpdateLayout();
	}

	while (1) {
		editorRefreshScreen();
		editorProcessKeypress();
	}

	return 0;
}