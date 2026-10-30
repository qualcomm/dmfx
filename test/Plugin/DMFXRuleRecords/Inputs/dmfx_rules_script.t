SECTIONS {
  .text : {
    KEEP(*(.text.keep))
    *(.text.wild)
  }
  .data : {
    *(.data.custom)
  }
}
