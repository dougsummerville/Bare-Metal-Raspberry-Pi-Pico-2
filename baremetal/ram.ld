MEMORY
{
  FLASH (rx)  : ORIGIN = 0x10000000,  LENGTH = 4M
  RAM   (rwx) : ORIGIN = 0x20000000,  LENGTH = 520K
}

REGION_ALIAS("REGION_TEXT_VMA", RAM);
REGION_ALIAS("REGION_TEXT_LMA", FLASH);
REGION_ALIAS("REGION_DATA_VMA", RAM);
REGION_ALIAS("REGION_DATA_LMA", FLASH);

SECTIONS
{
    .boot : {
        KEEP(*startup.o(.init_vector))
        KEEP(*startup.o(.start_block))
        KEEP(*startup.o(.init))
    } > FLASH

    .vtable : {
        . = ALIGN(4);
        _stext = .;
        KEEP(*startup.o(.vector_table))
    } > REGION_TEXT_VMA AT > REGION_TEXT_LMA
}

INCLUDE baremetal/pico2_common.ld
