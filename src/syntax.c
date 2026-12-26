#include "flint.h"

/* hl_open_comment holds what a row leaves open: one of the three spans, or
 * an unfinished markup tag. */
#define OPEN_TAG 4

struct span {
	const char *start, *end;
	int hl;
};

static int isWord(int c, const char *extra) {
	c &= 0xFF;
	return isalnum(c) || c == '_' || c >= 0x80 ||
		   (c && extra && strchr(extra, c));
}

static int inList(const char *list, const char *s, int len, int nocase) {
	while (list && *list) {
		int n = strcspn(list, " ");
		if (n == len && !(nocase ? strncasecmp(list, s, len)
								 : strncmp(list, s, len)))
			return 1;
		list += n;
		while (*list == ' ') list++;
	}
	return 0;
}

static int startsWith(const char *s, const char *prefix, int nocase) {
	if (!prefix) return 0;
	int n = strlen(prefix);
	return !(nocase ? strncasecmp(s, prefix, n) : strncmp(s, prefix, n));
}

/* Keys such as `name:` or `name =` at the start of a line. */
static int keyLength(const char *s) {
	int n = 0;
	while (isWord(s[n], "-.")) n++;
	int i = n;
	while (s[i] == ' ') i++;
	if (s[i] == '?' || s[i] == ':' || s[i] == '+') {
		if (s[i] != ':' && s[i + 1] == '=') return n;
		/* not the colon of a URL */
		if (s[i] == ':' && s[i + 1] && !strchr(" =:", s[i + 1])) return 0;
		return s[i] == ':' ? n : 0;
	}
	return s[i] == '=' ? n : 0;
}

/* Colours one row and returns what it leaves open. */
static int highlight(erow *row, int open) {
	const struct editorSyntax *s = E.syntax;
	const char *p = row->render;
	int size = row->rsize;
	unsigned char *hl = row->hl;
	int flags = s->flags;
	int nocase = flags & HL_NOCASE;
	const char *quotes = s->quotes ? s->quotes : "\"'";
	struct span spans[3] = {
		{s->multiline_comment_start, s->multiline_comment_end, HL_MLCOMMENT},
		{s->span2s, s->span2e, HL_STRING},
		{s->span3s, s->span3e, HL_STRING},
	};
	/* in these languages the second span is a comment */
	if (s->span2s && (!strcmp(s->span2s, "=begin") || !strcmp(s->span2s, "=pod") ||
			!strcmp(s->span2s, "(*") || !strcmp(s->span2s, "<!--") ||
			!strcmp(s->span2s, "{{!")))
		spans[1].hl = HL_MLCOMMENT;

	int indent = 0;
	while (p[indent] == ' ') indent++;

	if (!open) {
		int cls = HL_NORMAL;
		if (flags & HL_DIFF) {
			if (p[0] == '+') cls = HL_STRING;
			else if (p[0] == '-') cls = HL_KEYWORD1;
			else if (p[0] == '@') cls = HL_KEYWORD2;
			else if (!strncmp(p, "diff ", 5) || !strncmp(p, "index ", 6))
				cls = HL_COMMENT;
		} else if ((flags & HL_HEADINGS) && p[0] == '#') {
			cls = HL_KEYWORD1;
		} else if ((flags & HL_HEADINGS) && p[indent] == '>') {
			cls = HL_COMMENT;
		} else if ((flags & HL_SECTIONS) && p[indent] == '[') {
			cls = HL_KEYWORD1;
		}
		if (cls != HL_NORMAL) {
			memset(hl, cls, size);
			return 0;
		}
	}
	if (flags & HL_DIFF) return 0;

	int in_tag = (open == OPEN_TAG);
	int in_span = (open && open != OPEN_TAG) ? open : 0;
	int in_string = 0;
	int prev_sep = 1;
	int i = 0;

	if ((flags & HL_KEYS) && !open) {
		int at = indent;
		if (p[at] == '-' && p[at + 1] == ' ') at += 2;
		int n = keyLength(p + at);
		if (n) {
			memset(&hl[at], HL_KEYWORD2, n);
			i = at + n;
			prev_sep = 0;
		}
	}

	while (i < size) {
		unsigned char c = p[i];

		if (in_span) {
			struct span *sp = &spans[in_span - 1];
			if (c == '\\' && sp->hl == HL_STRING &&
					!(flags & (HL_NOESCAPE | HL_RAWSPAN)) &&
					i + 1 < size) {
				hl[i] = hl[i + 1] = sp->hl;
				i += 2;
			} else if (startsWith(p + i, sp->end, 0)) {
				int n = strlen(sp->end);
				memset(&hl[i], sp->hl, n);
				i += n;
				in_span = 0;
				prev_sep = 1;
			} else {
				hl[i++] = sp->hl;
			}
			continue;
		}

		if (in_string) {
			hl[i] = HL_STRING;
			if (c == '\\' && !(flags & HL_NOESCAPE) && i + 1 < size) {
				hl[i + 1] = HL_STRING;
				i += 2;
				continue;
			}
			i++;
			if (c == in_string) {
				in_string = 0;
				int j = i;
				while (p[j] == ' ') j++;
				if ((flags & HL_KEYS) && p[j] == ':') {
					int k = i - 1;
					while (k > 0 && p[k - 1] != (char)c) k--;
					if (k > 0) k--;
					memset(&hl[k], HL_KEY, i - k);
				}
			}
			prev_sep = 1;
			continue;
		}

		/* the longest opener wins: """ before ", --[[ before -- */
		int which = 0, len = 0;
		for (int k = 0; k < 3; k++) {
			if (spans[k].start && (int)strlen(spans[k].start) > len &&
					startsWith(p + i, spans[k].start, 0)) {
				which = k + 1;
				len = strlen(spans[k].start);
			}
		}
		if (which) {
			memset(&hl[i], spans[which - 1].hl, len);
			i += len;
			in_span = which;
			continue;
		}

		int comment = startsWith(p + i, s->singleline_comment_start, nocase) ||
					  startsWith(p + i, s->line2, nocase);
		if ((flags & HL_BOL_COMMENT) && i != indent) comment = 0;
		if ((flags & HL_SPACE_COMMENT) && i > 0 && p[i - 1] != ' ') comment = 0;
		if (comment) {
			memset(&hl[i], HL_COMMENT, size - i);
			break;
		}

		if (flags & HL_MARKUP) {
			if (!in_tag && c == '<') {
				int j = i + 1;
				if (p[j] == '/' || p[j] == '!' || p[j] == '?') j++;
				int k = j;
				while (isWord(p[k], "-:.")) k++;
				if (k > j) {
					memset(&hl[j], HL_KEYWORD1, k - j);
					in_tag = 1;
					i = k;
					prev_sep = 0;
					continue;
				}
			}
			if (c == '>') in_tag = 0;
		}

		if ((flags & HL_COMMANDS) && c == '\\' && i + 1 < size) {
			int j = i + 1;
			while (isalpha((unsigned char)p[j])) j++;
			if (j == i + 1) {
				i += 2;
			} else {
				memset(&hl[i], HL_KEYWORD1, j - i);
				i = j;
			}
			prev_sep = 1;
			continue;
		}

		if ((flags & HL_HIGHLIGHT_STRINGS) && strchr(quotes, c) && c &&
				(!(flags & HL_MARKUP) || in_tag)) {
			int quote = 1;
			if ((flags & HL_CHARQUOTE) && c == '\'') {
				int n = i + 1 < size ? utf8CharLen(p + i + 1, size - i - 1) : 0;
				quote = n && (p[i + 1] == '\\' || p[i + 1 + n] == '\'');
			}
			if ((flags & HL_TRANSPOSE) && c == '\'' && i > 0 &&
					(isWord(p[i - 1], NULL) || strchr(")]}'.", p[i - 1])))
				quote = 0;
			if (quote) {
				in_string = c;
				hl[i++] = HL_STRING;
				continue;
			}
		}

		if ((flags & HL_DOLLAR) && c == '$' && i + 1 < size) {
			int j = i + 1;
			if (p[j] == '{' || p[j] == '(') j++;
			if (p[j - 1] == '{' && p[j] == '#') j++;
			int k = j;
			while (isWord(p[k], NULL)) k++;
			if (k == j && j == i + 1 && strchr("#?@*!$", p[k])) k++;
			if (k > j) {
				memset(&hl[i], HL_KEYWORD2, k - i);
				i = k;
				prev_sep = 0;
				continue;
			}
		}

		if (prev_sep && (flags & HL_HIGHLIGHT_NUMBERS) && isdigit(c)) {
			while (i < size && (isalnum((unsigned char)p[i]) || p[i] == '_' ||
					(p[i] == '.' && isdigit((unsigned char)p[i + 1]))))
				hl[i++] = HL_NUMBER;
			prev_sep = 0;
			continue;
		}

		int prefixed = c && strchr("#@.-", c) && isWord(p[i + 1], s->word);
		if (prev_sep && (isWord(c, s->word) || prefixed)) {
			int j = i + 1;
			while (j < size && isWord(p[j], s->word)) j++;
			int cls = HL_NORMAL;
			if (inList(s->keywords, p + i, j - i, nocase)) cls = HL_KEYWORD1;
			else if (inList(s->types, p + i, j - i, nocase)) cls = HL_KEYWORD2;

			if (cls != HL_NORMAL) {
				memset(&hl[i], cls, j - i);
			} else if (prefixed) {
				/* not a directive: look at the word after the sign */
				i++;
				continue;
			}
			i = j;
			prev_sep = 0;
			continue;
		}

		prev_sep = !isWord(c, s->word);
		i++;
	}

	if (in_span) return in_span;
	return in_tag ? OPEN_TAG : 0;
}

void editorUpdateSyntax(erow *row) {
	/* carries on down the file for as long as the open state keeps changing */
	for (;;) {
		row->hl = realloc(row->hl, row->rsize + 1);
		memset(row->hl, HL_NORMAL, row->rsize);

		if (E.syntax == NULL) return;

		int open = row->idx > 0 ? E.row[row->idx - 1].hl_open_comment : 0;
		open = highlight(row, open);

		int changed = (row->hl_open_comment != open);
		row->hl_open_comment = open;
		if (!changed || row->idx + 1 >= E.numrows) return;
		row = &E.row[row->idx + 1];
	}
}

int editorSyntaxToColor(int hl) {
	switch (hl) {
		case HL_COMMENT:
		case HL_MLCOMMENT: return 243;
		case HL_KEYWORD1: return 176;
		case HL_KEYWORD2:
		case HL_KEY: return 110;
		case HL_STRING: return 114;
		case HL_NUMBER: return 215;
		case HL_MATCH: return 220;
		default: return 252;
	}
}

/* Entries starting with a dot match the extension, the rest the whole file
 * name. */
static int matches(const char *list, const char *name, int byext) {
	const char *with = byext ? strrchr(name, '.') : name;
	while (with && *list) {
		int n = strcspn(list, " ");
		if ((*list == '.') == byext && (int)strlen(with) == n &&
				!(byext ? strncasecmp(with, list, n) : strncmp(with, list, n)))
			return 1;
		list += n;
		while (*list == ' ') list++;
	}
	return 0;
}

static struct editorSyntax *findSyntax(const char *name, int byext) {
	for (unsigned int j = 0; j < HLDB_ENTRIES; j++)
		if (matches(HLDB[j].filematch, name, byext)) return &HLDB[j];
	return NULL;
}

void editorSelectSyntaxHighlight(void) {
	E.syntax = NULL;

	if (E.filename) {
		const char *name = strrchr(E.filename, '/');
		name = name ? name + 1 : E.filename;

		/* whole names first, so nginx.conf beats .conf */
		E.syntax = findSyntax(name, 0);
		if (!E.syntax && !strncmp(name, "Dockerfile.", 11))
			E.syntax = findSyntax("Dockerfile", 0);
		if (!E.syntax) E.syntax = findSyntax(name, 1);
	}

	for (int filerow = 0; filerow < E.numrows; filerow++)
		editorUpdateSyntax(&E.row[filerow]);
}
