#include "flint.h"

#define PASTE_END "\x1b[201~"
#define PASTE_IDLE_LIMIT 20

static char *readPaste(int *outlen) {
	const int endlen = sizeof PASTE_END - 1;
	int len = 0, cap = 4096, idle = 0;
	char *buf = malloc(cap);

	while (buf && idle < PASTE_IDLE_LIMIT) {
		char c;
		int n = read(STDIN_FILENO, &c, 1);
		if (n != 1) {
			if (n == -1 && errno != EAGAIN && errno != EINTR) break;
			idle++;
			continue;
		}
		idle = 0;
		if (len == cap) {
			cap *= 2;
			char *p = realloc(buf, cap);
			if (!p) break;
			buf = p;
		}
		buf[len++] = c;
		if (len >= endlen && !memcmp(buf + len - endlen, PASTE_END, endlen)) {
			len -= endlen;
			break;
		}
	}
	*outlen = len;
	return buf;
}

static int cleanText(char *s, int len) {
	int n = 0;
	for (int i = 0; i < len; i++) {
		unsigned char c = s[i];
		if (c == '\r') {
			if (i + 1 < len && s[i + 1] == '\n') continue;
			c = '\n';
		}
		if ((c < 32 && c != '\n' && c != '\t') || c == 127) continue;
		s[n++] = c;
	}
	return n;
}

void editorBracketedPaste(int keep) {
	int len;
	char *text = readPaste(&len);
	if (!text) return;
	len = cleanText(text, len);
	if (keep && len) {
		undoGroupBegin();
		if (selectionActive()) selectionDelete();
		textInsert(text, len);
		undoGroupEnd();
	}
	free(text);
}
