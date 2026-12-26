#include "flint.h"

enum { OP_SPLICE, OP_INSROW, OP_DELROW };

#define MAX_STEPS 10000
#define MAX_BYTES (32 * 1024 * 1024)

static char *memdupn(const char *s, int len) {
	if (len <= 0) return NULL;
	char *p = malloc(len);
	if (p) memcpy(p, s, len);
	return p;
}

static void freeStep(struct undoStep *st) {
	for (int i = 0; i < st->nops; i++) {
		E.undo.bytes -= st->ops[i].oldlen + st->ops[i].newlen;
		free(st->ops[i].old);
		free(st->ops[i].new);
	}
	free(st->ops);
}

static void dropRedo(void) {
	for (int i = E.undo.cur; i < E.undo.nsteps; i++) freeStep(&E.undo.steps[i]);
	E.undo.nsteps = E.undo.cur;
	if (E.undo.saved > E.undo.cur) E.undo.saved = -1;
}

void undoReset(void) {
	for (int i = 0; i < E.undo.nsteps; i++) freeStep(&E.undo.steps[i]);
	E.undo.nsteps = E.undo.cur = 0;
	E.undo.saved = 0;
	E.undo.stepopen = E.undo.group = E.undo.nomerge = 0;
	E.undo.bytes = 0;
}

void undoMarkSaved(void) {
	E.undo.saved = E.undo.cur;
	E.undo.nomerge = 1;
}

static void trim(void) {
	while (E.undo.cur > 1 && (E.undo.nsteps > MAX_STEPS || E.undo.bytes > MAX_BYTES)) {
		freeStep(&E.undo.steps[0]);
		memmove(&E.undo.steps[0], &E.undo.steps[1], sizeof(*E.undo.steps) * (E.undo.nsteps - 1));
		E.undo.nsteps--;
		E.undo.cur--;
		if (E.undo.saved >= 0) E.undo.saved--;
	}
}

static void beginStep(int kind) {
	if (E.undo.applying) return;
	if (kind != UNDO_OTHER && !E.undo.nomerge && E.undo.cur > 0 && E.undo.cur == E.undo.nsteps) {
		struct undoStep *top = &E.undo.steps[E.undo.cur - 1];
		if (top->kind == kind && top->cx1 == E.cx && top->cy1 == E.cy) {
			E.undo.stepopen = 1;
			return;
		}
	}
	dropRedo();
	if (E.undo.nsteps == E.undo.capsteps) {
		int ncap = E.undo.capsteps ? E.undo.capsteps * 2 : 64;
		struct undoStep *p = realloc(E.undo.steps, sizeof(*E.undo.steps) * ncap);
		if (!p) {
			E.undo.stepopen = 0;
			return;
		}
		E.undo.steps = p;
		E.undo.capsteps = ncap;
	}
	struct undoStep *st = &E.undo.steps[E.undo.nsteps++];
	memset(st, 0, sizeof *st);
	st->cx0 = st->cx1 = E.cx;
	st->cy0 = st->cy1 = E.cy;
	st->kind = kind;
	E.undo.cur = E.undo.nsteps;
	E.undo.stepopen = 1;
	E.undo.nomerge = 0;
	trim();
}

static void endStep(void) {
	if (E.undo.applying || !E.undo.stepopen) return;
	E.undo.stepopen = 0;
	struct undoStep *st = &E.undo.steps[E.undo.cur - 1];
	if (st->nops == 0) {
		freeStep(st);
		E.undo.cur = --E.undo.nsteps;
		return;
	}
	st->cx1 = E.cx;
	st->cy1 = E.cy;
}

void undoBegin(int kind) {
	if (E.undo.group) return;
	beginStep(kind);
}

void undoEnd(void) {
	if (E.undo.group) return;
	endStep();
}

void undoGroupBegin(void) {
	if (E.undo.group++ == 0) beginStep(UNDO_OTHER);
}

void undoGroupEnd(void) {
	if (E.undo.group > 0 && --E.undo.group == 0) endStep();
}

static struct undoOp *addOp(void) {
	if (E.undo.applying || !E.undo.stepopen) return NULL;
	struct undoStep *st = &E.undo.steps[E.undo.cur - 1];
	if (st->nops == st->cap) {
		int ncap = st->cap ? st->cap * 2 : 4;
		struct undoOp *p = realloc(st->ops, sizeof(*p) * ncap);
		if (!p) return NULL;
		st->ops = p;
		st->cap = ncap;
	}
	struct undoOp *op = &st->ops[st->nops++];
	memset(op, 0, sizeof *op);
	return op;
}

void undoRecordSplice(int y, int pos, const char *old, int oldlen,
					  const char *new, int newlen) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_SPLICE;
	op->y = y;
	op->pos = pos;
	op->old = memdupn(old, oldlen);
	op->new = memdupn(new, newlen);
	op->oldlen = op->old ? oldlen : 0;
	op->newlen = op->new ? newlen : 0;
	E.undo.bytes += op->oldlen + op->newlen;
}

void undoRecordInsRow(int y, const char *s, int len) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_INSROW;
	op->y = y;
	op->new = memdupn(s, len);
	op->newlen = op->new ? len : 0;
	E.undo.bytes += op->newlen;
}

void undoRecordDelRow(int y, const char *s, int len) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_DELROW;
	op->y = y;
	op->old = memdupn(s, len);
	op->oldlen = op->old ? len : 0;
	E.undo.bytes += op->oldlen;
}

static void applyOp(struct undoOp *op, int forward) {
	const char *empty = "";
	switch (op->type) {
		case OP_SPLICE:
			if (op->y < 0 || op->y >= E.numrows) return;
			if (forward)
				editorRowSplice(&E.row[op->y], op->pos, op->oldlen,
								op->new ? op->new : empty, op->newlen);
			else
				editorRowSplice(&E.row[op->y], op->pos, op->newlen,
								op->old ? op->old : empty, op->oldlen);
			break;
		case OP_INSROW:
			if (forward)
				editorInsertRow(op->y, op->new ? op->new : (char *)empty,
								op->newlen);
			else
				editorDelRow(op->y);
			break;
		case OP_DELROW:
			if (forward)
				editorDelRow(op->y);
			else
				editorInsertRow(op->y, op->old ? op->old : (char *)empty,
								op->oldlen);
			break;
	}
}

static void finishApply(int cx, int cy) {
	E.undo.applying = 0;
	E.cx = cx;
	E.cy = cy;
	editorClampCursor();
	E.dirty = (E.undo.cur == E.undo.saved) ? 0 : 1;
}

void editorUndo(void) {
	if (E.undo.cur == 0) {
		editorSetStatusMessage("Nothing to undo");
		return;
	}
	struct undoStep *st = &E.undo.steps[--E.undo.cur];
	E.undo.applying = 1;
	for (int i = st->nops - 1; i >= 0; i--) applyOp(&st->ops[i], 0);
	finishApply(st->cx0, st->cy0);
	E.undo.nomerge = 1;
	editorSetStatusMessage("Undone");
}

void editorRedo(void) {
	if (E.undo.cur == E.undo.nsteps) {
		editorSetStatusMessage("Nothing to redo");
		return;
	}
	struct undoStep *st = &E.undo.steps[E.undo.cur++];
	E.undo.applying = 1;
	for (int i = 0; i < st->nops; i++) applyOp(&st->ops[i], 1);
	finishApply(st->cx1, st->cy1);
	E.undo.nomerge = 1;
	editorSetStatusMessage("Redone");
}
