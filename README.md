# Bare Metal Raspberry PI Pico 2
 A bare metal C programming environment for the Raspberry Pi Pico 2 with minimal dependences.  This is "true" minimalistic bare metal C with no SDK, CMSIS, or other layers between programmer and the hardware; it does, however, include header files defining all hardware registers.  Features include: 
- a USB CDC serial driver that uses no system RAM (only USB DPRAM) and provides a virtual COM port
- header files that provide for standard register naming
- stub files for Newlib-nano
- a few examples (see Motivation below)  
- a python-based tool to create UF2 files.
- the ability to create the following types of program images
    - Execute from flash, which uses the XIP cache (best for programs that need lots of RAM for data)
    - Execute from ram, which copies the program from flash to RAM prior to execution (best for minimizing the effects of XIP caching on program run times)
    - RAM-only, which creaats a RAM-only UF2 that will not overwrite the flash (great for debugging)

Note that this environment is meant to use GCC's arm cross-compiler (arm-none-eabi-gcc) and GNU Make.  It has bee run successfully in Windows and Mac using the PICO-SDK.  Other environments will likely require some tweaking.

# Motivation
  This environment was developed for use in an embedded systems course at Binghamton University.  Because of this use case, the number and scope of example programs is purposely limited.  While a software-development kit (SDK) facilitates rapid development and improves portability, it adds a layer of abstraction that hides many of the low-level hardware features, which is undesirable for bare-metal embedded systems education since the skills have limited transferability. SDKs also produce bloated code, generate excessive files on disk, take too long to compile simple programs, and are overly complicated when building small programs. Most of the example drivers acheive zero-overhead configuration.
 
# Included Examples
There are test programs in the src/ directory.  Each has a comment indicating how to build it and what it does.  Each is a basic demonstration of a driver or capability (not a full test).

# Status
This environment has been tested and should be relatively bug free.  

# Building Firmware
Makefile is written to be able to control environment settings from the command line or from file config.make (which does not exist by default) without having to edit the Makefile.  The peripheral drivers and libraries that are needed by a program should be in an environment variable called LIBS (all caps).  For example, LIBS="led.o usbcdc.o" indicates that the build requires driveirs called led.o and usbcdc.o(typically in drivers/).  To build the usbcdc example program, for example, the command would be

LIBS="usbcdc.o" make test\_usbcdc.uf2

By default, the .elf file is not kept on disk.  If you wanted to build the .elf say, for inspection with arm-none-eabi-objdump, you would issue the command 

LIBS="usbcdc.o" make test\_usbcdc.elf

Note that the double quotes are only needed if multiple object files are included in the list.

Besides driver selection, other configurable options include:

1. OPT\_FLAGS sets compiler optimization flag(s).  The default value is -Os.  Any valid combination of compiler flags may be included; for example

OPT\_FLAGS="-O2 -g" LIBS="pico2\_led.o" make test\_pico2\_led.uf2

2. EXECUTE\_FROM selects whether a flash, copy-to-RAM, or RAM only firmware is built.  Valid choices are flash, ram, and ram\_only (see above for definitions).  Default is ram-only.

3. USE\_LTO selects whether Link-Time Optimization is enable.  This can significantly help reduce firmware size by removing unused functions from it.  The default is 1, which turns on LTO.  Any other value would disable it.

4. USE\_FPU enables the single-precision floating point unit.  The default is 0, which means off (1 enables the fpu).  Note that the RP2350 has a full single-precision comprocessor only with accelerated double-precision assisted by software.  The current environment does not provide such support.

5. USE\_NEWLIB links in Newlib nano and stub routines for it to work.  Note that the malloc implementation is first-fit, so the heap can become fragmented quickly.  Set to 1 to use Newlib (the default is 0).

To build the Newlib example program with a flash binary at optimization level 2, for example, the command line would be

EXECUTE\_FROM=flash USE\_NEWLIB=1 LIBS="usbcdc.o" make test\_newlib.uf2

Note that these are standard environment variables that are configurable in some OSes.  In Linux Bash shell, for example, one could use

export EXECUTE\_FROM=flash
exprrt USE\_NEWLIB=1
export LIBS=usbcdc.o
make test\_newlib.uf2

This way the environment variables would persist for the shell session.  One could also use the config.make file to acheive a similar result.

# Accessing Hardware Registers
Each peripheral (e.g. UART) and CPU subsystem (e.g. PLL) has an include file (e.g. rp2350/pll.h) that can be included to use the register definitions and field macros.  There are two register naming conventions defined.  Either or both can be used simultaneously.  

1. The register block for a peripheral is overlayed with a struct having the same name as the peripheral (from the datasheet).  To access a register, use peripheral.register notation. For example, the RP2350 datasheet shows pll\_sys has a cs register;this would be accessed using pll\_sys.cs.  To use the atomic versions of the registers, add the suffix \_set, \_clr, or \_xor to the register name (e.g. pll\_sys.cs\_clr).  The included example LED driver should make this evident.

2. A preprocessor macro is created for each peripheral/register.  Following the example above, the corresponding registers are PLL\_SYS\_CS and PLL\_SYS\_CS\_CLR.  

