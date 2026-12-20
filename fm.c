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
