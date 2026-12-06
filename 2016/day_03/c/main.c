#include "../../../include/strslice.h"
#include <stdio.h>
#include <stdlib.h>

static bool is_triangle(long long a, long long b, long long c) {
  return a + b > c && a + c > b && b + c > a;
}

void part1(FILE *f) {

  int count = 0;
  size_t buf_len = 32;
  char *buf = NULL;

  while (getline(&buf, &buf_len, f) != -1) {
    strslice_t ss = slc_from_cstr(buf);
    long long a = 0, b = 0, c = 0;
    slc_parse_int(&ss, &a);
    slc_parse_int(&ss, &b);
    slc_parse_int(&ss, &c);
    if (is_triangle(a, b, c))
      count++;
  }

  printf("Part 1: %d\n", count);
  free(buf);
}

void part2(FILE *f) {

  int count = 0;
  size_t buf_len1 = 0, buf_len2 = 0, buf_len3 = 0;
  char *buf1 = NULL;
  char *buf2 = NULL;
  char *buf3 = NULL;

  while (getline(&buf1, &buf_len1, f) != -1 &&
         getline(&buf2, &buf_len2, f) != -1 &&
         getline(&buf3, &buf_len3, f) != -1) {
    strslice_t ss1 = slc_from_cstr(buf1);
    strslice_t ss2 = slc_from_cstr(buf2);
    strslice_t ss3 = slc_from_cstr(buf3);
    for (size_t i = 0; i < 3; i++) {
      long long a = 0, b = 0, c = 0;
      slc_parse_int(&ss1, &a);
      slc_parse_int(&ss2, &b);
      slc_parse_int(&ss3, &c);
      if (is_triangle(a, b, c))
        count++;
    }
  }

  printf("Part 2: %d\n", count);
  free(buf1);
  free(buf2);
  free(buf3);
}

int main() {
  // FILE *f = fopen("../example.txt", "r");
  FILE *f = fopen("../input.txt", "r");
  if (f == NULL) {
    printf("Falied to read file!");
    return 1;
  }

  part1(f);
  rewind(f);
  part2(f);

  fclose(f);
  return 0;
}
