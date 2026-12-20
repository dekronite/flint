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
