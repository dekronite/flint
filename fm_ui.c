#include "flint.h"

/* Appends at most maxcols columns of s (UTF-8 aware, control bytes shown
 * as '?') and returns how many columns were used. */
static int fmPutText(struct abuf *ab, const char *s, int maxcols) {
	int cols = 0;
	const char *p = s;
	while (*p && cols < maxcols) {
		unsigned char ch = *p;
		int n = 1;
		if (ch < 32 || ch == 127 || (ch >= 0x80 && ch < 0xC0)) {
			abAppend(ab, "?", 1);
			p++;
			cols++;
			continue;
		}
		if (ch >= 0xF0) n = 4;
		else if (ch >= 0xE0) n = 3;
		else if (ch >= 0xC0) n = 2;
		for (int k = 1; k < n; k++) {
			if (((unsigned char)p[k] & 0xC0) != 0x80) {
				n = 1;
				break;
			}
		}
		abAppend(ab, p, n);
		p += n;
		cols++;
	}
	return cols;
}

static void fmPad(struct abuf *ab, int used, int width) {
	while (used++ < width) abAppend(ab, " ", 1);
}
