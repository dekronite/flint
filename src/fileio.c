#include "flint.h"

static char *editorRowsToString(int *buflen) {
	int eol = E.crlf ? 2 : 1;
	int totlen = 0;
	int j;
	for (j = 0; j < E.numrows; j++)
		totlen += E.row[j].size + eol;
	if (E.noeol && E.numrows) totlen -= eol;
	*buflen = totlen;

	char *buf = malloc(totlen + eol);
	char *p = buf;
	for (j = 0; j < E.numrows; j++) {
		memcpy(p, E.row[j].chars, E.row[j].size);
		p += E.row[j].size;
		if (E.crlf) *p++ = '\r';
		*p++ = '\n';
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
	E.crlf = 0;
	E.noeol = 0;
	undoReset();
	selectionClear();
}

void editorUpdateAbsPath(void) {
	free(E.abspath);
	E.abspath = NULL;
	if (E.filename) {
		char buf[PATH_MAX];
		if (realpath(E.filename, buf)) E.abspath = strdup(buf);
	}
}

int editorOpen(char *filename) {
	FILE *fp = fopen(filename, "r");
	if (!fp) return -1;

	editorClearBuffer();
	free(E.filename);
	E.filename = strdup(filename);
	editorUpdateAbsPath();

	if (imageOpen(fp, E.abspath ? E.abspath : filename)) {
		E.syntax = NULL;
		fclose(fp);
		undoReset();
		return 0;
	}
	imageClose();
	editorSelectSyntaxHighlight();

	char *line = NULL;
	size_t linecap = 0;
	ssize_t linelen;
	int ended = 0, crlf = 0;
	while ((linelen = getline(&line, &linecap, fp)) != -1) {
		E.noeol = line[linelen - 1] != '\n';
		if (!E.noeol) {
			linelen--;
			ended++;
			if (linelen > 0 && line[linelen - 1] == '\r') crlf++;
		}
		editorInsertRow(E.numrows, line, linelen);
	}
	E.crlf = ended > 0 && crlf == ended;
	for (int j = 0; E.crlf && j < ended; j++) {
		erow *row = &E.row[j];
		row->chars[--row->size] = '\0';
		editorUpdateRow(row);
	}
	free(line);
	fclose(fp);
	E.dirty = 0;
	undoReset();
	return 0;
}

static int writeAll(int fd, const char *buf, int len) {
	while (len > 0) {
		ssize_t n = write(fd, buf, len);
		if (n == -1) {
			if (errno == EINTR) continue;
			return -1;
		}
		buf += n;
		len -= n;
	}
	return 0;
}

static int saveAtomic(const char *path, const char *buf, int len) {
	char target[PATH_MAX];
	if (!realpath(path, target)) {
		if (errno != ENOENT) return -1;
		if (strlen(path) >= sizeof target) {
			errno = ENAMETOOLONG;
			return -1;
		}
		strcpy(target, path);
	}

	struct stat st;
	mode_t mode = 0644;
	int exists = stat(target, &st) == 0;
	if (exists) {
		if (S_ISDIR(st.st_mode)) {
			errno = EISDIR;
			return -1;
		}
		mode = st.st_mode & 07777;
	}

	char tmp[PATH_MAX + 16];
	if (snprintf(tmp, sizeof tmp, "%s.flint-XXXXXX", target) >= (int)sizeof tmp) {
		errno = ENAMETOOLONG;
		return -1;
	}
	int fd = mkstemp(tmp);
	if (fd == -1) return -1;

	if (fchmod(fd, mode) == -1 || writeAll(fd, buf, len) == -1 ||
		fsync(fd) == -1) {
		int e = errno;
		close(fd);
		unlink(tmp);
		errno = e;
		return -1;
	}
	if (close(fd) == -1 || rename(tmp, target) == -1) {
		int e = errno;
		unlink(tmp);
		errno = e;
		return -1;
	}
	return 0;
}

static int confirmOverwrite(const char *name) {
	if (access(name, F_OK) != 0) return 1;
	E.help_ctx = HELP_OVERWRITE;
	editorSetStatusMessage("%.40s exists. Overwrite? (y/n)", name);
	int answer = -1;
	while (answer < 0) {
		editorRefreshScreen();
		int c = editorReadKey();
		if (c == 'y' || c == 'Y') answer = 1;
		else if (c == 'n' || c == 'N' || c == '\x1b') answer = 0;
	}
	E.help_ctx = HELP_EDITOR;
	return answer;
}

void editorSave(void) {
	char *newname = NULL;
	if (E.filename == NULL) {
		newname = editorPrompt("Save as: %s", HELP_PROMPT, NULL);
		if (newname == NULL) {
			editorSetStatusMessage("Save aborted");
			return;
		}
		if (!confirmOverwrite(newname)) {
			free(newname);
			editorSetStatusMessage("Save aborted");
			return;
		}
	}

	int len;
	char *buf = editorRowsToString(&len);
	int rc = saveAtomic(newname ? newname : E.filename, buf, len);
	int err = errno;
	free(buf);

	if (rc == -1) {
		free(newname);
		editorSetStatusMessage("Can't save! I/O error: %s", strerror(err));
		return;
	}

	if (newname) {
		E.filename = newname;
		editorSelectSyntaxHighlight();
	}
	E.dirty = 0;
	undoMarkSaved();
	editorUpdateAbsPath();
	if (E.fm.visible) fmReload();
	editorSetStatusMessage("%d bytes written to disk", len);
}