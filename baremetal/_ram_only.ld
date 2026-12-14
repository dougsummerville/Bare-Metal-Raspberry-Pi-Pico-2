/* Linker Script for Bare Metal Pi Pico 2 with ram image bootloader
 *
 * Copyright (c) 2025 Douglas H. Summerville, Binghamton University 
 *
 * Permission is hereby granted, free of charge, to any person obtaining a 
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

MEMORY
{
  RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 520K
}

_Min_Stack_Size = 0x800; /* Reserve 2 KB minimum for stack */

SECTIONS
{
    .text : {
        . = ALIGN(256);
        KEEP(*(.vector_table))
        KEEP(*(.start_block*))
        KEEP(*(.init))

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
        __etext = .;
    } > RAM

    .data : {
        . = ALIGN(4);
	_sidata = .;
        _sdata = .;
        __data_start__ = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
        __edata = .;
        __data_end__ = .;
    } > RAM

    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start__ = .;
        __bss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
        __ebss = .;
    } > RAM

    /* Heap & Stack Space Check */
    ._user_heap_stack (NOLOAD) : {
        . = ALIGN(8);
        end = .;
        _end = .;
        __end = .;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } > RAM

    __stack = ORIGIN(RAM) + LENGTH(RAM);
}

