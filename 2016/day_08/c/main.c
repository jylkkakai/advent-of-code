#include "../../../include/strslice.h"
#include <stdio.h>
#include <stdlib.h>

// #define gw 7
// #define gh 3
#define gw 50
#define gh 6

void print_grid(int *grid) {
  for (int i = 0; i < gh; i++) {
    for (int j = 0; j < gw; j++) {
      char c = '.';
      if (grid[i * gw + j])
        c = '#';
      // printf("%i ", grid[i * gw + j]);
      printf("%c", c);
    }
    printf("\n");
  }
}

int main() {
  strslice_t file = slc_read_file("../input.txt");
  // strslice_t file = slc_read_file("../example.txt");
  if (file.data == NULL) {
    return 1;
  }
  int grid[gw * gh] = {0};
  int resgrid[gw * gh] = {0};

  strslice_t rest = file, line;
  while (slc_next_line(&rest, &line)) {
    strslice_t cmd = slc_shiftc(&line, ' ');

    if (slc_eq(cmd, SLC("rect"))) {
      // rect 3x2
      long long w = 0, h = 0;
      slc_next_int(&line, &w);
      slc_next_int(&line, &h);
      for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
          grid[i * gw + j] = true;
        }
      }

    } else if (slc_eq(cmd, SLC("rotate"))) {
      // rotate column x=1 by 1  /  rotate row y=0 by 4
      strslice_t axis = slc_shiftc(&line, ' ');
      long long start_ll = 0, num_ll = 0;
      slc_next_int(&line, &start_ll);
      slc_next_int(&line, &num_ll);
      int start = (int)start_ll;
      int num = (int)num_ll;

      if (slc_eq(axis, SLC("column"))) {
        for (int i = 0; i < gh; i++) {
          resgrid[(i + num) % gh] = grid[i * gw + start];
        }
        for (int i = 0; i < gh; i++) {
          grid[i * gw + start] = resgrid[i];
        }

      } else if (slc_eq(axis, SLC("row"))) {
        for (int i = 0; i < gw; i++) {
          resgrid[(i + num) % gw] = grid[start * gw + i];
        }
        for (int i = 0; i < gw; i++) {
          grid[start * gw + i] = resgrid[i];
        }
      }
    }
    // print_grid(grid);
    // printf("----------\n");
  }
  int res = 0;
  for (int i = 0; i < gw * gh; i++) {
    if (grid[i] == 1)
      res++;
  }
  printf("%i\n", res);

  print_grid(grid);
  slc_free(file);
  return 0;
}
