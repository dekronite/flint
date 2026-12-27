#include "flint.h"

#define QUICK_MAX_FILES 20000
#define QUICK_MAX_DEPTH 32
#define QUICK_ROWS 10

struct match {
	const char *path;
	int score;
};

static char **files;
static int nfiles, capfiles;
static struct match *matches;
static int nmatches, selected, scroll;
static char query[256];
static int active;
static int boxleft, boxrows;     /* where the list was last drawn */

int quickActive(void) {
	return active;
}

/* Collects the files under dir, a path relative to the open folder ("" for
 * the folder itself). Links to folders are not followed. */
static void scan(const char *dir, int depth) {
	DIR *d = opendir(*dir ? dir : ".");
	if (!d) return;
	struct dirent *de;
	while (nfiles < QUICK_MAX_FILES && (de = readdir(d)) != NULL) {
		const char *name = de->d_name;
		if (!strcmp(name, ".") || !strcmp(name, "..") || !strcmp(name, ".git"))
			continue;

		char path[PATH_MAX];
		int n = snprintf(path, sizeof(path), "%s%s%s", dir, *dir ? "/" : "", name);
		if (n >= (int)sizeof(path)) continue;

		struct stat st;
		if (lstat(path, &st) == -1) continue;
		if (S_ISDIR(st.st_mode)) {
			if (depth < QUICK_MAX_DEPTH) scan(path, depth + 1);
			continue;
		}
		if (S_ISLNK(st.st_mode) && stat(path, &st) == -1) continue;
		if (!S_ISREG(st.st_mode)) continue;

		if (nfiles == capfiles) {
			capfiles = capfiles ? capfiles * 2 : 256;
			files = realloc(files, sizeof(*files) * capfiles);
			if (!files) die("realloc");
		}
		if (!(files[nfiles] = strdup(path))) die("strdup");
		nfiles++;
	}
	closedir(d);
}

/* Scores query as a subsequence of s from start, or -1. Runs of letters and
 * letters that begin a word count for more. */
static int fuzzy(const char *s, const char *start) {
	int score = 0, last = -2;
	const char *q = query;
	for (int i = start - s; s[i] && *q; i++) {
		if (tolower((unsigned char)s[i]) != tolower((unsigned char)*q)) continue;
		score += 1;
		if (i == last + 1) score += 8;
		if (i == 0 || strchr("/_-. ", s[i - 1])) score += 10;
		last = i;
		q++;
	}
	return *q ? -1 : score;
}

static int compare(const void *a, const void *b) {
	const struct match *x = a, *y = b;
	if (x->score != y->score) return y->score - x->score;
	size_t lx = strlen(x->path), ly = strlen(y->path);
	if (lx != ly) return lx < ly ? -1 : 1;
	return strcmp(x->path, y->path);
}

static void filter(void) {
	nmatches = 0;
	for (int i = 0; i < nfiles; i++) {
		const char *path = files[i];
		const char *slash = strrchr(path, '/');
		/* a match inside the file name beats one spread over folders */
		int score = fuzzy(path, slash ? slash + 1 : path);
		if (score >= 0) score += 1000;
		else score = fuzzy(path, path);
		if (score < 0) continue;
		matches[nmatches].path = path;
		matches[nmatches].score = *query ? score : 0;
		nmatches++;
	}
	qsort(matches, nmatches, sizeof(*matches), compare);
	selected = scroll = 0;
}

static void drawLine(struct abuf *ab, int y, const char *colours,
					 const char *lead, const char *text) {
	int width = E.termcols - boxleft;
	editorMoveTo(ab, y, boxleft);
	abAppendStr(ab, colours);
	int used = abAppendText(ab, lead, width);
	used += abAppendText(ab, text, width - used);
	abPad(ab, used, width);
	abAppendStr(ab, "\x1b[m");
}

/* Draws the box over the top of the editor area and leaves the cursor after
 * the query. */
void quickDraw(struct abuf *ab) {
	boxleft = E.fm.visible ? E.fm.width + 1 : 0;
	boxrows = E.termrows - 2 - E.helprows;
	if (boxrows > QUICK_ROWS) boxrows = QUICK_ROWS;

	if (selected < scroll) scroll = selected;
	if (selected >= scroll + boxrows) scroll = selected - boxrows + 1;

	drawLine(ab, 0, "\x1b[1;38;5;252;48;5;240m", " > ", query);
	for (int i = 0; i < boxrows; i++) {
		if (scroll + i < nmatches)
			drawLine(ab, 1 + i, scroll + i == selected
						 ? "\x1b[38;5;235;48;5;110m" : "\x1b[38;5;252;48;5;236m",
					 "   ", matches[scroll + i].path);
		else if (i == 0)
			drawLine(ab, 1, "\x1b[38;5;246;48;5;236m", "   ", "No matching files");
		else
			break;
	}

	int x = boxleft + 3 + utf8Cols(query);
	editorMoveTo(ab, 0, x < E.termcols ? x : E.termcols - 1);
	abAppendStr(ab, "\x1b[?25h");
}

static void move(int by) {
	selected += by;
	if (selected >= nmatches) selected = nmatches - 1;
	if (selected < 0) selected = 0;
}

/* Returns 1 to open the selected file, -1 to close the box, 0 to go on. */
static int mouse(void) {
	if (E.mouse_b & 64) {
		if ((E.mouse_b & 3) < 2) move((E.mouse_b & 3) ? 1 : -1);
		return 0;
	}
	if (!E.mouse_press || (E.mouse_b & 35)) return 0;

	int x = E.mouse_x - 1, y = E.mouse_y - 1;
	if (x < boxleft || y > boxrows) return -1;
	if (y == 0 || scroll + y - 1 >= nmatches) return 0;
	selected = scroll + y - 1;
	return 1;
}

static int run(void) {
	int len = 0;
	for (;;) {
		editorRefreshScreen();
		int c = editorReadKey();
		if (c == '\x1b') return -1;
		if (c == '\r') {
			if (nmatches) return 1;
		} else if (c == ARROW_UP) {
			move(-1);
		} else if (c == ARROW_DOWN) {
			move(1);
		} else if (c == PAGE_UP) {
			move(-boxrows);
		} else if (c == PAGE_DOWN) {
			move(boxrows);
		} else if (c == BACKSPACE || c == CTRL_KEY('h') || c == DEL_KEY) {
			if (!len) continue;
			do len--; while (len && UTF8_CONT(query[len]));
			query[len] = '\0';
			filter();
		} else if (c >= 32 && c < 256) {
			if (len == (int)sizeof(query) - 1) continue;
			query[len++] = c;
			query[len] = '\0';
			filter();
		} else if (c == MOUSE_EVENT) {
			int done = mouse();
			if (done) return done;
		} else if (c == PASTE_START) {
			editorBracketedPaste(0);
		}
	}
}

/* Lets the user pick a file from the open folder by typing parts of its name. */
void quickOpen(void) {
	nfiles = 0;
	query[0] = '\0';
	scan("", 0);
	matches = malloc(sizeof(*matches) * (nfiles ? nfiles : 1));
	if (!matches) die("malloc");
	filter();

	active = 1;
	E.help_ctx = HELP_PROMPT;
	editorSetStatusMessage("");
	int open = run() == 1;
	E.help_ctx = HELP_EDITOR;
	active = 0;
	winRedraw();
	termWrite("\x1b[2J", 4);

	if (open) {
		const char *path = matches[selected].path;
		if (bufOpen(path) == -1)
			editorSetStatusMessage("Can't open %.50s: %s", path, strerror(errno));
		else
			E.fm.focused = 0;
	}

	free(matches);
	matches = NULL;
	for (int i = 0; i < nfiles; i++) free(files[i]);
	nfiles = 0;
}
