// verify: gcc-only
/* C version of the two shapes. Compile only:
 *   gcc -c -Wall -Wextra field_shape.c
 * GCC trunk warns on restore_marked alone; GCC 16.2 warns on neither
 * assignment and needs -Wconversion. */
typedef struct {
  long len;
} PlainEncoding;

typedef long __attribute__((no_implicit_truncation)) cached_len;
typedef struct {
  cached_len len;
} MarkedEncoding;

void restore_plain(int *len, const PlainEncoding *enc) { *len = enc->len; }

void restore_marked(int *len, const MarkedEncoding *enc) { *len = enc->len; }
