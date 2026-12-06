// strslice.h - tiny non-owning string slice for AoC parsing.
//
// A slice is a (len, data) view into some other buffer. It is NOT
// NUL-terminated, so never pass slice.data to strlen/atoi/printf("%s").
// Use SLC_FMT/SLC_ARG for printing and slc_parse_int for numbers.
//
// Header only: every function is `static inline`, so it's safe to include
// from several .c files in the same program.
//
// Typical use:
//
//   strslice_t file = slc_read_file("../input.txt");
//   strslice_t rest = file, line;
//   while (slc_next_line(&rest, &line)) {
//     strslice_t cmd = slc_shiftc(&line, ' ');
//     if (slc_eq(cmd, SLC("rect"))) {
//       long long w, h;
//       slc_parse_int(&line, &w);
//       slc_skip_prefix(&line, SLC("x"));
//       slc_parse_int(&line, &h);
//     }
//   }
//   slc_free(file);

#ifndef STRSLICE_H
#define STRSLICE_H

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  size_t len;
  const char *data;
} strslice_t;

// ---------------------------------------------------------------------------
// Construction & printing
// ---------------------------------------------------------------------------

// Slice from a string literal, computed at compile time: SLC("rect")
#define SLC(lit) ((strslice_t){.len = sizeof(lit) - 1, .data = (lit)})

// printf("name=" SLC_FMT "\n", SLC_ARG(name));
#define SLC_FMT "%.*s"
#define SLC_ARG(s) (int)(s).len, (s).data

static inline strslice_t slc_from_cstr(const char *s) {
  return (strslice_t){.len = strlen(s), .data = s};
}

static inline strslice_t slc_from_parts(const char *data, size_t len) {
  return (strslice_t){.len = len, .data = data};
}

static inline bool slc_is_empty(strslice_t s) { return s.len == 0; }

static inline void slc_print(strslice_t s) { printf(SLC_FMT, SLC_ARG(s)); }

static inline void slc_println(strslice_t s) { printf(SLC_FMT "\n", SLC_ARG(s)); }

// Copy into a caller buffer as a NUL-terminated C string (truncates to fit).
// Handy when you really need a libc function. Returns buf.
static inline char *slc_to_cstr(strslice_t s, char *buf, size_t bufsz) {
  if (bufsz == 0)
    return buf;
  size_t n = s.len < bufsz - 1 ? s.len : bufsz - 1;
  memcpy(buf, s.data, n);
  buf[n] = '\0';
  return buf;
}

// ---------------------------------------------------------------------------
// Sub-slices & chopping
// ---------------------------------------------------------------------------

// s[start .. start+len), clamped to the slice bounds.
static inline strslice_t slc_sub(strslice_t s, size_t start, size_t len) {
  if (start > s.len)
    start = s.len;
  if (len > s.len - start)
    len = s.len - start;
  return (strslice_t){.len = len, .data = s.data + start};
}

// Remove and return the first n chars (clamped).
static inline strslice_t slc_chop_left(strslice_t *s, size_t n) {
  if (n > s->len)
    n = s->len;
  strslice_t ret = {.len = n, .data = s->data};
  s->data += n;
  s->len -= n;
  return ret;
}

// Remove and return the last n chars (clamped).
static inline strslice_t slc_chop_right(strslice_t *s, size_t n) {
  if (n > s->len)
    n = s->len;
  s->len -= n;
  return (strslice_t){.len = n, .data = s->data + s->len};
}

// ---------------------------------------------------------------------------
// Trimming (whitespace includes '\r' and '\n')
// ---------------------------------------------------------------------------

static inline strslice_t slc_trim_left(strslice_t s) {
  while (s.len > 0 && isspace((unsigned char)s.data[0])) {
    s.data++;
    s.len--;
  }
  return s;
}

static inline strslice_t slc_trim_right(strslice_t s) {
  while (s.len > 0 && isspace((unsigned char)s.data[s.len - 1]))
    s.len--;
  return s;
}

static inline strslice_t slc_trim(strslice_t s) {
  return slc_trim_right(slc_trim_left(s));
}

// ---------------------------------------------------------------------------
// Comparison
// ---------------------------------------------------------------------------

static inline bool slc_eq(strslice_t a, strslice_t b) {
  return a.len == b.len && (a.len == 0 || memcmp(a.data, b.data, a.len) == 0);
}

static inline bool slc_eq_cstr(strslice_t a, const char *b) {
  return slc_eq(a, slc_from_cstr(b));
}

static inline bool slc_starts_with(strslice_t s, strslice_t prefix) {
  return s.len >= prefix.len && slc_eq(slc_sub(s, 0, prefix.len), prefix);
}

static inline bool slc_ends_with(strslice_t s, strslice_t suffix) {
  return s.len >= suffix.len &&
         slc_eq(slc_sub(s, s.len - suffix.len, suffix.len), suffix);
}

// If s starts with prefix, remove it and return true.
static inline bool slc_skip_prefix(strslice_t *s, strslice_t prefix) {
  if (!slc_starts_with(*s, prefix))
    return false;
  slc_chop_left(s, prefix.len);
  return true;
}

// ---------------------------------------------------------------------------
// Searching
// ---------------------------------------------------------------------------

// Index of first c in s, or -1.
static inline ptrdiff_t slc_index_of(strslice_t s, char c) {
  for (size_t i = 0; i < s.len; i++)
    if (s.data[i] == c)
      return (ptrdiff_t)i;
  return -1;
}

// Index of first char of s that appears in set, or -1.
static inline ptrdiff_t slc_index_of_any(strslice_t s, strslice_t set) {
  for (size_t i = 0; i < s.len; i++)
    if (slc_index_of(set, s.data[i]) >= 0)
      return (ptrdiff_t)i;
  return -1;
}

// Index of first occurrence of needle in s, or -1. Empty needle -> 0.
static inline ptrdiff_t slc_find(strslice_t s, strslice_t needle) {
  if (needle.len > s.len)
    return -1;
  for (size_t i = 0; i + needle.len <= s.len; i++)
    if (memcmp(s.data + i, needle.data, needle.len) == 0)
      return (ptrdiff_t)i;
  return -1;
}

static inline bool slc_contains_char(strslice_t s, char c) {
  return slc_index_of(s, c) >= 0;
}

static inline bool slc_contains(strslice_t s, strslice_t needle) {
  return slc_find(s, needle) >= 0;
}

static inline size_t slc_count_char(strslice_t s, char c) {
  size_t n = 0;
  for (size_t i = 0; i < s.len; i++)
    n += s.data[i] == c;
  return n;
}

// ---------------------------------------------------------------------------
// Shifting / splitting
//
// The "shift" functions remove a token from the front of *s and return it.
// The delimiter is consumed. If the delimiter is not found, the WHOLE rest
// of *s is returned and *s becomes empty, so the last token is not lost.
// Loop until s.len == 0. Empty tokens (e.g. "a,,b") are returned as len 0.
// ---------------------------------------------------------------------------

// Like slc_shiftc, but also tells whether the delimiter was actually found.
static inline bool slc_cutc(strslice_t *s, char delim, strslice_t *tok) {
  ptrdiff_t i = slc_index_of(*s, delim);
  if (i < 0) {
    *tok = *s;
    s->data += s->len;
    s->len = 0;
    return false;
  }
  *tok = slc_chop_left(s, (size_t)i);
  slc_chop_left(s, 1);
  return true;
}

static inline strslice_t slc_shiftc(strslice_t *s, char delim) {
  strslice_t tok;
  slc_cutc(s, delim, &tok);
  return tok;
}

// Split on any single char from delims, e.g. SLC(" ,;").
static inline strslice_t slc_shift_any(strslice_t *s, strslice_t delims) {
  ptrdiff_t i = slc_index_of_any(*s, delims);
  if (i < 0)
    return slc_chop_left(s, s->len);
  strslice_t tok = slc_chop_left(s, (size_t)i);
  slc_chop_left(s, 1);
  return tok;
}

// Split on a multi-char separator, e.g. SLC(" -> ").
static inline strslice_t slc_shift_str(strslice_t *s, strslice_t sep) {
  ptrdiff_t i = slc_find(*s, sep);
  if (i < 0 || sep.len == 0)
    return slc_chop_left(s, s->len);
  strslice_t tok = slc_chop_left(s, (size_t)i);
  slc_chop_left(s, sep.len);
  return tok;
}

// Take chars up to (not including) the first char in delims. The delimiter
// stays in *s. This is what the old slc_shifts did.
static inline strslice_t slc_take_until_any(strslice_t *s, strslice_t delims) {
  ptrdiff_t i = slc_index_of_any(*s, delims);
  return slc_chop_left(s, i < 0 ? s->len : (size_t)i);
}

// Take chars while pred is true, e.g. slc_take_while(&s, isdigit).
static inline strslice_t slc_take_while(strslice_t *s, int (*pred)(int)) {
  size_t i = 0;
  while (i < s->len && pred((unsigned char)s->data[i]))
    i++;
  return slc_chop_left(s, i);
}

// Next whitespace-separated token; runs of whitespace are skipped, so no
// empty tokens. Returns false when nothing is left.
//   strslice_t tok;
//   while (slc_next_token(&line, &tok)) ...
static inline bool slc_next_token(strslice_t *s, strslice_t *tok) {
  *s = slc_trim_left(*s);
  if (s->len == 0)
    return false;
  size_t i = 0;
  while (i < s->len && !isspace((unsigned char)s->data[i]))
    i++;
  *tok = slc_chop_left(s, i);
  return true;
}

// Next line without its "\n" or "\r\n". Returns false at end of input.
// A trailing newline at the end of the file does not produce an empty line.
static inline bool slc_next_line(strslice_t *s, strslice_t *line) {
  if (s->len == 0)
    return false;
  *line = slc_shiftc(s, '\n');
  if (line->len > 0 && line->data[line->len - 1] == '\r')
    line->len--;
  return true;
}

// ---------------------------------------------------------------------------
// Numbers
// ---------------------------------------------------------------------------

// Parse a (possibly signed) decimal integer from the front of *s, after
// skipping leading whitespace. On success advances *s past the digits and
// returns true. On failure leaves *s untouched and returns false.
// No overflow checking.
static inline bool slc_parse_int(strslice_t *s, long long *out) {
  strslice_t t = slc_trim_left(*s);
  bool neg = false;
  if (t.len > 0 && (t.data[0] == '-' || t.data[0] == '+')) {
    neg = t.data[0] == '-';
    slc_chop_left(&t, 1);
  }
  if (t.len == 0 || !isdigit((unsigned char)t.data[0]))
    return false;
  long long v = 0;
  while (t.len > 0 && isdigit((unsigned char)t.data[0])) {
    v = v * 10 + (t.data[0] - '0');
    slc_chop_left(&t, 1);
  }
  *out = neg ? -v : v;
  *s = t;
  return true;
}

// Skip ahead to the next number (anything that isn't a digit or a sign
// directly before a digit is skipped) and parse it. Great for lines like
// "Sensor at x=2, y=-18: ..." -> call repeatedly to get 2, -18, ...
static inline bool slc_next_int(strslice_t *s, long long *out) {
  while (s->len > 0) {
    char c = s->data[0];
    bool sign_digit = (c == '-' || c == '+') && s->len > 1 &&
                      isdigit((unsigned char)s->data[1]);
    if (isdigit((unsigned char)c) || sign_digit)
      return slc_parse_int(s, out);
    slc_chop_left(s, 1);
  }
  return false;
}

// Parse the whole slice as an int (surrounding whitespace allowed).
// Returns 0 if it isn't a number. Doesn't modify anything.
static inline long long slc_to_int(strslice_t s) {
  long long v = 0;
  slc_parse_int(&s, &v);
  return v;
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

// Read a whole file into a malloc'd buffer (NUL-terminated for convenience).
// Returns an empty slice with data == NULL on failure. Free with slc_free.
static inline strslice_t slc_read_file(const char *path) {
  strslice_t ret = {0};
  FILE *f = fopen(path, "rb");
  if (!f)
    return ret;
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return ret;
  }
  long sz = ftell(f);
  if (sz < 0 || fseek(f, 0, SEEK_SET) != 0) {
    fclose(f);
    return ret;
  }
  char *buf = malloc((size_t)sz + 1);
  if (!buf) {
    fclose(f);
    return ret;
  }
  size_t n = fread(buf, 1, (size_t)sz, f);
  fclose(f);
  buf[n] = '\0';
  ret.data = buf;
  ret.len = n;
  return ret;
}

static inline void slc_free(strslice_t s) { free((void *)s.data); }

#endif // STRSLICE_H
