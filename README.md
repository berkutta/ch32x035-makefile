# CH32X035 FreeRTOS OLED

Firmware for a **CH32X035 RISC-V microcontroller** running **FreeRTOS**. It
drives a 128x64 SSD1306 OLED over I2C1 and prints status logs over USART1.

The display shows a rotating wireframe cube with an FPS counter. A heartbeat
task sends a message over UART every second.

![CH32X035 board connected to an SSD1306 OLED showing the wireframe cube](docs/board-with-oled.jpg)

## Build

The Makefile expects the WCH RISC-V toolchain to be available through
`TOOLCHAIN_ROOT`:

```sh
make clean
make TOOLCHAIN_ROOT="/path/to/riscv32-wch-elf/bin/"
```

Outputs are written to `build/`.
