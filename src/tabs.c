#include "flint.h"

#define TAB_NAME_MAX 24
#define TAB_BG 236

/* where each tab was last drawn, for clicks */
static struct {
	int from, to, buf;
} hit[64];
static int nhit;

int tabsShown(void) {
	return bufCount() > 1;
}

static const char *baseName(const char *path) {
	const char *slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

/* The file name alone, unless another tab has the same one. */
static const char *tabName(int i) {
	const char *name = bufName(i);
	if (!name) return "[No Name]";
	const char *base = baseName(name);
	for (int j = 0; j < bufCount(); j++) {
		const char *other = bufName(j);
		if (j != i && other && !strcmp(base, baseName(other))) return name;
	}
	return base;
}

static int tabWidth(int i) {
	int cols = utf8Cols(tabName(i));
	if (cols > TAB_NAME_MAX) cols = TAB_NAME_MAX;
	return cols + 2 + (bufDirty(i) ? 2 : 0);
}

/* Draws the tabs on the top line from column left to the right edge. */
void tabsDraw(struct abuf *ab, int left) {
	nhit = 0;
	int room = E.termcols - left;
	if (room <= 0) return;

	/* start late enough that the current tab fits */
	int first = 0, used = 0;
	for (int i = 0; i <= bufCurrent(); i++) used += tabWidth(i);
	while (first < bufCurrent() && used > room) used -= tabWidth(first++);

	editorMoveTo(ab, 0, left);
	int col = 0;
	for (int i = first; i < bufCount() && col < room; i++) {
		int cur = (i == bufCurrent());
		int from = col;
		char seq[48];
		snprintf(seq, sizeof(seq), "\x1b[0;%s38;5;%d;48;5;%dm",
				 cur ? "1;" : "", cur ? 235 : 246, cur ? 110 : TAB_BG);
		abAppendStr(ab, seq);

		abAppend(ab, " ", 1);
		col++;
		int max = room - col;
		if (max > TAB_NAME_MAX) max = TAB_NAME_MAX;
		if (max > 0) col += abAppendText(ab, tabName(i), max);
		if (bufDirty(i) && col + 2 <= room) {
			if (!cur) abAppendStr(ab, "\x1b[38;5;215m");
			abAppendStr(ab, E.console ? " *" : " \xe2\x97\x8f");
			col += 2;
		}
		if (col < room) {
			abAppend(ab, " ", 1);
			col++;
		}
		if (nhit < (int)(sizeof(hit) / sizeof(hit[0]))) {
			hit[nhit].from = left + from;
			hit[nhit].to = left + col;
			hit[nhit].buf = i;
			nhit++;
		}
	}

	char seq[24];
	snprintf(seq, sizeof(seq), "\x1b[0;48;5;%dm", TAB_BG);
	abAppendStr(ab, seq);
	abPad(ab, col, room);
	abAppendStr(ab, "\x1b[m");
}

void tabsClick(int x) {
	for (int i = 0; i < nhit; i++)
		if (x >= hit[i].from && x < hit[i].to) {
			bufSwitch(hit[i].buf);
			return;
		}
}
