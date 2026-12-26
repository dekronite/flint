#include "flint.h"

struct editorConfig E;
volatile sig_atomic_t winch_flag = 0;

static void initEditor(void) {
	E.wantrx = -1;
	const char *term = getenv("TERM");
	E.console = term && !strcmp(term, "linux");
	E.nerd = !getenv("FLINT_PLAIN") && !E.console;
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

static int isFolder(const char *path) {
	struct stat st;
	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Opens the folder first, then the files, which are still named relative to
 * where flint was started. Returns how many files there were. */
static int openArgs(int argc, char *argv[]) {
	const char *folder = NULL;
	for (int i = 1; i < argc; i++)
		if (isFolder(argv[i])) folder = argv[i];

	char launch[PATH_MAX] = "";
	if (folder) {
		if (!getcwd(launch, sizeof launch)) launch[0] = '\0';
		fmSetRoot(folder);
		E.fm.visible = 1;
	}

	int files = 0;
	for (int i = 1; i < argc; i++) {
		char full[PATH_MAX * 2];
		if (launch[0] && argv[i][0] != '/')
			snprintf(full, sizeof full, "%s/%s", launch, argv[i]);
		else
			snprintf(full, sizeof full, "%s", argv[i]);
		if (isFolder(full)) continue;

		const char *name = folder && E.fm.root ? pathWithin(full, E.fm.root) : full;
		if (bufOpen(name) == -1) die(argv[i]);
		files++;
	}
	return files;
}

int main(int argc, char *argv[]) {
	/* report a missing folder before taking over the terminal */
	for (int i = 1; i < argc; i++) {
		struct stat st;
		size_t n = strlen(argv[i]);
		if (n && argv[i][n - 1] == '/' && stat(argv[i], &st) == -1) {
			fprintf(stderr, "flint: %s: %s\n", argv[i], strerror(errno));
			return 1;
		}
	}

	enableRawMode();
	initEditor();
	int files = openArgs(argc, argv);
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