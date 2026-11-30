/* INCLUDES TO CATER HEADER INCLUDES */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/errno.h>
#include <sys/ioctl.h>
#include <sys/ttycom.h>
#include <termios.h>
#include <unistd.h>

struct editorRow;

struct editorConfig {
  struct termios def_termios;
  struct winsize w;
  int cx, cy;
  int rx;
  int rowoff, coloff;
  int numrows;
  struct editorRow *rows;
  int dirty;
  char *filename;
  char statusmsg[80];
};

struct editorRow {
  int size;
  char *chars;
};

struct editorConfig E;

struct appendBuf {
  char *buf;
  int len;
};

#define CTRL_KEY(k) ((k) & 0x1f)
#define ARROW_LEFT 1000
#define ARROW_RIGHT 1001
#define ARROW_UP 1002
#define ARROW_DOWN 1003
#define DEL_KEY 1004
#define HOME_KEY 1005
#define END_KEY 1006
#define PAGE_UP 1007
#define PAGE_DOWN 1008

void raiseError(const char *s);
void editorInsertChar(int c);
void editorInsertNewline();
void editorDelChar();
void editorSave();
void editorOpen(char *filename);
void editorMoveCursor(int key);

/* APPEND BUFFER */

void appendBuf(struct appendBuf *ab, const char *s, int len) {
  if (len <= 0)
    return;

  char *newbuf = realloc(ab->buf, ab->len + len);

  if (newbuf == NULL)
    return;

  memcpy(&newbuf[ab->len], s, len);

  ab->buf = newbuf;
  ab->len += len;
}

void freeAppendBuf(struct appendBuf *ab) { free(ab->buf); }

/* SCROLLING */

void editorScroll() {
  E.rx = E.cx;

  int screenrows = E.w.ws_row - 2;

  if (screenrows < 1)
    screenrows = 1;

  if (E.cy < E.rowoff)
    E.rowoff = E.cy;

  if (E.cy >= E.rowoff + screenrows)
    E.rowoff = E.cy - screenrows + 1;

  if (E.cx < E.coloff)
    E.coloff = E.cx;

  if (E.cx >= E.coloff + E.w.ws_col)
    E.coloff = E.cx - E.w.ws_col + 1;
}

/* DRAWING */

void editorDrawRows(struct appendBuf *ab) {
  int y;
  int screenrows = E.w.ws_row - 2;

  for (y = 0; y < screenrows; y++) {
    int filerow = y + E.rowoff;

    if (filerow >= E.numrows) {
      if (E.numrows == 0 && y == screenrows / 3) {
        char welcome[80];

        int welcomelen =
            snprintf(welcome, sizeof(welcome), "Text Editor -- version 0.1");

        if (welcomelen > E.w.ws_col)
          welcomelen = E.w.ws_col;

        int padding = (E.w.ws_col - welcomelen) / 2;

        if (padding) {
          appendBuf(ab, "~", 1);
          padding--;
        }

        while (padding--)
          appendBuf(ab, " ", 1);

        appendBuf(ab, welcome, welcomelen);

      } else {
        appendBuf(ab, "~", 1);
      }

    } else {
      int len = E.rows[filerow].size - E.coloff;

      if (len < 0)
        len = 0;

      if (len > E.w.ws_col)
        len = E.w.ws_col;

      if (len > 0)
        appendBuf(ab, &E.rows[filerow].chars[E.coloff], len);
    }

    appendBuf(ab, "\x1b[K", 3);

    if (y < screenrows - 1)
      appendBuf(ab, "\r\n", 2);
  }
}

void editorDrawStatusBar(struct appendBuf *ab) {
  appendBuf(ab, "\x1b[7m", 4);

  char status[80];

  int len = snprintf(status, sizeof(status), "%.20s - %d lines %s",
                     E.filename ? E.filename : "[No Name]", E.numrows,
                     E.dirty ? "(modified)" : "");

  if (len > E.w.ws_col)
    len = E.w.ws_col;

  appendBuf(ab, status, len);

  while (len < E.w.ws_col) {
    appendBuf(ab, " ", 1);
    len++;
  }

  appendBuf(ab, "\x1b[m", 3);
  appendBuf(ab, "\r\n", 2);
}

void editorDrawMessageBar(struct appendBuf *ab) {
  appendBuf(ab, "\x1b[K", 3);

  int len = strlen(E.statusmsg);

  if (len > E.w.ws_col)
    len = E.w.ws_col;

  if (len)
    appendBuf(ab, E.statusmsg, len);
}

/* SCREEN REFRESH */

void editorRefreshScreen() {
  editorScroll();

  struct appendBuf ab = {NULL, 0};

  appendBuf(&ab, "\x1b[?25l", 6);
  appendBuf(&ab, "\x1b[H", 3);

  editorDrawRows(&ab);

  /* Move to status bar row */
  appendBuf(&ab, "\r\n", 2);

  editorDrawStatusBar(&ab);
  editorDrawMessageBar(&ab);

  char cursorpos[32];

  snprintf(cursorpos, sizeof(cursorpos), "\x1b[%d;%dH", (E.cy - E.rowoff) + 1,
           (E.rx - E.coloff) + 1);

  appendBuf(&ab, cursorpos, strlen(cursorpos));
  appendBuf(&ab, "\x1b[?25h", 6);

  write(STDOUT_FILENO, ab.buf, ab.len);

  freeAppendBuf(&ab);
}

/* ERROR HANDLING */

void raiseError(const char *s) {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

/* KEY INPUT */

int readKey() {
  int count;
  char c;

  while ((count = read(STDIN_FILENO, &c, 1)) != 1) {
    if (count == -1 && errno != EAGAIN)
      raiseError("READ");
  }

  if (c == '\x1b') {
    char seq[3];

    if (read(STDIN_FILENO, &seq[0], 1) != 1)
      return '\x1b';

    if (read(STDIN_FILENO, &seq[1], 1) != 1)
      return '\x1b';

    if (seq[0] == '[') {
      if (seq[1] >= '0' && seq[1] <= '9') {
        if (read(STDIN_FILENO, &seq[2], 1) != 1)
          return '\x1b';

        if (seq[2] == '~') {
          switch (seq[1]) {
          case '1':
            return HOME_KEY;

          case '3':
            return DEL_KEY;

          case '4':
            return END_KEY;

          case '5':
            return PAGE_UP;

          case '6':
            return PAGE_DOWN;
          }
        }

      } else {
        switch (seq[1]) {
        case 'A':
          return ARROW_UP;

        case 'B':
          return ARROW_DOWN;

        case 'C':
          return ARROW_RIGHT;

        case 'D':
          return ARROW_LEFT;

        case 'H':
          return HOME_KEY;

        case 'F':
          return END_KEY;
        }
      }
    }

    return '\x1b';
  }

  return c;
}

/* TERMINAL SIZE */

void getWindowSize() {
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &E.w) == -1 || E.w.ws_row == 0)
    raiseError("SIZEGET");
}

/* ROW OPERATIONS */

void editorInsertRow(int at, char *s, size_t len) {
  if (at < 0 || at > E.numrows)
    return;

  E.rows = realloc(E.rows, sizeof(struct editorRow) * (E.numrows + 1));

  memmove(&E.rows[at + 1], &E.rows[at],
          sizeof(struct editorRow) * (E.numrows - at));

  E.rows[at].size = len;
  E.rows[at].chars = malloc(len + 1);

  memcpy(E.rows[at].chars, s, len);
  E.rows[at].chars[len] = '\0';

  E.numrows++;
  E.dirty++;
}

void editorFreeRow(struct editorRow *row) { free(row->chars); }

void editorDelRow(int at) {
  if (at < 0 || at >= E.numrows)
    return;

  editorFreeRow(&E.rows[at]);

  memmove(&E.rows[at], &E.rows[at + 1],
          sizeof(struct editorRow) * (E.numrows - at - 1));

  E.numrows--;
  E.dirty++;
}

/* CHARACTER INSERTION */

void editorRowInsertChar(struct editorRow *row, int at, int c) {
  if (at < 0 || at > row->size)
    at = row->size;

  row->chars = realloc(row->chars, row->size + 2);

  memmove(&row->chars[at + 1], &row->chars[at], row->size - at + 1);

  row->size++;
  row->chars[at] = c;

  E.dirty++;
}

void editorInsertChar(int c) {
  if (E.cy == E.numrows)
    editorInsertRow(E.numrows, "", 0);

  editorRowInsertChar(&E.rows[E.cy], E.cx, c);

  E.cx++;
}

/* CHARACTER DELETION */

void editorRowDelChar(struct editorRow *row, int at) {
  if (at < 0 || at >= row->size)
    return;

  memmove(&row->chars[at], &row->chars[at + 1], row->size - at);

  row->size--;
  E.dirty++;
}

void editorDelChar() {
  if (E.cy == E.numrows)
    return;

  if (E.cx == 0 && E.cy == 0)
    return;

  if (E.cx > 0) {
    editorRowDelChar(&E.rows[E.cy], E.cx - 1);
    E.cx--;

  } else {
    E.cx = E.rows[E.cy - 1].size;

    E.rows[E.cy - 1].chars = realloc(
        E.rows[E.cy - 1].chars, E.rows[E.cy - 1].size + E.rows[E.cy].size + 1);

    memcpy(&E.rows[E.cy - 1].chars[E.rows[E.cy - 1].size], E.rows[E.cy].chars,
           E.rows[E.cy].size + 1);

    E.rows[E.cy - 1].size += E.rows[E.cy].size;

    editorDelRow(E.cy);
    E.cy--;
  }
}

/* NEWLINE INSERTION */

void editorInsertNewline() {
  if (E.cx == 0) {
    editorInsertRow(E.cy, "", 0);

  } else {
    struct editorRow *row = &E.rows[E.cy];

    editorInsertRow(E.cy + 1, &row->chars[E.cx], row->size - E.cx);

    row = &E.rows[E.cy];

    row->size = E.cx;
    row->chars[row->size] = '\0';
  }

  E.cy++;
  E.cx = 0;
}

/* CURSOR MOVEMENT */

void editorMoveCursor(int key) {
  struct editorRow *row = (E.cy >= E.numrows) ? NULL : &E.rows[E.cy];

  switch (key) {
  case ARROW_LEFT:
    if (E.cx > 0)
      E.cx--;

    else if (E.cy > 0) {
      E.cy--;
      E.cx = E.rows[E.cy].size;
    }
    break;

  case ARROW_RIGHT:
    if (row && E.cx < row->size)
      E.cx++;

    else if (row && E.cx == row->size && E.cy < E.numrows - 1) {
      E.cy++;
      E.cx = 0;
    }
    break;

  case ARROW_UP:
    if (E.cy > 0)
      E.cy--;
    break;

  case ARROW_DOWN:
    if (E.cy < E.numrows - 1)
      E.cy++;
    break;
  }

  row = (E.cy >= E.numrows) ? NULL : &E.rows[E.cy];

  int rowlen = row ? row->size : 0;

  if (E.cx > rowlen)
    E.cx = rowlen;
}

/* FILE OPENING */

void editorOpen(char *filename) {
  free(E.filename);
  E.filename = strdup(filename);

  FILE *fp = fopen(filename, "r");

  if (!fp)
    raiseError("OPEN");

  char *line = NULL;
  size_t capacity = 0;
  ssize_t linelen;

  while ((linelen = getline(&line, &capacity, fp)) != -1) {
    while (linelen > 0 &&
           (line[linelen - 1] == '\n' || line[linelen - 1] == '\r'))
      linelen--;

    editorInsertRow(E.numrows, line, linelen);
  }

  free(line);
  fclose(fp);

  E.dirty = 0;
}

/* FILE SAVING */

void editorSave() {
  if (E.filename == NULL) {
    snprintf(E.statusmsg, sizeof(E.statusmsg), "No filename specified!");

    return;
  }

  FILE *fp = fopen(E.filename, "w");

  if (!fp) {
    snprintf(E.statusmsg, sizeof(E.statusmsg), "Can't save file!");

    return;
  }

  int i;
  size_t totalbytes = 0;

  for (i = 0; i < E.numrows; i++) {
    totalbytes += fwrite(E.rows[i].chars, 1, E.rows[i].size, fp);

    totalbytes += fwrite("\n", 1, 1, fp);
  }

  fclose(fp);

  E.dirty = 0;

  snprintf(E.statusmsg, sizeof(E.statusmsg), "%zu bytes written to disk",
           totalbytes);
}

/* KEY PROCESSING */

void processKey() {
  int c = readKey();

  static int quit_count = 0;

  switch (c) {
  case CTRL_KEY('q'):
    if (E.dirty && quit_count < 1) {
      snprintf(E.statusmsg, sizeof(E.statusmsg),
               "Unsaved changes! Press Ctrl-Q again to quit.");

      quit_count++;
      return;
    }

    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);

    exit(0);
    break;

  case CTRL_KEY('s'):
    editorSave();
    break;

  case HOME_KEY:
    E.cx = 0;
    break;

  case END_KEY:
    if (E.cy < E.numrows)
      E.cx = E.rows[E.cy].size;
    break;

  case PAGE_UP:
  case PAGE_DOWN: {
    int times = E.w.ws_row - 2;

    while (times--)
      editorMoveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);

  } break;

  case ARROW_UP:
  case ARROW_DOWN:
  case ARROW_LEFT:
  case ARROW_RIGHT:
    editorMoveCursor(c);
    break;

  case DEL_KEY:
  case CTRL_KEY('h'):
  case 127:
    editorDelChar();
    break;

  case '\r':
    editorInsertNewline();
    break;

  case '\x1b':
    break;

  default:
    if (!iscntrl(c))
      editorInsertChar(c);
    break;
  }

  quit_count = 0;
}

/* RAW MODE */

void disableRAW() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.def_termios) == -1)
    raiseError("TCSETATTR");
}

void enableRAW() {
  atexit(disableRAW);

  struct termios raw;

  if (tcgetattr(STDIN_FILENO, &E.def_termios) == -1)
    raiseError("TCGETATTR");

  raw = E.def_termios;

  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
  raw.c_oflag &= ~(OPOST);
  raw.c_cflag |= (CS8);
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    raiseError("TCSETATTR");
}

/* INITIALIZATION */

void initEditor() {
  E.cx = 0;
  E.cy = 0;
  E.rx = 0;

  E.rowoff = 0;
  E.coloff = 0;

  E.numrows = 0;
  E.rows = NULL;

  E.dirty = 0;
  E.filename = NULL;

  E.statusmsg[0] = '\0';

  getWindowSize();
}

/* MAIN */

int main(int argc, char *argv[]) {
  enableRAW();

  initEditor();

  if (argc >= 2)
    editorOpen(argv[1]);

  while (1) {
    editorRefreshScreen();
    processKey();
  }

  return 0;
}
