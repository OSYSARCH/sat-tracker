# Satellite Tracker for MXCHIP AZ3166

Real-time amateur radio satellite tracker running on the MXCHIP AZ3166 IoT DevKit using Eclipse ThreadX RTOS.

![Architecture](docs/Satellite%20Tracker%20-%20Eclipse%20ThreadX%20Architecture.png)

## Features

### Satellite Tracking
- **22 Amateur Radio Satellites** tracked simultaneously:
  - ISS (ZARYA), SO-50, AO-91, AO-27, AO-85, AO-95
  - JY1SAT, AO-123, XW-3, RS-44, LILACSAT, IO-117
  - AO-73, TEVEL-1, TEVEL-2, PO-101, AO-7, FO-29
  - SALSAT, SONATE2, ITASAT, MESAT1
- **SGP4 Orbital Propagation** - accurate position prediction using NORAD TLE data
- **AOS/LOS Prediction** - shows time until satellite rises or sets
- **Doppler Shift Calculation** - real-time frequency correction for radio operations
- **Visibility Detection** - configurable minimum elevation angle (default: 5 deg)

### Display
- **128x64 OLED** with satellite information:
  - Satellite name (large font)
  - Azimuth, Elevation, Range
  - Doppler-corrected receive frequency
  - Doppler shift in Hz
  - AOS/LOS countdown timer
  - Compass heading
  - Direction arrow pointing to satellite

### Hardware Integration
- **Compass** - LIS2MDL magnetometer for heading display
- **RGB LED** - Color indicates Doppler shift:
  - Blue = satellite approaching
  - Green = closest approach
  - Red = satellite receding
- **Buttons**:
  - **Button A** - Cycle through satellites
  - **Button B** - Jump to visible satellite or soonest AOS
- **WiFi** - NTP time synchronization for accurate predictions

### Real-Time OS
- **Eclipse ThreadX** with 5 concurrent threads
- **Thread-safe** shared data with mutex protection
- **Responsive UI** - semaphore-based instant display wake on button press

## Hardware Requirements

- **MXCHIP AZ3166 IoT DevKit**
  - STM32F412 Cortex-M4 @ 100MHz
  - 256KB RAM, 1MB Flash
  - 128x64 OLED Display (SSD1306)
  - WiFi (BCM43362)
  - Magnetometer (LIS2MDL)
  - 2 user buttons, RGB LED

## Building and Flashing

### Prerequisites

```bash
# macOS
brew install cmake ninja

# Install ARM GCC toolchain (via PlatformIO or manual)
# Toolchain path: ~/.platformio/packages/toolchain-gccarmnoneeabi@1.60301.0/
```

### Configure

Edit `app/azure_config.h`:

```c
// WiFi credentials
#define WIFI_SSID     "your_ssid"
#define WIFI_PASSWORD "your_password"
#define WIFI_MODE     WPA2_PSK_AES

// Observer location (for satellite calculations)
#define OBSERVER_LAT    50.1294    // Your latitude
#define OBSERVER_LON    19.8266    // Your longitude
#define OBSERVER_ALT    220.0      // Altitude in meters

// Compass calibration
#define MAG_DECLINATION  6.0       // Magnetic declination for your location
```

### Build

```bash
cd MXChip/AZ3166

# Configure CMake
cmake -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/arm-gcc-cortex-m4.cmake

# Build
cmake --build build

# Output: build/app/mxchip_azure_iot.bin
```

### Flash

Connect the AZ3166 via USB. It appears as a mass storage device:

```bash
# Copy firmware to device
cp build/app/mxchip_azure_iot.bin /Volumes/AZ3166/

# Monitor serial output (115200 baud)
pio device monitor --baud 115200
```

## Project Structure

```
MXChip/AZ3166/
|-- app/                          # Application source code
|   |-- main.c                    # Main entry, thread definitions
|   |-- azure_config.h            # WiFi, location, configuration
|   |-- wwd_networking.c/h        # WiFi, DHCP, DNS, SNTP
|   |-- board_init.c/h            # Hardware initialization
|   |-- screen.c/h                # Legacy screen functions
|   +-- sattracker/               # Satellite tracking module
|       |-- sgp4.c/h              # SGP4 orbital propagation
|       |-- satellites.c/h        # TLE data, satellite state
|       +-- doppler.c/h           # Doppler shift calculations
|
|-- lib/                          # Libraries
|   |-- threadx/                  # Eclipse ThreadX RTOS config
|   |   +-- tx_user.h             # ThreadX configuration
|   |-- netxduo/                  # NetX Duo TCP/IP stack config
|   |   +-- nx_user.h             # NetX configuration
|   |-- wiced_sdk/                # WiFi driver (WICED)
|   |-- mxchip_bsp/               # Board support package
|   |   |-- stm_sensor/           # Sensor drivers (magnetometer, etc.)
|   |   +-- ssd1306/              # OLED display driver
|   +-- stm32cubef4/              # STM32 HAL drivers
|
|-- docs/                         # Documentation
|   |-- architecture.puml/.png    # Component diagram
|   |-- sequence.puml/.png        # Thread interaction sequence
|   |-- classes.puml/.png         # Data structures
|   +-- state.puml/.png           # System state machine
|
|-- build/                        # Build output (generated)
|-- cmake/                        # CMake toolchain files
|-- CMakeLists.txt                # Root CMake configuration
+-- README.md                     # This file
```

## Key Source Files

### Application (`app/`)

| File | Description |
|------|-------------|
| `main.c` | Thread definitions, initialization, display/button logic |
| `azure_config.h` | User configuration (WiFi, location, settings) |
| `wwd_networking.c` | WiFi connection, DHCP, DNS, SNTP time sync |
| `board_init.c` | GPIO, I2C, SPI, UART initialization |

### Satellite Tracking (`app/sattracker/`)

| File | Description |
|------|-------------|
| `sgp4.c/h` | SGP4/SDP4 orbital propagation algorithm |
| `satellites.c/h` | TLE data for 22 satellites, state management |
| `doppler.c/h` | Doppler shift calculation, frequency correction |

### Libraries (`lib/`)

| Directory | Description |
|-----------|-------------|
| `threadx/` | Eclipse ThreadX RTOS configuration |
| `netxduo/` | NetX Duo TCP/IP stack (DHCP, DNS, SNTP) |
| `wiced_sdk/` | Broadcom WiFi driver for BCM43362 |
| `mxchip_bsp/stm_sensor/` | I2C sensor drivers (LIS2MDL magnetometer) |
| `mxchip_bsp/ssd1306/` | SPI OLED display driver |
| `stm32cubef4/` | STM32 HAL and CMSIS |

## Thread Architecture

| Thread | Priority | Stack | Function |
|--------|----------|-------|----------|
| Network | 4 (highest) | 4KB | WiFi, DHCP, DNS, NTP |
| Button | 6 | 1KB | Button polling (20Hz) |
| SGP4 | 8 | 8KB | Satellite calculations (1Hz) |
| Display | 10 | 4KB | OLED updates (4Hz) |
| Sensor | 12 (lowest) | 2KB | Compass readings (10Hz) |

## Synchronization

- **satellite_mutex** - Protects `satellites[22]` array
- **display_mutex** - Protects `current_display_sat` index
- **compass_mutex** - Protects `compass_heading` value
- **display_wake_sem** - Signals display thread on button press

## Updating TLE Data

TLE (Two-Line Element) data becomes stale over time. For accurate predictions, update the TLE defines in `satellites.h` periodically:

1. Download current TLEs from [Celestrak Amateur](https://celestrak.org/NORAD/elements/amateur.txt)
2. Update the `*_TLE_LINE1` and `*_TLE_LINE2` defines in `app/sattracker/satellites.h`
3. Rebuild and flash

## Memory Usage

```
RAM:   103,816 B / 128 KB (79%)
FLASH: 428,496 B /   1 MB (41%)
```

## UML Diagrams

See the `docs/` folder for architecture documentation:

- **Architecture Diagram** - Component overview with threads, hardware, synchronization
- **Sequence Diagram** - Thread interactions and mutex/semaphore usage
- **Class Diagram** - Data structures (TLEData, SatelliteState, etc.)
- **State Machine** - System initialization and runtime states

![Sequence](docs/Satellite%20Tracker%20-%20Thread%20Interaction%20Sequence.png)

![Classes](docs/Satellite%20Tracker%20-%20Data%20Structures.png)

![State Machine](docs/Satellite%20Tracker%20-%20System%20State%20Machine.png)

## License

MIT License

## Credits

- Eclipse ThreadX RTOS - Eclipse Foundation
- SGP4 Algorithm - NORAD/NASA
- MXCHIP AZ3166 BSP - Microsoft Azure IoT
