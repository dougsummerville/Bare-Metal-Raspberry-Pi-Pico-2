```markdown
# Bare Metal Raspberry Pi Pico 2

A bare-metal C programming environment for the Raspberry Pi Pico 2 with minimal dependencies. This is a "true" minimalistic setup with no SDK, CMSIS, or other abstraction layers between the programmer and the hardware—only header files defining the hardware registers.

### Features
- A USB CDC serial driver providing a virtual COM port using zero system RAM (USB DPRAM only)
- Header files with standard register naming
- Stub files for Newlib-nano
- Minimal example programs (see **Motivation** below)
- A Python-based tool for generating UF2 files
- Support for three program image types:
  - **Execute from Flash (`flash`):** Uses the XIP cache (best for programs that need lots of RAM for data)
  - **Execute from RAM (`ram`):** Copies the program from flash to RAM prior to execution (best for minimizing the effects of XIP caching on program run times)
  - **RAM-only (`ram_only`):** Creates a RAM-only UF2 that will not overwrite flash (great for debugging)

> **Note:** This environment targets GCC's ARM cross-compiler (`arm-none-eabi-gcc`) and GNU Make. It has been tested successfully on Windows and macOS using the Pico SDK toolchain. Other environments will likely require some tweaking.

## Motivation
This environment was developed for an embedded systems course at Binghamton University. Because of this use case, the number and scope of example programs are purposely limited.

While a software development kit (SDK) facilitates rapid development and improves portability, it adds a layer of abstraction that hides many low-level hardware features. This is undesirable for bare-metal embedded systems education since the resulting skills have limited transferability. SDKs also tend to produce bloated code, generate excessive files on disk, take too long to compile simple programs, and overcomplicate small builds. Most of the example drivers in this repository achieve zero-overhead configuration.

## Included Examples
Test programs are located in the `src/` directory. Each file includes a header comment explaining what it does and how to build it. These are basic demonstrations of individual drivers or capabilities rather than exhaustive tests.

## Status
This environment has been tested and should be relatively bug-free.

## Building Firmware
The `Makefile` can be configured via command-line environment variables or a `config.make` file (not included by default) without editing the `Makefile` itself.

Peripheral drivers and libraries required by a program should be listed in the `LIBS` variable (all caps). For example, `LIBS="led.o usbcdc.o"` indicates that the build requires `led.o` and `usbcdc.o` (typically located in `drivers/`).

To build the `usbcdc` example:
```sh
LIBS="usbcdc.o" make test_usbcdc.uf2

```

By default, the `.elf` file is not kept on disk. To generate and keep it (for example, to inspect with `arm-none-eabi-objdump`):

```sh
LIBS="usbcdc.o" make test_usbcdc.elf

```

*(Note: Double quotes are only required when specifying multiple object files.)*

### Configurable Options

1. **`OPT_FLAGS`** — Sets compiler optimization flag(s). The default is `-Os`. Any valid combination of compiler flags may be used:
```sh
OPT_FLAGS="-O2 -g" LIBS="pico2_led.o" make test_pico2_led.uf2

```


2. **`EXECUTE_FROM`** — Selects the image type: `flash`, `ram`, or `ram_only` (see **Features** above). The default is `ram_only`.
3. **`USE_LTO`** — Controls Link-Time Optimization, which can significantly reduce firmware size by removing unused functions. Default is `1` (enabled); any other value disables it.
4. **`USE_FPU`** — Enables the single-precision floating-point unit. Default is `0` (disabled); `1` enables it. Note that the RP2350 has a full single-precision coprocessor with software-assisted accelerated double-precision, which this environment does not currently support.
5. **`USE_NEWLIB`** — Links Newlib-nano and its required stub routines. Default is `0` (disabled); set to `1` to enable. Note that the `malloc` implementation is first-fit, so the heap can fragment quickly.

### Example Build Command

To build the Newlib example as a flash binary at optimization level 2:

```sh
EXECUTE_FROM=flash USE_NEWLIB=1 LIBS="usbcdc.o" make test_newlib.uf2

```

Because these are standard environment variables, you can also export them for your shell session (e.g., in Bash):

```sh
export EXECUTE_FROM=flash
export USE_NEWLIB=1
export LIBS=usbcdc.o
make test_newlib.uf2

```

Alternatively, place the same assignments in a `config.make` file to achieve a similar result.

## Accessing Hardware Registers

Each peripheral (e.g., UART) and CPU subsystem (e.g., PLL) has a header file (e.g., `rp2350/pll.h`) containing register definitions and field macros. Two naming conventions are provided and can be used interchangeably or simultaneously:

1. **Preprocessor macros (`PERIPHERAL_REGISTER`):** By default, a macro is defined for every peripheral register. For example, the RP2350 datasheet lists a `cs` register on `pll_sys`, which is accessed via `PLL_SYS_CS`. For atomic register aliases, append `_SET`, `_CLR`, or `_XOR` (e.g., `PLL_SYS_CS_CLR`).
2. **Struct overlay (`peripheral.register`, disabled by default):** Each peripheral's register block can also be overlaid with a struct matching its datasheet name (e.g., `pll_sys.cs` and `pll_sys.cs_clr`). Struct overlays are turned off by default to keep code more consistent with bare-metal code written using CMSIS, the Pico SDK, and similar environments. To enable them, define `USE_HW_STRUCT_OVERLAYS` (e.g., `#define USE_HW_STRUCT_OVERLAYS` before including the headers, or via `-DUSE_HW_STRUCT_OVERLAYS` as a compiler flag). See the included example LED driver for usage.

```

```
