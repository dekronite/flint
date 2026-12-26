#include "flint.h"

void abAppend(struct abuf *ab, const char *s, int len) {
	if (ab->len + len > ab->cap) {
		int cap = ab->cap ? ab->cap : 1024;
		while (cap < ab->len + len) cap *= 2;
		char *p = realloc(ab->b, cap);
		if (p == NULL) return;
		ab->b = p;
		ab->cap = cap;
	}
	memcpy(&ab->b[ab->len], s, len);
	ab->len += len;
}

void abAppendStr(struct abuf *ab, const char *s) {
	abAppend(ab, s, strlen(s));
}

void abFree(struct abuf *ab) {
	free(ab->b);
}
int abAppendText(struct abuf *ab, const char *s, int maxcols) {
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


void abPad(struct abuf *ab, int used, int width) {
	while (used++ < width) abAppend(ab, " ", 1);
}

int utf8Cols(const char *s) {
	int cols = 0;
	int avail = strlen(s);
	while (avail > 0) {
		unsigned char ch = *s;
		int len = 1, w = 1;
		if (ch >= 0x20 && ch != 127) {
			len = utf8CharLen(s, avail);
			w = utf8CharWidth(s, len);
		}
		cols += w;
		s += len;
		avail -= len;
	}
	return cols;
}
