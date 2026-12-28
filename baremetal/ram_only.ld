MEMORY
{
  RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 520K
}

_Min_Stack_Size = 0x800; /* Reserve 2 KiB minimum for stack */

REGION_ALIAS("REGION_TEXT_VMA", RAM);
REGION_ALIAS("REGION_TEXT_LMA", RAM);
REGION_ALIAS("REGION_DATA_VMA", RAM);
REGION_ALIAS("REGION_DATA_LMA", RAM);

SECTIONS
{
    .vtable : {
        . = ALIGN(256);
        KEEP(*(.vector_table))
    } > REGION_TEXT_VMA AT > REGION_TEXT_LMA
    .boot : {
        KEEP(*(.start_block*))
        KEEP(*(.init))
    } > REGION_TEXT_VMA AT > REGION_TEXT_LMA
}

INCLUDE baremetal/pico2_common.ld

