#ifndef FLINT_H
#define FLINT_H

/*** includes ***/

#define _DEFAULT_SOURCE
#define _BSD_SOURCE
#define _GNU_SOURCE

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

/*** defines ***/

#define FLINT_VERSION "0.0.1"
#define FLINT_TAB_STOP 8
#define FLINT_QUIT_TIMES 3

#define CTRL_KEY(k) ((k) & 0x1f)

/* File manager (sidebar). Terminals can't send Ctrl+. so the toggle is
 * Ctrl-E ("explorer"); change FM_TOGGLE_KEY to rebind it. */
#define FM_TOGGLE_KEY CTRL_KEY('e')
#define FM_DEFAULT_WIDTH 28
#define FM_MIN_WIDTH 14
#define FM_MIN_EDITOR_COLS 20
#define FM_RESIZE_STEP 2
#define FM_HEADER_ROWS 2

/* Bottom of the screen, like nano: the status bar and message bar are
 * followed by FLINT_HELP_ROWS rows of shortcuts. The shortcuts are hidden
 * on terminals shorter than FLINT_HELP_MIN_TERMROWS so the text area never
 * gets squashed. */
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
	MOUSE_EVENT
};

enum editorHighlight {
	HL_NORMAL = 0,
	HL_COMMENT,
	HL_MLCOMMENT,
	HL_KEYWORD1,
	HL_KEYWORD2,
	HL_STRING,
	HL_NUMBER,
	HL_MATCH
};

/* Which set of shortcuts the bottom bar shows. */
enum helpContext {
	HELP_EDITOR = 0,
	HELP_EXPLORER,
	HELP_PROMPT,
	HELP_FIND,
	HELP_REPLACE_WITH,
	HELP_REPLACE_ASK
};

#define HL_HIGHLIGHT_NUMBERS (1<<0)
#define HL_HIGHLIGHT_STRINGS (1<<1)

/*** data ***/

struct editorSyntax {
	char *filetype;
	char **filematch;
	char **keywords;
	char *singleline_comment_start;
	char *multiline_comment_start;
	char *multiline_comment_end;
	int flags;
};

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
	char *pending;
};

struct editorConfig {
	int cx, cy;
	int rx;
	int rowoff;
	int coloff;
	int screenrows;
	int screencols;
	int termrows;
	int helprows;
	int help_ctx;
	int nerd;
	int numrows;
	erow *row;
	int dirty;
	char *filename;
	char statusmsg[80];
	time_t statusmsg_time;
	struct editorSyntax *syntax;
	int termcols;
	int xoff;
	char *abspath;
	struct fmState fm;
	int mouse_b, mouse_x, mouse_y, mouse_press;
	struct termios orig_termios;
};

struct abuf {
	char *b;
	int len;
};

#define ABUF_INIT {NULL, 0}

extern struct editorConfig E;
extern volatile sig_atomic_t winch_flag;

/*** prototypes ***/

/* terminal.c: terminal & layout */
void termWrite(const char *buf, int len);
void die(const char *s);
void disableRawMode(void);
void enableRawMode(void);
int editorReadKey(void);
int getCursorPosition(int *rows, int *cols);
int getWindowSize(int *rows, int *cols);
void handleSigwinch(int sig);
void editorUpdateLayout(void);
void editorHandleResize(void);

/* syntax.c: syntax highlighting */
void editorUpdateSyntax(erow *row);
int editorSyntaxToColor(int hl);
void editorSelectSyntaxHighlight(void);

/* row.c: row operations */
int editorRowCxToRx(erow *row, int cx);
int editorRowRxToCx(erow *row, int rx);
void editorUpdateRow(erow *row);
void editorInsertRow(int at, char *s, size_t len);
void editorFreeRow(erow *row);
void editorDelRow(int at);
void editorRowInsertChar(erow *row, int at, int c);
void editorRowAppendString(erow *row, char *s, size_t len);
void editorRowDelChar(erow *row, int at);

/* edit.c: editing */
void editorInsertChar(int c);
void editorInsertNewline(void);
void editorDelChar(void);

/* fileio.c: file i/o */
void editorClearBuffer(void);
void editorUpdateAbsPath(void);
int editorOpen(char *filename);
void editorSave(void);

/* find.c: find */
void editorFind(void);

/* replace.c: search and replace */
void editorReplace(void);

/* abuf.c: append buffer */
void abAppend(struct abuf *ab, const char *s, int len);
void abAppendStr(struct abuf *ab, const char *s);
void abFree(struct abuf *ab);
int abAppendText(struct abuf *ab, const char *s, int maxcols);

/* output.c: screen output */
void editorScroll(void);
void editorDrawRows(struct abuf *ab);
void editorDrawStatusBar(struct abuf *ab);
void editorDrawMessageBar(struct abuf *ab);
void editorDrawHelpBar(struct abuf *ab);
void editorRefreshScreen(void);
void editorSetStatusMessage(const char *fmt, ...);

/* input.c: keyboard input */
char *editorPrompt(char *prompt, int help, void (*callback)(char *, int));
void editorMoveCursor(int key);
void editorProcessKeypress(void);

/* fm.c: file manager: tree & actions */
void fmClampScroll(void);
void fmEnsureVisible(void);
void fmExpand(int idx);
void fmCollapse(int idx);
int fmSetRoot(const char *path);
void fmReload(void);
void fmGoParent(void);
void fmOpenFile(int idx);
void fmActivate(int idx);
void fmResize(int delta);
void fmToggle(void);

/* fm_ui.c: file manager: drawing, keys & mouse */
void fmDrawRow(struct abuf *ab, int y);
void fmProcessKey(int c);
void fmHandleMouse(void);

/* main.c: init */
void initEditor(void);

#endif