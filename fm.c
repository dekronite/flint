#include "flint.h"

static int fmCompare(const void *a, const void *b) {
	const struct fmEntry *x = a;
	const struct fmEntry *y = b;
	if (x->is_dir != y->is_dir) return y->is_dir - x->is_dir;
	return strcasecmp(x->name, y->name);
}

static void fmFreeList(struct fmEntry *list, int n) {
	for (int i = 0; i < n; i++) {
		free(list[i].name);
		free(list[i].path);
	}
	free(list);
}

static void fmFreeAll(void) {
	fmFreeList(E.fm.entries, E.fm.count);
	E.fm.entries = NULL;
	E.fm.count = 0;
}

/* Reads one directory into a freshly allocated, sorted list
 * (directories first, then alphabetical). */
static int fmReadDir(const char *dir, int depth, struct fmEntry **out, int *outn) {
	DIR *d = opendir(dir);
	if (!d) {
		editorSetStatusMessage("Can't read %.40s: %s", dir, strerror(errno));
		return -1;
	}

	struct fmEntry *list = NULL;
	int n = 0, cap = 0;
	size_t dlen = strlen(dir);
	struct dirent *de;

	while ((de = readdir(d)) != NULL) {
		const char *name = de->d_name;
		if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
		if (!E.fm.show_hidden && name[0] == '.') continue;

		if (n == cap) {
			int newcap = cap ? cap * 2 : 32;
			struct fmEntry *tmp = realloc(list, sizeof(struct fmEntry) * newcap);
			if (!tmp) break;
			list = tmp;
			cap = newcap;
		}

		size_t plen = dlen + strlen(name) + 2;
		char *path = malloc(plen);
		if (!path) break;
		snprintf(path, plen, "%s%s%s", dir,
				 (dlen && dir[dlen - 1] == '/') ? "" : "/", name);

		struct stat st;
		list[n].is_dir = (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
		list[n].name = strdup(name);
		list[n].path = path;
		list[n].depth = depth;
		list[n].expanded = 0;
		n++;
	}
	closedir(d);

	if (n > 1) qsort(list, n, sizeof(struct fmEntry), fmCompare);
	*out = list;
	*outn = n;
	return 0;
}

void fmClampScroll(void) {
	int listrows = E.screenrows - FM_HEADER_ROWS;
	if (listrows < 0) listrows = 0;
	int maxscroll = E.fm.count - listrows;
	if (maxscroll < 0) maxscroll = 0;
	if (E.fm.scroll > maxscroll) E.fm.scroll = maxscroll;
	if (E.fm.scroll < 0) E.fm.scroll = 0;
}

void fmEnsureVisible(void) {
	if (E.fm.count == 0) {
		E.fm.cursor = 0;
	} else {
		if (E.fm.cursor >= E.fm.count) E.fm.cursor = E.fm.count - 1;
		if (E.fm.cursor < 0) E.fm.cursor = 0;
	}

	int listrows = E.screenrows - FM_HEADER_ROWS;
	if (listrows < 1) return;
	if (E.fm.cursor < E.fm.scroll) E.fm.scroll = E.fm.cursor;
	if (E.fm.cursor >= E.fm.scroll + listrows)
		E.fm.scroll = E.fm.cursor - listrows + 1;
	fmClampScroll();
}

void fmExpand(int idx) {
	struct fmEntry *e = &E.fm.entries[idx];
	if (!e->is_dir || e->expanded) return;

	struct fmEntry *kids;
	int n;
	if (fmReadDir(e->path, e->depth + 1, &kids, &n) == -1) return;

	if (n > 0) {
		struct fmEntry *ne = realloc(E.fm.entries,
									 sizeof(struct fmEntry) * (E.fm.count + n));
		if (!ne) {
			fmFreeList(kids, n);
			return;
		}
		E.fm.entries = ne;
		memmove(&ne[idx + 1 + n], &ne[idx + 1],
				sizeof(struct fmEntry) * (E.fm.count - idx - 1));
		memcpy(&ne[idx + 1], kids, sizeof(struct fmEntry) * n);
		E.fm.count += n;
		e = &ne[idx];
	}
	e->expanded = 1;
	free(kids);
}

void fmCollapse(int idx) {
	struct fmEntry *e = &E.fm.entries[idx];
	if (!e->is_dir || !e->expanded) return;

	int end = idx + 1;
	while (end < E.fm.count && E.fm.entries[end].depth > e->depth) end++;
	int removed = end - idx - 1;

	for (int i = idx + 1; i < end; i++) {
		free(E.fm.entries[i].name);
		free(E.fm.entries[i].path);
	}
	memmove(&E.fm.entries[idx + 1], &E.fm.entries[end],
			sizeof(struct fmEntry) * (E.fm.count - end));
	E.fm.count -= removed;
	e->expanded = 0;

	if (E.fm.cursor >= end) E.fm.cursor -= removed;
	else if (E.fm.cursor > idx) E.fm.cursor = idx;
}

/* Makes `path` the root of the tree. On failure nothing changes. */
int fmSetRoot(const char *path) {
	char resolved[PATH_MAX];
	if (!realpath(path, resolved)) {
		editorSetStatusMessage("Can't open %.50s: %s", path, strerror(errno));
		return -1;
	}

	struct fmEntry *list;
	int n;
	if (fmReadDir(resolved, 0, &list, &n) == -1) return -1;

	fmFreeAll();
	free(E.fm.root);
	E.fm.root = strdup(resolved);
	E.fm.entries = list;
	E.fm.count = n;
	E.fm.cursor = 0;
	E.fm.scroll = 0;
	return 0;
}

/* Re-reads the tree from disk, keeping expanded folders and the selection. */
void fmReload(void) {
	if (!E.fm.root) return;

	char **open_dirs = NULL;
	int nopen = 0;
	for (int i = 0; i < E.fm.count; i++) {
		if (E.fm.entries[i].is_dir && E.fm.entries[i].expanded) {
			char **tmp = realloc(open_dirs, sizeof(char *) * (nopen + 1));
			if (!tmp) break;
			open_dirs = tmp;
			open_dirs[nopen++] = strdup(E.fm.entries[i].path);
		}
	}
	char *cursor_path = (E.fm.cursor < E.fm.count)
		? strdup(E.fm.entries[E.fm.cursor].path) : NULL;
	char *root = strdup(E.fm.root);
	int scroll = E.fm.scroll;

	if (fmSetRoot(root) == 0) {
		for (int i = 0; i < E.fm.count; i++) {
			if (!E.fm.entries[i].is_dir) continue;
			for (int j = 0; j < nopen; j++) {
				if (!strcmp(open_dirs[j], E.fm.entries[i].path)) {
					fmExpand(i);
					break;
				}
			}
		}
		if (cursor_path) {
			for (int i = 0; i < E.fm.count; i++) {
				if (!strcmp(E.fm.entries[i].path, cursor_path)) {
					E.fm.cursor = i;
					break;
				}
			}
		}
		E.fm.scroll = scroll;
		fmEnsureVisible();
	}

	for (int j = 0; j < nopen; j++) free(open_dirs[j]);
	free(open_dirs);
	free(cursor_path);
	free(root);
}

void fmGoParent(void) {
	if (!E.fm.root || !strcmp(E.fm.root, "/")) {
		editorSetStatusMessage("Already at the top");
		return;
	}

	char *old = strdup(E.fm.root);
	char parent[PATH_MAX];
	char *slash = strrchr(old, '/');
	if (!slash || slash == old) {
		strcpy(parent, "/");
	} else {
		*slash = '\0';
		snprintf(parent, sizeof(parent), "%s", old);
		*slash = '/';
	}

	if (fmSetRoot(parent) == 0) {
		for (int i = 0; i < E.fm.count; i++) {
			if (!strcmp(E.fm.entries[i].path, old)) {
				E.fm.cursor = i;
				break;
			}
		}
		fmEnsureVisible();
	}
	free(old);
}

/* Paths inside the current directory are shown relative to it. */
static const char *fmDisplayPath(const char *path, char *cwd, size_t n) {
	if (getcwd(cwd, n)) {
		size_t l = strlen(cwd);
		if (!strncmp(path, cwd, l) && path[l] == '/') return path + l + 1;
	}
	return path;
}

void fmOpenFile(int idx) {
	struct fmEntry *e = &E.fm.entries[idx];

	struct stat st;
	if (stat(e->path, &st) == -1) {
		editorSetStatusMessage("Can't open: %s", strerror(errno));
		return;
	}
	if (!S_ISREG(st.st_mode)) {
		editorSetStatusMessage("Not a regular file");
		return;
	}

	if (E.abspath && !strcmp(E.abspath, e->path)) {
		E.fm.focused = 0;
		return;
	}

	if (E.dirty && (E.fm.pending == NULL || strcmp(E.fm.pending, e->path))) {
		free(E.fm.pending);
		E.fm.pending = strdup(e->path);
		editorSetStatusMessage("Unsaved changes! Ctrl-S saves, Enter again discards them");
		return;
	}
	free(E.fm.pending);
	E.fm.pending = NULL;

	char cwd[PATH_MAX];
	char *target = (char *)fmDisplayPath(e->path, cwd, sizeof(cwd));
	if (editorOpen(target) == -1) {
		editorSetStatusMessage("Can't open: %s", strerror(errno));
		return;
	}
	E.fm.focused = 0;
	editorSetStatusMessage("Opened %.60s", E.filename);
}

void fmActivate(int idx) {
	struct fmEntry *e = &E.fm.entries[idx];
	if (e->is_dir) {
		if (e->expanded) fmCollapse(idx);
		else fmExpand(idx);
	} else {
		fmOpenFile(idx);
	}
}

void fmResize(int delta) {
	E.fm.width += delta;
	editorUpdateLayout();
}

/* Ctrl-E: hidden -> show + focus, shown but unfocused -> focus,
 * focused -> hide. */
void fmToggle(void) {
	free(E.fm.pending);
	E.fm.pending = NULL;

	if (E.fm.visible && E.fm.focused) {
		E.fm.visible = 0;
		E.fm.focused = 0;
	} else if (E.fm.visible) {
		E.fm.focused = 1;
	} else {
		E.fm.visible = 1;
		E.fm.focused = 1;
		fmReload();
	}
	editorUpdateLayout();

	if (E.fm.visible && E.fm.focused) {
		fmEnsureVisible();
		editorSetStatusMessage(FM_HELP);
	}
}
