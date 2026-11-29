/* A minimal Cortex-M memory map for the sample firmware. */
ENTRY(reset)
MEMORY
{
  FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 256K
  RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 64K
}
SECTIONS
{
  .text : { *(.text .text.*) *(.rodata .rodata.*) } > FLASH
  .data : { data_start = .; *(.data .data.*) data_end = .; } > RAM AT > FLASH
  data_load = LOADADDR(.data);
  .bss : { bss_start = .; *(.bss .bss.* COMMON) bss_end = .; } > RAM
}
