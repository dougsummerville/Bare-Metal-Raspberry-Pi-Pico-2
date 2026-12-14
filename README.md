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

# Motivation
  This environment was developed for use in an embedded systems course at Binghamton University.  Because of this use case, the number of example programs is purposely limited.  While a software-development kit (SDK) facilitates rapid development and improves portability, it adds a layer of abstraction that hides many of the low-level hardware features, which is undesirable for bare-metal embedded systems education since the skills have limited transferability. SDKs also produce bloated code, generate excessive files on disk, take too long to compile simple programs, and are overly complicated when building small programs. 

# Status
This environment has been tested and should be relatively bug free.  
 
# Accessing Hardware Registers
Each peripheral (e.g. UART) and CPU subsystem (e.g. PLL) has an include file (e.g. rp2350/pll.h) that can be included to use the register definitions and field macros.  There are two register naming conventions defined.  Either or both can be used simultaneously.  

1. The register block for a peripheral is overlayed with a struct having the same name as the peripheral (from the datasheet).  To access a register, use peripheral.register notation. For example, the RP2350 datasheet shows pll\_sys has a cs register;this would be accessed using pll\_sys.cs.  To use the atomic versions of the registers, add the suffix \_set, \_clr, or \_xor to the register name (e.g. pll\_sys.cs\_clr).  The included example LED driver should make this evident.

2. A preprocessor macro is created for each peripheral/register.  Following the example above, the corresponding registers are PLL\_SYS\_CS and PLL\_SYS\_CS\_CLR.  

# Included Examples
There are test programs in the src/ directory.  Each has a comment indicating how to build it and what it does.  Each is a basic demonstration of a driver or capability (not a full test).
