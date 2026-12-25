#include "flint.h"

#define IMG_MAX_BYTES (128L * 1024 * 1024)
#define KITTY_ID 77
#define KITTY_CHUNK 3072
#define CARD_ROWS 7

static const char *formatNames[] = {"", "PNG", "JPEG", "GIF", "BMP", "WebP"};

/*** format sniffing ***/

static unsigned le16(const unsigned char *p) {
	return p[0] | p[1] << 8;
}

static unsigned le32(const unsigned char *p) {
	return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24;
}

static unsigned be32(const unsigned char *p) {
	return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

static int imageKind(const unsigned char *b, size_t n) {
	if (n >= 8 && !memcmp(b, "\x89PNG\r\n\x1a\n", 8)) return IMG_PNG;
	if (n >= 3 && b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF) return IMG_JPEG;
	if (n >= 6 && (!memcmp(b, "GIF87a", 6) || !memcmp(b, "GIF89a", 6)))
		return IMG_GIF;
	if (n >= 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WEBP", 4))
		return IMG_WEBP;
	if (n >= 18 && b[0] == 'B' && b[1] == 'M') {
		unsigned dib = le32(b + 14);
		if (dib == 12 || dib == 40 || dib == 52 || dib == 56 || dib == 64 ||
				dib == 108 || dib == 124)
			return IMG_BMP;
	}
	return IMG_UNKNOWN;
}

static int jpegDims(const unsigned char *b, size_t n, int *w, int *h) {
	size_t i = 2;
	while (i + 9 < n) {
		if (b[i] != 0xFF) {
			i++;
			continue;
		}
		int m = b[i + 1];
		if (m == 0xFF) {
			i++;
		} else if (m == 0x01 || (m >= 0xD0 && m <= 0xD8)) {
			i += 2;
		} else if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
			*h = b[i + 5] << 8 | b[i + 6];
			*w = b[i + 7] << 8 | b[i + 8];
			return 0;
		} else {
			i += 2 + (b[i + 2] << 8 | b[i + 3]);
		}
	}
	return -1;
}

static int webpDims(const unsigned char *b, size_t n, int *w, int *h) {
	if (n < 30) return -1;
	if (!memcmp(b + 12, "VP8X", 4)) {
		*w = 1 + (b[24] | b[25] << 8 | b[26] << 16);
		*h = 1 + (b[27] | b[28] << 8 | b[29] << 16);
		return 0;
	}
	if (!memcmp(b + 12, "VP8L", 4) && b[20] == 0x2F) {
		unsigned v = le32(b + 21);
		*w = 1 + (v & 0x3FFF);
		*h = 1 + ((v >> 14) & 0x3FFF);
		return 0;
	}
	if (!memcmp(b + 12, "VP8 ", 4)) {
		*w = le16(b + 26) & 0x3FFF;
		*h = le16(b + 28) & 0x3FFF;
		return 0;
	}
	return -1;
}

static void imageDims(int fmt, const unsigned char *b, size_t n, int *w, int *h) {
	*w = *h = 0;
	switch (fmt) {
		case IMG_PNG:
			if (n >= 24) {
				*w = be32(b + 16);
				*h = be32(b + 20);
			}
			break;
		case IMG_GIF:
			if (n >= 10) {
				*w = le16(b + 6);
				*h = le16(b + 8);
			}
			break;
		case IMG_BMP:
			if (n >= 26) {
				*w = (int)le32(b + 18);
				*h = (int)le32(b + 22);
				if (*h < 0) *h = -*h;
			}
			break;
		case IMG_JPEG:
			jpegDims(b, n, w, h);
			break;
		case IMG_WEBP:
			webpDims(b, n, w, h);
			break;
	}
	if (*w < 0 || *h < 0) *w = *h = 0;
}

/*** terminal capabilities ***/

static int hasSixel(void) {
	if (write(STDOUT_FILENO, "\x1b[c", 3) != 3) return 0;

	char buf[64];
	int n = 0;
	/* each empty read takes 100ms, so a slow link gets about half a second */
	for (int tries = 0; tries < 5 && n == 0; tries++) {
		while (n < (int)sizeof(buf) - 1) {
			if (read(STDIN_FILENO, &buf[n], 1) != 1) break;
			if (buf[n++] == 'c') goto done;
		}
	}
done:
	buf[n] = '\0';

	char *p = strstr(buf, "\x1b[?");
	if (!p) return 0;
	for (p += 3; *p && *p != 'c'; p++) {
		if (atoi(p) == 4) return 1;
		p = strchr(p, ';');
		if (!p) break;
	}
	return 0;
}

static int detectProtocol(void) {
	const char *force = getenv("FLINT_IMAGE_PROTOCOL");
	if (force) {
		if (!strcasecmp(force, "kitty")) return IMG_PROTO_KITTY;
		if (!strcasecmp(force, "iterm2")) return IMG_PROTO_ITERM2;
		if (!strcasecmp(force, "sixel")) return IMG_PROTO_SIXEL;
		if (!strcasecmp(force, "none")) return IMG_PROTO_NONE;
	}

	const char *term = getenv("TERM");
	const char *prog = getenv("TERM_PROGRAM");
	const char *lc = getenv("LC_TERMINAL");
	int muxed = getenv("TMUX") || (term && !strncmp(term, "screen", 6));

	if (!muxed) {
		if (getenv("KITTY_WINDOW_ID") || (term && (strstr(term, "kitty") ||
				strstr(term, "ghostty"))) || (prog && !strcmp(prog, "ghostty")))
			return IMG_PROTO_KITTY;
		if ((prog && (!strcmp(prog, "iTerm.app") || !strcmp(prog, "WezTerm"))) ||
				(lc && !strcmp(lc, "iTerm2")))
			return IMG_PROTO_ITERM2;
	}
	return hasSixel() ? IMG_PROTO_SIXEL : IMG_PROTO_NONE;
}

static void cellSize(int *cw, int *ch) {
	struct winsize ws;
	*cw = 8;
	*ch = 16;
	if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row &&
			ws.ws_xpixel >= ws.ws_col && ws.ws_ypixel >= ws.ws_row) {
		*cw = ws.ws_xpixel / ws.ws_col;
		*ch = ws.ws_ypixel / ws.ws_row;
	}
}

/*** converters ***/

/* Runs argv without a shell and returns its stdout, or NULL if the program
 * is missing, fails or prints nothing. */
static unsigned char *runCmd(char *const argv[], size_t *outlen) {
	int fd[2];
	if (pipe(fd) == -1) return NULL;

	pid_t pid = fork();
	if (pid == -1) {
		close(fd[0]);
		close(fd[1]);
		return NULL;
	}
	if (pid == 0) {
		int nul = open("/dev/null", O_RDWR);
		if (nul != -1) {
			dup2(nul, STDIN_FILENO);
			dup2(nul, STDERR_FILENO);
		}
		dup2(fd[1], STDOUT_FILENO);
		close(fd[0]);
		close(fd[1]);
		execvp(argv[0], argv);
		_exit(127);
	}
	close(fd[1]);

	unsigned char *out = NULL;
	size_t n = 0, cap = 0;
	for (;;) {
		if (cap - n < 65536) {
			cap = cap ? cap * 2 : 262144;
			unsigned char *tmp = realloc(out, cap);
			if (!tmp) break;
			out = tmp;
		}
		ssize_t r = read(fd[0], out + n, cap - n);
		if (r > 0) n += r;
		else if (r == 0 || errno != EINTR) break;
		if (n > (size_t)IMG_MAX_BYTES) break;
	}
	close(fd[0]);

	int status = 0;
	while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
	if (!out || !WIFEXITED(status) || WEXITSTATUS(status) != 0 || n == 0) {
		free(out);
		return NULL;
	}
	*outlen = n;
	return out;
}

/* A file argument that no tool can mistake for an option. */
static char *fileArg(const char *path, const char *suffix) {
	size_t n = strlen(path) + strlen(suffix) + 3;
	char *s = malloc(n);
	if (s) snprintf(s, n, "%s%s%s", path[0] == '-' ? "./" : "", path, suffix);
	return s;
}

static void trimEnd(unsigned char *buf, size_t *len) {
	while (*len > 0 && (buf[*len - 1] == '\n' || buf[*len - 1] == '\r')) (*len)--;
}

static unsigned char *convertSixel(int cols, int rows, size_t *len) {
	int cw, ch;
	cellSize(&cw, &ch);
	char wpx[16], hpx[16], cells[24], geom[40];
	snprintf(wpx, sizeof(wpx), "%d", cols * cw);
	snprintf(hpx, sizeof(hpx), "%d", rows * ch);
	snprintf(cells, sizeof(cells), "%dx%d", cols, rows);
	snprintf(geom, sizeof(geom), "%sx%s>", wpx, hpx);

	char *plain = fileArg(E.image.path, "");
	char *frame = fileArg(E.image.path, "[0]");
	unsigned char *out = NULL;
	if (plain && frame) {
		char *const sixel[] = {"img2sixel", "-w", wpx, "-h", hpx, plain, NULL};
		char *const chafa[] = {"chafa", "-f", "sixels", "-s", cells, plain, NULL};
		char *const magick[] = {"magick", frame, "-resize", geom, "sixel:-", NULL};
		char *const convert[] = {"convert", frame, "-resize", geom, "sixel:-", NULL};
		if (!(out = runCmd(sixel, len)) && !(out = runCmd(chafa, len)) &&
				!(out = runCmd(magick, len)))
			out = runCmd(convert, len);
		if (out) trimEnd(out, len);
	}
	free(plain);
	free(frame);
	return out;
}

static unsigned char *convertPng(size_t *len) {
	char *frame = fileArg(E.image.path, "[0]");
	unsigned char *out = NULL;
	if (frame) {
		char *const magick[] = {"magick", frame, "png:-", NULL};
		char *const convert[] = {"convert", frame, "png:-", NULL};
		if (!(out = runCmd(magick, len))) out = runCmd(convert, len);
	}
	free(frame);
	return out;
}

/*** state ***/

int imageOpen(FILE *fp, const char *path) {
	unsigned char head[32];
	size_t n = fread(head, 1, sizeof(head), fp);
	int fmt = imageKind(head, n);
	if (fmt == IMG_UNKNOWN) {
		rewind(fp);
		return 0;
	}

	imageClose();
	struct imageState *im = &E.image;
	im->active = 1;
	im->fmt = fmt;
	im->path = strdup(path);

	struct stat st;
	if (fstat(fileno(fp), &st) == 0) im->size = st.st_size;
	if (im->size > 0 && im->size <= (size_t)IMG_MAX_BYTES) {
		im->data = malloc(im->size);
		rewind(fp);
		if (im->data && fread(im->data, 1, im->size, fp) == im->size) {
			im->len = im->size;
			imageDims(fmt, im->data, im->len, &im->w, &im->h);
		} else {
			free(im->data);
			im->data = NULL;
		}
	}

	if (!im->proto_known) {
		im->proto = detectProtocol();
		im->proto_known = 1;
	}
	return 1;
}

void imageClose(void) {
	struct imageState *im = &E.image;
	if (!im->active) return;

	if (im->kitty_sent) {
		char cmd[48];
		int n = snprintf(cmd, sizeof(cmd), "\x1b_Ga=d,d=I,i=%d,q=2\x1b\\", KITTY_ID);
		termWrite(cmd, n);
	}
	free(im->path);
	free(im->data);
	free(im->conv);

	int proto = im->proto, known = im->proto_known;
	memset(im, 0, sizeof(*im));
	im->proto = proto;
	im->proto_known = known;
}

/* Takes the picture off the screen while its buffer stays open. */
void imageHide(void) {
	struct imageState *im = &E.image;
	if (im->active && im->kitty_sent) {
		char cmd[48];
		int n = snprintf(cmd, sizeof(cmd), "\x1b_Ga=d,d=I,i=%d,q=2\x1b\\", KITTY_ID);
		termWrite(cmd, n);
		im->kitty_sent = 0;
	}
	im->drawn = 0;
}

void imageInvalidate(void) {
	E.image.drawn = 0;
}

static const char *baseName(const char *path) {
	const char *slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

static void formatSize(char *buf, size_t n, size_t bytes) {
	if (bytes < 1024) snprintf(buf, n, "%zu B", bytes);
	else if (bytes < 1024 * 1024) snprintf(buf, n, "%.1f KB", bytes / 1024.0);
	else snprintf(buf, n, "%.1f MB", bytes / (1024.0 * 1024.0));
}

const char *imageLabel(char *buf, size_t n) {
	struct imageState *im = &E.image;
	if (im->w > 0 && im->h > 0)
		snprintf(buf, n, "%s %dx%d", formatNames[im->fmt], im->w, im->h);
	else
		snprintf(buf, n, "%s", formatNames[im->fmt]);
	return buf;
}

/* Fits the image into the editor area, never scaling it up. One row above
 * and two below are kept free for the margin and the caption. */
static void imageLayout(void) {
	struct imageState *im = &E.image;
	int cw, ch;
	cellSize(&cw, &ch);

	int availc = E.screencols - 2;
	int availr = E.screenrows - 3;
	if (availc < 1) availc = 1;
	if (availr < 1) availr = 1;

	im->cols = availc;
	im->rows = availr;
	if (im->w > 0 && im->h > 0) {
		double s = (double)availc * cw / im->w;
		double sv = (double)availr * ch / im->h;
		if (sv < s) s = sv;
		if (s > 1.0) s = 1.0;
		im->cols = (int)(im->w * s / cw + 0.5);
		im->rows = (int)(im->h * s / ch + 0.5);
		if (im->cols < 1) im->cols = 1;
		if (im->rows < 1) im->rows = 1;
		if (im->cols > availc) im->cols = availc;
		if (im->rows > availr) im->rows = availr;
	}

	im->top = (E.screenrows - (im->rows + 2)) / 2;
	if (im->top < 0) im->top = 0;
	im->left = (E.screencols - im->cols) / 2;
	if (im->left < 0) im->left = 0;
}

static void imageEncode(void) {
	struct imageState *im = &E.image;
	im->shown = 0;
	im->note = NULL;

	if (!im->data) {
		im->note = "Too large to preview";
	} else if (im->proto == IMG_PROTO_NONE) {
		im->note = "This terminal can't show images";
	} else if (im->w <= 0 || im->h <= 0) {
		im->note = "Couldn't read the image size";
	} else if (im->proto == IMG_PROTO_KITTY) {
		if (im->fmt != IMG_PNG && !im->conv)
			im->conv = convertPng(&im->conv_len);
		im->shown = (im->fmt == IMG_PNG || im->conv);
		if (!im->shown) im->note = "Install ImageMagick to show this format";
	} else if (im->proto == IMG_PROTO_ITERM2) {
		im->shown = 1;
	} else {
		if (!im->conv || im->conv_cols != im->cols || im->conv_rows != im->rows) {
			free(im->conv);
			im->conv = convertSixel(im->cols, im->rows, &im->conv_len);
			im->conv_cols = im->cols;
			im->conv_rows = im->rows;
		}
		im->shown = (im->conv != NULL);
		if (!im->shown) im->note = "Install img2sixel, chafa or ImageMagick";
	}
}

/* Called before each frame. Returns 1 when the image area has to be painted
 * again, which is only when the layout changed: otherwise the picture is
 * left on screen as it is. */
int imagePrepare(void) {
	struct imageState *im = &E.image;
	if (!im->active) return 0;

	imageLayout();
	if (im->drawn && im->drawn_x == E.xoff && im->drawn_cols == E.screencols &&
			im->drawn_rows == E.screenrows) {
		im->repaint = 0;
		return 0;
	}

	imageEncode();
	im->repaint = 1;
	im->drawn = 1;
	im->drawn_x = E.xoff;
	im->drawn_cols = E.screencols;
	im->drawn_rows = E.screenrows;
	return 1;
}

/*** drawing ***/

/* Encodes n bytes (a multiple of 3 unless it is the last piece) into enc
 * and returns the number of characters written. */
static int base64(const unsigned char *s, size_t n, char *enc) {
	static const char t[] =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	int e = 0;
	for (size_t i = 0; i < n; i += 3) {
		unsigned v = s[i] << 16;
		if (i + 1 < n) v |= s[i + 1] << 8;
		if (i + 2 < n) v |= s[i + 2];
		enc[e++] = t[v >> 18];
		enc[e++] = t[(v >> 12) & 63];
		enc[e++] = (i + 1 < n) ? t[(v >> 6) & 63] : '=';
		enc[e++] = (i + 2 < n) ? t[v & 63] : '=';
	}
	return e;
}

static void centered(struct abuf *ab, const char *s, int width) {
	int cols = utf8Cols(s);
	if (cols > width) cols = width;
	abPad(ab, 0, (width - cols) / 2);
	abAppendText(ab, s, width);
}

static void repeat(struct abuf *ab, const char *s, int n) {
	while (n-- > 0) abAppendStr(ab, s);
}

/* One row of the image area when it is being repainted: the caption under
 * a picture, or a small card when there is nothing to draw. */
void imageDrawRow(struct abuf *ab, int y) {
	struct imageState *im = &E.image;
	if (!im->repaint) return;

	char info[96], size[24], line[320];
	formatSize(size, sizeof(size), im->size);
	imageLabel(info, sizeof(info));
	const char *name = baseName(E.filename ? E.filename : "");

	if (im->shown) {
		if (y == im->top + im->rows + 1) {
			snprintf(line, sizeof(line), "%s \xC2\xB7 %s \xC2\xB7 %s", name, info, size);
			abAppendStr(ab, "\x1b[2m");
			centered(ab, line, E.screencols);
			abAppendStr(ab, "\x1b[m");
		}
		abAppendStr(ab, "\x1b[K");
		return;
	}

	snprintf(line, sizeof(line), "%s \xC2\xB7 %s", info, size);
	const char *text[CARD_ROWS] = {NULL, NULL, name, line, NULL, im->note, NULL};

	int inner = 0;
	for (int i = 0; i < CARD_ROWS; i++)
		if (text[i] && utf8Cols(text[i]) > inner) inner = utf8Cols(text[i]);
	inner += 4;
	if (inner > E.screencols - 2) inner = E.screencols - 2;
	if (inner < 2) inner = 2;

	int row = y - (E.screenrows - CARD_ROWS) / 2;
	if (row >= 0 && row < CARD_ROWS) {
		abPad(ab, 0, (E.screencols - (inner + 2)) / 2);
		abAppendStr(ab, "\x1b[2m");
		if (row == 0 || row == CARD_ROWS - 1) {
			abAppendStr(ab, row ? "\xE2\x95\xB0" : "\xE2\x95\xAD");
			repeat(ab, "\xE2\x94\x80", inner);
			abAppendStr(ab, row ? "\xE2\x95\xAF" : "\xE2\x95\xAE");
		} else {
			abAppendStr(ab, "\xE2\x94\x82\x1b[m");
			int used = 0;
			if (text[row]) {
				abAppendStr(ab, row == 2 ? "\x1b[1m" : "\x1b[2m");
				abPad(ab, 0, 2);
				used = 2 + abAppendText(ab, text[row], inner - 4);
				abAppendStr(ab, "\x1b[m");
			}
			abPad(ab, used, inner);
			abAppendStr(ab, "\x1b[2m\xE2\x94\x82");
		}
		abAppendStr(ab, "\x1b[m");
	}
	abAppendStr(ab, "\x1b[K");
}

static void kittyTransmit(struct abuf *ab, const unsigned char *src, size_t len) {
	char enc[KITTY_CHUNK / 3 * 4];
	for (size_t off = 0; off < len; off += KITTY_CHUNK) {
		size_t n = len - off;
		if (n > KITTY_CHUNK) n = KITTY_CHUNK;
		int more = (off + n < len);

		char head[64];
		int hl = off == 0
			? snprintf(head, sizeof(head), "\x1b_Ga=t,f=100,i=%d,q=2,m=%d;", KITTY_ID, more)
			: snprintf(head, sizeof(head), "\x1b_Gm=%d,q=2;", more);
		abAppend(ab, head, hl);
		abAppend(ab, enc, base64(src + off, n, enc));
		abAppend(ab, "\x1b\\", 2);
	}
}

static void iterm2Transmit(struct abuf *ab, const unsigned char *src, size_t len) {
	char head[128];
	int hl = snprintf(head, sizeof(head),
		"\x1b]1337;File=inline=1;size=%zu;width=%d;height=%d;preserveAspectRatio=1:",
		len, E.image.cols, E.image.rows);
	abAppend(ab, head, hl);

	char enc[KITTY_CHUNK / 3 * 4];
	for (size_t off = 0; off < len; off += KITTY_CHUNK) {
		size_t n = len - off;
		if (n > KITTY_CHUNK) n = KITTY_CHUNK;
		abAppend(ab, enc, base64(src + off, n, enc));
	}
	abAppend(ab, "\x07", 1);
}

/* The picture itself, written after the rest of the frame. */
void imageDraw(struct abuf *ab) {
	struct imageState *im = &E.image;
	if (!im->active || !im->repaint || !im->shown) return;

	char buf[160];
	snprintf(buf, sizeof(buf), "\x1b[%d;%dH", im->top + 1, E.xoff + im->left + 1);
	abAppendStr(ab, buf);

	switch (im->proto) {
		case IMG_PROTO_KITTY: {
			snprintf(buf, sizeof(buf), "\x1b_Ga=d,d=i,i=%d,q=2\x1b\\", KITTY_ID);
			abAppendStr(ab, buf);
			if (!im->kitty_sent) {
				if (im->fmt == IMG_PNG) kittyTransmit(ab, im->data, im->len);
				else kittyTransmit(ab, im->conv, im->conv_len);
				im->kitty_sent = 1;
			}
			snprintf(buf, sizeof(buf), "\x1b_Ga=p,i=%d,c=%d,r=%d,C=1,q=2\x1b\\",
					 KITTY_ID, im->cols, im->rows);
			abAppendStr(ab, buf);
			break;
		}
		case IMG_PROTO_ITERM2:
			iterm2Transmit(ab, im->data, im->len);
			break;
		case IMG_PROTO_SIXEL:
			abAppend(ab, (char *)im->conv, im->conv_len);
			break;
	}
}
