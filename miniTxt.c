#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

struct termios def_termios;

void raiseError(const char *s) {
  perror(s);
  exit(1);
}

void disableRAW() {
  if (tcsetattr(STDERR_FILENO, TCSAFLUSH, &def_termios) == -1)
    raiseError("TCSETATTR");
}

void enableRAW() {

  atexit(disableRAW);

  struct termios raw;
  if (tcgetattr(STDERR_FILENO, &def_termios) == -1)
    raiseError("TCGETATTR");

  raw = def_termios;

  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
  raw.c_oflag &= ~(OPOST);
  raw.c_cflag |= (CS8);
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 1;
  if (tcsetattr(STDERR_FILENO, TCSAFLUSH, &raw) == -1)
    raiseError("TCSETATTR");
}

int main() {
  enableRAW();
  while (1) {
    char c;
    read(STDERR_FILENO, &c, 1);
    if (iscntrl(c)) {
      printf("%d\r\n", c);
    } else {
      printf("%d('%c')\r\n", c, c);
    }
    if (c == 'q')
      break;
  };
  return 1;
}
