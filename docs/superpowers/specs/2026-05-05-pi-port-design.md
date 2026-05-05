# SSD1322 Raspberry Pi Port Design

## Goal

Port the SSD1322 OLED library from Arduino/ESP32 to Raspberry Pi (aarch64 Linux), replacing only the hardware abstraction layer while preserving the existing API and GFX layers.

## Architecture

Three-layer design unchanged:

```
SSD1322_GFX   (draw pixels, shapes, text, bitmaps)  — NO CHANGE
SSD1322_API   (init sequence, commands, windowing)   — NO CHANGE
SSD1322_HW_Driver (GPIO + SPI)                       — REWRITE
```

## HW_Driver Rewrite

Replace Arduino dependencies with Linux native APIs:

| Arduino | Linux Replacement |
|---------|-------------------|
| `SPI.h` / `SPI.transfer()` | Linux `spidev` (`/dev/spidev0.0`, `ioctl`) |
| `digitalWrite()` | `libgpiod` v2 (`gpiod_line_request_set_value`) |
| `delay()` | `usleep()` |

### Pin Config Struct

```cpp
struct SSD1322_PinConfig {
    const char* spi_device;   // "/dev/spidev0.0"
    uint32_t spi_speed_hz;    // 10000000
    unsigned int dc_pin;      // BCM pin number
    unsigned int reset_pin;   // BCM pin number, optional
    const char* gpio_chip;    // "/dev/gpiochip0"
};
```

### New HW_Driver Interface

- Constructor accepts `SSD1322_PinConfig`
- `bool init()` — opens SPI device, requests GPIO lines, returns false on failure
- `void cleanup()` — releases SPI fd and GPIO resources
- Destructor calls `cleanup()`
- Existing method signatures (`drive_CS_low/high`, `drive_DC_low/high`, `SPI_send_byte`, `SPI_send_array`, `msDelay`) preserved internally but CS is no longer toggled per-command (Pi SPI driver manages CS or we manage it manually via GPIO)

### SPI Bulk Transfer

Reference code shows Linux SPI has ~4092 byte per-transfer limit. `SPI_send_array` will chunk transfers accordingly, matching the `write_data_bulk` pattern from the Pi test code.

### CS Pin Note

The reference Pi test code does NOT use CS pin toggling (SS pin). The existing library toggles CS around each command/data. For Pi:
- If hardware CS is used (spidev manages it), CS toggling can be omitted
- If GPIO CS is needed, keep the existing pattern
- The `SSD1322_PinConfig` will accept an optional CS pin; if `-1` or `0`, skip CS management

## API Layer — No Change

`SSD1322_API.h/cpp` calls only HW_Driver methods. No Arduino includes. No modification needed.

## GFX Layer — No Change

`SSD1322_GFX.h/cpp` uses only standard C/C++ and API layer. No modification needed.

## Wrapper Class (SSD1322.h/cpp) — Minor Adjustment

Constructor changed to accept `SSD1322_PinConfig`. Add `init()` and `cleanup()` forwarding to driver.

## Build System

New `CMakeLists.txt` at project root:
- Compiles `src/*.cpp` into static library `ssd1322`
- Links `gpiod`
- Cross-compilation support via `CMAKE_TOOLCHAIN_FILE`
- Subdirectory `example/pi/` builds demo executable

## Project Structure

```
SSD1322/
├── CMakeLists.txt
├── src/
│   ├── SSD1322_HW_Driver.h      # rewritten: spidev + libgpiod
│   ├── SSD1322_HW_Driver.cpp    # rewritten
│   ├── SSD1322_API.h            # unchanged
│   ├── SSD1322_API.cpp          # unchanged
│   ├── SSD1322_GFX.h            # unchanged
│   ├── SSD1322_GFX.cpp          # unchanged
│   ├── SSD1322.h                # minor: new constructor
│   └── SSD1322.cpp              # minor: new constructor
├── example/
│   ├── src/main.cpp             # existing Arduino example (preserved)
│   ├── lib/                     # existing fonts + bitmaps (preserved)
│   └── pi/
│       ├── CMakeLists.txt
│       └── main.cpp             # Pi demo, based on existing example
├── docs/superpowers/specs/
│   └── 2026-05-05-pi-port-design.md
└── CROSS_COMPILE.md
```

## Pi Example (example/pi/main.cpp)

Based on existing `example/src/main.cpp`:
- Replace `delay()` → `usleep()`
- Replace Arduino `setup()/loop()` → standard `main()`
- Use `SSD1322_PinConfig` for hardware setup
- Include bitmaps from `example/lib/Inc/` and fonts from `example/lib/Fonts/`
- Demo: shapes, bitmaps, display modes, grayscale, sleep, text

## Verification

1. Cross-compile on x86_64 host → aarch64 binary
2. `readelf -h` confirms AArch64 ELF
3. Deploy to Pi via `scp pz3`
4. Run on Pi, verify display output
