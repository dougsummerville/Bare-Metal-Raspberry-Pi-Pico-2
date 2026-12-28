SECTIONS
{
    .text : {
        . = ALIGN(4);
        *(.text*)

        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);

        . = ALIGN(4);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);

        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
        __etext = .;
    } > REGION_TEXT_VMA AT > REGION_TEXT_LMA
    _sitext = LOADADDR(.vtable);

    .data : {
        . = ALIGN(4);
        _sdata = .;
        __data_start__ = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
        __edata = .;
        __data_end__ = .;
    } > REGION_DATA_VMA AT > REGION_DATA_LMA
    _sidata = LOADADDR(.data);

    .bss : {
        . = ALIGN(4);
        __bss_start__ = .;
        __bss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
        __ebss = .;
    } > RAM

    end = .;
    _end = .;
    __end = .;

    .available_heap_stack : {
	    __heap_start = .;
	    . = ORIGIN(RAM) + LENGTH(RAM);
	    __stack = .;
    }
}
