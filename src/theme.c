#include "flint.h"

/* The Linux console has 16 colours, only 8 of them as backgrounds. Frames are
 * drawn with 256-colour codes and rewritten here for it. A colour with no
 * entry is left for the console to approximate. */
static const struct {
	int colour;
	const char *fg, *bg;
} console[] = {
	{24, NULL, "44"},       /* selection */
	{110, "96", "46"},
	{114, "92", "42"},
	{176, "95", NULL},
	{215, "93", "43"},
	{220, "91", NULL},      /* search match, bracket pair */
	{235, "22;30", NULL},   /* dark text on a light pill, never bold */
	{236, NULL, "44"},      /* status bar, unfocused sidebar cursor */
	{238, NULL, "44"},      /* sidebar cursor */
	{240, "90", "40"},
	{243, "36", NULL},      /* comments */
	{245, "37", NULL},
	{246, "37", NULL},
	{252, "37", NULL},
};

static const char *lookup(int colour, int background) {
	for (size_t i = 0; i < sizeof console / sizeof console[0]; i++)
		if (console[i].colour == colour)
			return background ? console[i].bg : console[i].fg;
	return NULL;
}

/* Appends the parameters of one colour sequence, swapping the 256-colour
 * ones. */
static void appendParams(struct abuf *out, const char *p) {
	while (*p) {
		int layer, colour, used = 0;
		const char *swap = NULL;
		if (sscanf(p, "%d;5;%d%n", &layer, &colour, &used) == 2 &&
				(layer == 38 || layer == 48))
			swap = lookup(colour, layer == 48);
		else
			used = 0;

		if (!used) used = strcspn(p, ";");
		if (swap) abAppendStr(out, swap);
		else abAppend(out, p, used);
		p += used;
		if (*p == ';') abAppend(out, p++, 1);
	}
}

/* Copies one escape sequence, rewriting it if it sets colours. */
static int copySequence(struct abuf *out, const char *s, int len) {
	int end = 2;
	while (end < len && (s[end] < 0x40 || s[end] > 0x7e)) end++;
	if (end == len) {
		abAppend(out, s, len);
		return len;
	}

	char params[64];
	int n = end - 2;
	if (s[end] != 'm' || n >= (int)sizeof params) {
		abAppend(out, s, end + 1);
		return end + 1;
	}
	memcpy(params, s + 2, n);
	params[n] = '\0';

	abAppend(out, "\x1b[", 2);
	appendParams(out, params);
	abAppend(out, "m", 1);
	return end + 1;
}

void themeApply(struct abuf *ab) {
	if (!E.console) return;

	struct abuf out = ABUF_INIT;
	int i = 0;
	while (i < ab->len) {
		if (ab->b[i] == '\x1b' && i + 1 < ab->len && ab->b[i + 1] == '[') {
			i += copySequence(&out, ab->b + i, ab->len - i);
		} else {
			abAppend(&out, ab->b + i, 1);
			i++;
		}
	}
	abFree(ab);
	*ab = out;
}
