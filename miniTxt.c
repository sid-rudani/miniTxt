#include <termios.h>
#include <unistd.h>

void enableRAW() {
  struct termios raw;
  tcgetattr(STDERR_FILENO, &raw);

  raw.c_lflag &= ~(ECHO);

  tcsetattr(STDERR_FILENO, TCSAFLUSH, &raw);
}

int main() {
  enableRAW();
  char c;
  while (read(STDERR_FILENO, &c, 1) == 1 && c != 'q')
    ;
  return 1;
}
