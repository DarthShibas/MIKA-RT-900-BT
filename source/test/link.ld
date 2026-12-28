ENTRY(_start)
SECTIONS {
  . = 0x9000;
  .text : { *(.entry) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); }
  _bss = .;
  .bss : { *(.bss*) *(COMMON) . = ALIGN(4); }
  _end = .;
  /DISCARD/ : { *(.comment) *(.note*) *(.debug*) }
}
