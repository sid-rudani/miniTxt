#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

struct termios def_termios;

void disableRAW() { tcsetattr(STDERR_FILENO, TCSAFLUSH, &def_termios); }

void enableRAW() {

  atexit(disableRAW);

  struct termios raw;
  tcgetattr(STDERR_FILENO, &def_termios);

  raw = def_termios;
  raw.c_lflag &= ~(ECHO | ICANON);

  tcsetattr(STDERR_FILENO, TCSAFLUSH, &raw);
}

int main() {
  enableRAW();
  char c;
  while (read(STDERR_FILENO, &c, 1) == 1 && c != 'q') {
    if (iscntrl(c)) {
      printf("%d\n", c);
    } else {
      printf("%d('%c')\n", c, c);
    }
  };
  return 1;
}
