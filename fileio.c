#include "flint.h"

static char *editorRowsToString(int *buflen) {
	int totlen = 0;
	int j;
	for (j = 0; j < E.numrows; j++)
		totlen += E.row[j].size + 1;
	*buflen = totlen;

	char *buf = malloc(totlen);
	char *p = buf;
	for (j = 0; j < E.numrows; j++) {
		memcpy(p, E.row[j].chars, E.row[j].size);
		p += E.row[j].size;
		*p = '\n';
		p++;
	}

	return buf;
}

void editorClearBuffer(void) {
	for (int j = 0; j < E.numrows; j++) editorFreeRow(&E.row[j]);
	free(E.row);
	E.row = NULL;
	E.numrows = 0;
	E.cx = E.cy = E.rx = 0;
	E.rowoff = E.coloff = 0;
	E.dirty = 0;
}

void editorUpdateAbsPath(void) {
	free(E.abspath);
	E.abspath = NULL;
	if (E.filename) {
		char buf[PATH_MAX];
		if (realpath(E.filename, buf)) E.abspath = strdup(buf);
	}
}

/* Returns 0 on success, -1 if the file couldn't be opened (the current
 * buffer is left untouched in that case). */
int editorOpen(char *filename) {
	FILE *fp = fopen(filename, "r");
	if (!fp) return -1;

	editorClearBuffer();
	free(E.filename);
	E.filename = strdup(filename);
	editorUpdateAbsPath();

	editorSelectSyntaxHighlight();

	char *line = NULL;
	size_t linecap = 0;
	ssize_t linelen;
	while ((linelen = getline(&line, &linecap, fp)) != -1) {
		while (linelen > 0 && (line[linelen - 1] == '\n' ||
							   line[linelen - 1] == '\r'))
			linelen--;
		editorInsertRow(E.numrows, line, linelen);
	}
	free(line);
	fclose(fp);
	E.dirty = 0;
	return 0;
}

void editorSave(void) {
	if (E.filename == NULL) {
		E.filename = editorPrompt("Save as: %s (ESC to cancel)", NULL);
		if (E.filename == NULL) {
			editorSetStatusMessage("Save aborted");
			return;
		}
		editorSelectSyntaxHighlight();
	}

	int len;
	char *buf = editorRowsToString(&len);

	int fd = open(E.filename, O_RDWR | O_CREAT, 0644);
	if (fd != -1) {
		if (ftruncate(fd, len) != -1) {
			if (write(fd, buf, len) == len) {
				close(fd);
				free(buf);
				E.dirty = 0;
				editorUpdateAbsPath();
				if (E.fm.visible) fmReload();
				editorSetStatusMessage("%d bytes written to disk", len);
				return;
			}
		}
		close(fd);
	}

	free(buf);
	editorSetStatusMessage("Can't save! I/O error: %s", strerror(errno));
}
