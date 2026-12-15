# MH1706 firmware

This is the GCC port of the thesis firmware. It uses the original scale's pin mapping,
HX711 timer-driven acquisition, ADXL345 and LCD on I²C, Tare and Zero buttons, and the
thesis filter and calibration constants. The supplied GCC reference provides the
MH1706 SDK. The application and pin mapping come from the Keil project.

## Build

Install Arm GNU Toolchain (`arm-none-eabi-gcc`), CMake 3.22 or later, and Ninja.
Set `MH1706_SDK_ROOT` to the `mh1706_sdk` directory from the working GCC reference
project. The SDK stays outside this repository.

From the repository root, run:

```sh
export MH1706_SDK_ROOT="/path/to/reference-project/mh1706_sdk"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
```

Each preset produces `mh_scales.elf`, `mh_scales.bin`, and `mh_scales.map` in
`build/debug/` or `build/release/`. Pass `-DMH1706_SDK_ROOT=/path/to/sdk` to CMake
if you need to change the SDK path in an existing build directory.

The application starts at `0x00800200`, matching the Keil scatter file. The startup
relocates the 42-entry vector table, initializes RAM, and enters the application at
`main`. The build reserves 128 KiB for the image and 16 KiB of the 32 KiB SRAM for
the stack. SysTick times the application delays independently of compiler optimization.

## Flash over UART

Use the `mh_flash_util/mh_isp.py` utility from the GCC reference project. It requires
Python 3 and `pyserial`.

1. Connect the 3.3 V UART adapter to XS4 with a shared ground and crossed RX/TX.
   The [hardware documentation](../hardware/README.md#mcu-pin-assignment) lists the pins.
2. Fit the SW2 boot jumper. Start the command below and reset the board when the tool
   asks for a reset.
3. After programming, remove the jumper and reset the board for normal operation.

```sh
python3 /path/to/reference-project/mh_flash_util/mh_isp.py \
  build/release/mh_scales.bin --address 0x00800200 --port /dev/ttyUSB0
```

## Prototype check

Check that the LCD starts with the platform empty. Level the scale with its feet,
place a reference load on the platform, and check that Tare subtracts the container
and Zero clears the stored tare. Tilt the enclosure until the warning appears, then
level it and confirm the warning clears. The original measurements and observations
are recorded in the [thesis test report](../docs/thesis-test-results.md).
