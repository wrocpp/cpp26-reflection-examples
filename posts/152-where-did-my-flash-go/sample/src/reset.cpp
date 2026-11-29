// The entry point of the bare-metal sample: copy .data, clear .bss, call main, stop.
// The symbols come from the linker script sample.ld.

extern "C" {
extern unsigned data_load[];
extern unsigned data_start[];
extern unsigned data_end[];
extern unsigned bss_start[];
extern unsigned bss_end[];
}

int main();

extern "C" [[noreturn]] void reset() {
  for (unsigned *from = data_load, *to = data_start; to < data_end;) *to++ = *from++;
  for (unsigned* to = bss_start; to < bss_end;) *to++ = 0;
  (void)main();
  for (;;) {
  }
}
