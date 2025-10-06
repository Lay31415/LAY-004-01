# LAY-004-01 CONMP Subboard

[日本語版 / Japanese Version](README_ja.md)

RP2040-based CONMP (Control Panel Compatible) subboard replacement for beatmania DJ MAIN turntable functionality

## Overview

LAY-004-01 CONMP subboard is a replacement board for the original beatmania DJ MAIN turntable signal processing subboard. This RP2040-based implementation provides a modern alternative to the original subboard.

## Key Features

- **High-Speed SPI Communication**: Hardware-based PIO implementation achieving minimal latency for 1MHz SPI Mode3 interface required by DJ MAIN
- **Turntable Signal Processing**: Rotary encoder processing based on turntable sensor responses
- **Flexible Control**: Debug button functionality for value modification testing

## Hardware Specifications

### Communication Interface

All requirements are specified by DJ MAIN.

- **Protocol**: SPI Mode3 (CPOL=1, CPHA=1)
- **Speed**: 1MHz
- **Data Format**: 16-bit transactions (8-bit address + 8-bit response)

### Pin Configuration

| GPIO | Function | Description |
|------|----------|-------------|
| 16-19 | SPI Interface | MOSI, CS, SCK, MISO |
| 2-3 | TT1 Encoder | Turntable 1 L/R signals |
| 4-5 | TT2 Encoder | Turntable 2 L/R signals |
| 6-7 | Control Flags | Fall/Left detection enables |
| 10-13 | Buttons | TT1/TT2 increment/decrement buttons |

### Address Map

- `0x07`: Turntable 1 value
- `0x0F`: Turntable 2 value
- Others: Default response (0xFF)

## Quick Start

### Prerequisites

- Pico SDK 2.2.0 or later
- ARM GCC toolchain
- CMake 3.31.5+

### Build Method

```bash
git clone https://github.com/Lay31415/LAY-004-01.git
cd LAY-004-01
cmake -B build
cmake --build build
```

### Installation

1. Hold BOOTSEL button while connecting RP2040 to USB
2. Copy `build/PWB-B2_RP2040.uf2` to the mounted drive
3. Install in DJ MAIN system as subboard replacement

## Technical Implementation

### Encoder Processing

Four detection modes configurable via control flags:

- **Standard Mode**: Rising edge detection
- **Fall Mode**: Additional falling edge detection (2x sensitivity)
- **Left Mode**: Additional L signal detection (2x sensitivity)
- **Combined Mode**: Both Fall and Left detection (4x sensitivity)

### Interrupt Architecture

1. **SPI (Highest Priority)**: Guarantees communication timing
2. **Encoders**: GPIO interrupts for real-time detection
3. **Buttons**: Timer-based polling (100Hz default)

## Applications

- **Arcade Maintenance**: Replacement for failed original subboards
- **Custom Controllers**: Base for DIY turntable controller projects

## License

This project is licensed under the GNU General Public License v3.0.
See the [LICENSE](LICENSE) file for details.

This project uses the Raspberry Pi Pico SDK (BSD 3-Clause License).

---

CONMP: Control Panel Compatible - A play on "コンパネ" (control panel) and "コンパチ" (compatible)
