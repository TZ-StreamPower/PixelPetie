// Dumps one coworker frame as 16x16 RGBA to stdout (used by make_app_icon.py).
// Build: g++ -std=c++17 -Icore/include -x c tools/sprite_dump.c -x c++ $(find core/src -name "*.cpp") -o /tmp/sprite_dump
#include <stdio.h>
#include <stdlib.h>
#include "pixelpetie/office_c.h"
int main(int argc, char** argv) {
  int c = atoi(argv[1]), f = atoi(argv[2]);
  unsigned char buf[16*16*4];
  ppo_render_coworker((unsigned char)c, f, 1, 0, buf);
  fwrite(buf, 1, sizeof buf, stdout);
  return 0;
}
