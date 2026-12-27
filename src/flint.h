#ifndef FLINT_H
#define FLINT_H

#define _DEFAULT_SOURCE
#define _BSD_SOURCE
#define _GNU_SOURCE

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define FLINT_VERSION "0.0.1"
#define FLINT_TAB_STOP 8
#define FLINT_QUIT_TIMES 3

#define CTRL_KEY(k) ((k) & 0x1f)
#define UTF8_CONT(c) (((unsigned char)(c) & 0xC0) == 0x80)

#define FM_TOGGLE_KEY CTRL_KEY('e')
#define FM_DEFAULT_WIDTH 28
#define FM_MIN_WIDTH 14
#define FM_MIN_EDITOR_COLS 20
#define FM_RESIZE_STEP 2
#define FM_HEADER_ROWS 2
#define FM_BUTTONS_WIDTH 7       /* " - + x " at the right of the header */

#define FLINT_HELP_ROWS 2
#define FLINT_HELP_MIN_TERMROWS 10

enum editorKey {
	BACKSPACE = 127,
	ARROW_LEFT = 1000,
	ARROW_RIGHT,
	ARROW_UP,
	ARROW_DOWN,
	DEL_KEY,
	HOME_KEY,
	END_KEY,
	PAGE_UP,
	PAGE_DOWN,
	MOUSE_EVENT,
	IGNORED_KEY,
	SHIFT_LEFT,
	SHIFT_RIGHT,
	SHIFT_UP,
	SHIFT_DOWN,
	SHIFT_HOME,
	SHIFT_END,
	SHIFT_PAGE_UP,
	SHIFT_PAGE_DOWN,
	SHIFT_TAB,
	PASTE_START,
	MARK_KEY,
	ALT_UP,
	ALT_DOWN
};

enum editorHighlight {
	HL_NORMAL = 0,
	HL_COMMENT,
	HL_MLCOMMENT,
	HL_KEYWORD1,
	HL_KEYWORD2,
	HL_STRING,
	HL_NUMBER,
	HL_MATCH,
	HL_KEY                      /* a quoted key, not code */
};

enum helpContext {
	HELP_EDITOR = 0,
	HELP_EXPLORER,
	HELP_PROMPT,
	HELP_FIND,
	HELP_REPLACE_WITH,
	HELP_REPLACE_ASK,
	HELP_OVERWRITE,
	HELP_SELECT,
	HELP_CLOSE,
	HELP_WINDOW,
	HELP_VIEW
};

enum lineNumbers {
	LINES_OFF = 0,
	LINES_ABSOLUTE,
	LINES_RELATIVE
};

enum imageProto {
	IMG_PROTO_NONE = 0,
	IMG_PROTO_KITTY,
	IMG_PROTO_ITERM2,
	IMG_PROTO_SIXEL
};

enum imageFormat {
	IMG_UNKNOWN = 0,
	IMG_PNG,
	IMG_JPEG,
	IMG_GIF,
	IMG_BMP,
	IMG_WEBP
};

#define HL_HIGHLIGHT_NUMBERS (1<<0)
#define HL_HIGHLIGHT_STRINGS (1<<1)
#define HL_NOCASE        (1<<2)   /* keywords and comments ignore case */
#define HL_NOESCAPE      (1<<3)   /* backslash is an ordinary character */
#define HL_CHARQUOTE     (1<<4)   /* ' only quotes a single character */
#define HL_TRANSPOSE     (1<<5)   /* ' after a value is an operator */
#define HL_DOLLAR        (1<<6)   /* $variables */
#define HL_BOL_COMMENT   (1<<7)   /* comments start a line */
#define HL_SPACE_COMMENT (1<<8)   /* comments follow a space */
#define HL_MARKUP        (1<<9)   /* <tags>, strings only inside them */
#define HL_HEADINGS      (1<<10)  /* # headings and > quotes */
#define HL_COMMANDS      (1<<11)  /* \commands */
#define HL_KEYS          (1<<12)  /* key: value */
#define HL_SECTIONS      (1<<13)  /* [section] */
#define HL_DIFF          (1<<14)  /* coloured by first character */
#define HL_RAWSPAN       (1<<15)  /* no escapes in multi-line strings */

#define INDENT_BRACES (1<<0)   /* indent after { ( [ */
#define INDENT_COLON  (1<<1)   /* indent after : */

/* The lists are separated by spaces. */
struct editorSyntax {
	char *filetype;
	const char *filematch;
	const char *keywords;
	const char *types;
	const char *singleline_comment_start;
	const char *multiline_comment_start;
	const char *multiline_comment_end;
	int flags;
	const char *line2;          /* a second line comment */
	const char *span2s, *span2e;
	const char *span3s, *span3e;
	const char *quotes;         /* default " and ' */
	const char *word;           /* extra characters allowed in words */
	int indent;
	const char *unit;           /* indent for a new file, default a tab */
};

extern struct editorSyntax HLDB[];
extern const unsigned int HLDB_ENTRIES;

typedef struct erow {
	int idx;
	int size;
	int rsize;
	char *chars;
	char *render;
	unsigned char *hl;
	int hl_open_comment;
} erow;

struct fmEntry {
	char *name;
	char *path;
	int depth;
	int is_dir;
	int expanded;
};

struct fmState {
	int visible;
	int focused;
	int width;
	int dragging;
	int show_hidden;
	char *root;
	struct fmEntry *entries;
	int count;
	int cursor;
	int scroll;
	int rows;
};

struct imageState {
	int active;
	int fmt;
	int w, h;
	size_t size;
	unsigned char *data;
	size_t len;
	char *path;
	const char *note;

	int proto;
	int proto_known;

	int drawn, drawn_x, drawn_cols, drawn_rows;
	int repaint, shown;
	int cols, rows, left, top;

	unsigned char *conv;
	size_t conv_len;
	int conv_cols, conv_rows;
	int kitty_sent;
};

enum { UNDO_OTHER, UNDO_TYPE, UNDO_SPACE, UNDO_BACK };

struct undoOp {
	int type, y, pos;
	char *old, *new;
	int oldlen, newlen;
};

struct undoStep {
	struct undoOp *ops;
	int nops, cap;
	int cx0, cy0, cx1, cy1;
	int kind;
};

struct undoState {
	struct undoStep *steps;
	int nsteps, capsteps, cur, saved;
	int applying, group, nomerge, stepopen;
	long bytes;
};

struct editorConfig {
	int cx, cy;
	int rx;
	int wantrx;
	int rowoff;
	int coloff;
	int screenrows;
	int screencols;
	int termrows;
	int helprows;
	int help_ctx;
	int nerd;
	int console;                /* TERM=linux */
	int numrows;
	erow *row;
	int dirty;
	int crlf;
	int noeol;
	char *filename;
	char statusmsg[80];
	time_t statusmsg_time;
	struct editorSyntax *syntax;
	int termcols;
	int xoff;
	int linenum;
	int gutter;
	int wrap;
	int rowsub;                 /* first screen line shown of row rowoff */
	int yoff;
	int statusx, statusw;
	int unfocused;
	char *abspath;
	struct fmState fm;
	struct imageState image;
	struct undoState undo;
	int mouse_b, mouse_x, mouse_y, mouse_press;
	struct termios orig_termios;
};

struct abuf {
	char *b;
	int len;
	int cap;
};

#define ABUF_INIT {NULL, 0, 0}

extern struct editorConfig E;
extern volatile sig_atomic_t winch_flag;

/* theme.c */
void themeApply(struct abuf *ab);

/* terminal.c */
void termWrite(const char *buf, int len);
void die(const char *s);
void enableRawMode(void);
int editorReadKey(void);
int getWindowSize(int *rows, int *cols);
void handleSigwinch(int sig);
void editorUpdateLayout(void);

/* input.c */
char *editorPrompt(char *prompt, int help, void (*callback)(char *, int));
void editorClampCursor(void);
void editorProcessKeypress(void);

/* output.c */
void editorScroll(void);
void editorMoveTo(struct abuf *ab, int y, int x);
void editorDrawRows(struct abuf *ab, int picture);
void editorDrawStatusBar(struct abuf *ab);
void editorRefreshScreen(void);
void editorSetStatusMessage(const char *fmt, ...);

/* window.c */
void winInit(void);
void winLayout(int left);
void winDraw(struct abuf *ab);
void winRedraw(void);
void winSplit(int type);
void winCloseFocused(void);
void winMove(int key);
void winBufferClosed(int removed, int next);
void winClick(int x, int y);
void winDrag(int x, int y);
void winWheel(int x, int y, int dir);

/* tabs.c */
int tabsShown(void);
void tabsDraw(struct abuf *ab, int left);
void tabsClick(int x);

/* wrap.c */
int wrapLine(int filerow, int sub, int *start, int *end);
void wrapScroll(void);
void wrapMove(int dir);
void wrapClick(int x, int y);
void wrapScrollBy(int lines);
void editorCursorPos(int *y, int *x);

/* buffer.c */
void bufInit(void);
int bufCount(void);
int bufCurrent(void);
const char *bufName(int i);
int bufDirty(int i);
void bufUse(int i);
void bufSwitch(int i);
int bufOpen(const char *path);
const char *pathWithin(const char *path, const char *dir);
void bufRebase(const char *from, const char *to);
void bufOpenPrompt(void);
void bufClose(void);
void bufCycle(int dir);
int bufDirtyCount(void);

/* fileio.c */
void editorClearBuffer(void);
void editorUpdateAbsPath(void);
int editorOpen(char *filename);
void editorSave(void);

/* quickopen.c */
int quickActive(void);
void quickDraw(struct abuf *ab);
void quickOpen(void);

/* row.c */
int editorRowCxToRx(erow *row, int cx);
int editorRowRxToCx(erow *row, int rx);
int editorRowCxToRidx(erow *row, int cx);
int editorRowRidxToRx(erow *row, int ridx);
int editorRowPrevCx(erow *row, int cx);
int utf8CharLen(const char *s, int avail);
int utf8CharWidth(const char *s, int len);
void editorUpdateRow(erow *row);
void editorInsertRow(int at, char *s, size_t len);
void editorFreeRow(erow *row);
void editorDelRow(int at);
void editorRowSplice(erow *row, int at, int dellen, const char *s, int slen);

/* edit.c */
void editorInsertChar(int c);
void editorInsertNewline(void);
void editorDelChar(void);

/* indent.c */
const char *indentUnit(void);
void editorNewlineIndent(void);
void editorTypeChar(int c);

/* selection.c */
void selectionClear(void);
int selectionActive(void);
void selectionAll(void);
char *selectionText(int *len);
void selectionDelete(void);
void selectionIndent(int dir, const char *unit);
int selectionSpan(erow *row, int *from, int *to, int *eol);
int selectionKey(int c);
int selectionMouse(void);
void selectionLines(int *sy, int *ey);
void selectionShift(int y, int at, int delta);
void selectionMoveRows(int dir);
void selectionStartDrag(void);

/* clipboard.c */
void textInsert(const char *s, int len);
void editorCopy(void);
void editorCut(void);
void editorPaste(void);

/* lines.c */
void editorGoToLine(void);
void editorToggleComment(void);
void editorMoveLines(int dir);

/* paste.c */
void editorBracketedPaste(int keep);

/* undo.c */
void undoReset(void);
void undoMarkSaved(void);
void undoBegin(int kind);
void undoEnd(void);
void undoGroupBegin(void);
void undoGroupEnd(void);
void undoRecordSplice(int y, int pos, const char *old, int oldlen,
					  const char *new, int newlen);
void undoRecordInsRow(int y, const char *s, int len);
void undoRecordDelRow(int y, const char *s, int len);
void editorUndo(void);
void editorRedo(void);

/* find.c */
void editorFind(void);

/* replace.c */
void editorReplace(void);

/* brackets.c */
int bracketIsCode(erow *row, int r);
int bracketScan(int y, int r, int dir, char self, char other, int *my, int *mr);
void bracketsMark(void);
void bracketsRestore(void);

/* syntax.c */
void editorUpdateSyntax(erow *row);
int editorSyntaxToColor(int hl);
void editorSelectSyntaxHighlight(void);

/* fm.c */
void fmClampScroll(void);
void fmEnsureVisible(void);
void fmExpand(int idx);
void fmCollapse(int idx);
int fmSetRoot(const char *path);
void fmReload(void);
void fmGoParent(void);
void fmActivate(int idx);
void fmResize(int delta);
void fmToggle(void);

/* fm_ui.c */
void fmDrawRow(struct abuf *ab, int y);
void fmProcessKey(int c);
void fmHandleMouse(void);

/* image.c */
int imageOpen(FILE *fp, const char *path);
void imageClose(void);
void imageInvalidate(void);
void imageHide(void);
int imagePrepare(void);
void imageDrawRow(struct abuf *ab, int y);
void imageDraw(struct abuf *ab);
const char *imageLabel(char *buf, size_t n);

/* abuf.c */
void abAppend(struct abuf *ab, const char *s, int len);
void abAppendStr(struct abuf *ab, const char *s);
void abFree(struct abuf *ab);
int abAppendText(struct abuf *ab, const char *s, int maxcols);
void abPad(struct abuf *ab, int used, int width);
int utf8Cols(const char *s);

#endif
