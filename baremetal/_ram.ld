/* Linker Script for Bare Metal Pi Pico 2 with copy-to-ram bootloader
 *
 * Copyright (c) 2025-2027 Douglas H. Summerville, Binghamton University 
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
  FLASH (rx)  : ORIGIN = 0x10000000,  LENGTH = 4M 
  RAM   (rwx) : ORIGIN = 0x20000000,  LENGTH = 520K
}

SECTIONS
{
    .boot : {
        KEEP(*_ram_init.o(.init_vector))
        KEEP(*_ram_init.o(.init))
        KEEP(*_ram_init.o(.start_block*))
        . = ALIGN(4);
    } > FLASH

    /* 2. Application Code & Read-Only Data (Stored in Flash, runs in RAM) */
    .text : {
        . = ALIGN(4);
        _stext = .;
        *(EXCLUDE_FILE(*_ram_init.o) .text*)
        
        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
        
        . = ALIGN(4);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);
        
        *(EXCLUDE_FILE(*_ram_init.o) .rodata*)
        . = ALIGN(4);
        _etext = .;
    } > RAM AT > FLASH
    _sitext = LOADADDR(.text);
    
    /* 3. Initialized Data (Stored in Flash, runs in RAM) */
    .data : {
        . = ALIGN(4);
	_sidata = .;
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH
    _sidata = LOADADDR(.data);

    /* 4. Uninitialized Data (Allocated in RAM only) */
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

    end = .;
    _end = .;
    __end = .;

    __stack = ORIGIN(RAM) + LENGTH(RAM);
}

