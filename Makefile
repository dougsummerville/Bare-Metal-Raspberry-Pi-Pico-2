# Makefile for Bare-metal Pi Pico C Environment
#
# Copyright (c) 2025-2027 Douglas H. Summerville, Binghamton University
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to
# deal in the Software without restriction, including without limitation the
# rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
# sell copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
# IN THE SOFTWARE.

-include config.make

######################
#Configurable Options
######################
# Optimization Level
OPT_FLAGS ?= -Os 
# EXECUTE_FROM can be flash, ram, or ram_only
EXECUTE_FROM ?= ram_only
# USE_LTO enables Link Time Optimization
USE_LTO ?= 1
# USE_FPU enables the floating point coprocessor
USE_FPU ?= 0
# USE_NEWLIB links in newlib-nano and stubs
USE_NEWLIB ?= 0


CC = arm-none-eabi-gcc
CXX = arm-none-eabi-c++
OBJSIZE = arm-none-eabi-size
ELF2UF2 = tools/elf2uf2.py
INCLUDES = -Idrivers -Ibaremetal/include -Ilib -Iinclude
VPATH = src:drivers:baremetal:lib
LDFLAGS += -Wl,--no-warn-rwx-segments
CFLAGS += -ffreestanding -mcpu=cortex-m33 \
	 -std=c11 -pedantic -Wall -nostartfiles\
	 $(INCLUDES) $(OPT_FLAGS)

CXXFLAGS += -ffreestanding -mcpu=cortex-m33 \
	 -std=c++11 -pedantic -Wall -nostartfiles\
	 $(INCLUDES) $(OPT_FLAGS)

ifeq ($(USE_LTO),1)
    CFLAGS += -flto -fdata-sections -ffunction-sections 
    CXXFLAGS += -flto -fdata-sections -ffunction-sections 
    LDFLAGS += -Xlinker -gc-sections
endif

OBJS = _$(EXECUTE_FROM)_init.o crt0.o

#floating point- LDFLAGS cn be comment out if not using printf
ifeq ($(USE_FPU),1)
    CFLAGS += -DUSE_FPU=1 -mfloat-abi=hard -mfpu=fpv5-sp-d16 
    CXXFLAGS += -DUSE_FPU=1 -mfloat-abi=hard -mfpu=fpv5-sp-d16 
    LDFLAGS += -Wl,-u,_printf_float
else
    CFLAGS += -mfloat-abi=soft
    CXXFLAGS += -mfloat-abi=soft
endif

ifeq ($(USE_NEWLIB),1)
    CFLAGS += -DUSE_NEWLIB
    CXXFLAGS += -DUSE_NEWLIB
    LDFLAGS  += -specs=nano.specs
    OBJS     += _newlib_stubs.o
endif

ifeq ($(EXECUTE_FROM),ram_only)
    CFLAGS += -DCRT0_SKIP_MEM_INIT
endif

LINKSCRIPT=baremetal/_$(EXECUTE_FROM).ld 

.PHONY:	clean usage 

# -----------------------------------------------------------------------------

usage: 
	@echo To build an application:
	@echo "     "LIBS=\"list of drivers\" make file.uf2
	@echo ""


clean:
	-rm -f *.o *.out *.bin *.raw *.elf *.uf2 *.tmp

_crt0.o %_init.o: CFLAGS += -fno-lto -Wno-pedantic

%.o: %.c
	$(CC) $(CFLAGS) -c -Wno-unused-function $< -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -Wno-unused-function -c $< -o $@

%.uf2: %.elf
	$(ELF2UF2) -v $<

%.elf: %.c $(OBJS) $(LIBS)
	$(CC) $(CFLAGS) $(LDFLAGS) -T $(LINKSCRIPT) -o $@ $^
	@echo
	@echo Generated Program has the following segments: \n
	@echo
	-@$(OBJSIZE) -A	$@  | awk 'NR==2{print; next } NR>2 && NR<7 {$$3=sprintf("0x%08x",$$3); print}' | column -t

%.elf: %.cpp $(OBJS) $(LIBS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -T $(LINKSCRIPT) -o $@ $^
	@echo
	@echo Generated Program has the following segments: \n
	@echo
	-@$(OBJSIZE) -A	$@  | awk 'NR==2{print; next } NR>2 && NR<7 {$$3=sprintf("0x%08x",$$3); print}' | column -t

