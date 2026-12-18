#include "flint.h"

void abAppend(struct abuf *ab, const char *s, int len) {
	char *new = realloc(ab->b, ab->len + len);

	if (new == NULL) return;
	memcpy(&new[ab->len], s, len);
	ab->b = new;
	ab->len += len;
}

void abAppendStr(struct abuf *ab, const char *s) {
	abAppend(ab, s, strlen(s));
}

void abFree(struct abuf *ab) {
	free(ab->b);
}

