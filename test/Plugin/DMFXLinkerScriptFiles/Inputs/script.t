SECTIONS {
  INCLUDE a.t
  INCLUDE f.t
  . = ALIGN(16);
  .text : { *(.text) }
}
