<p align="center">
  <img src="docs/images/RoverQTH.png" width="260" alt="RoverQTH Logo">
</p>

<p align="center">
  <img src="https://img.shields.io/github/v/release/DeathManOne/RoverQTH" alt="Latest release">
  <img src="https://img.shields.io/github/release-date/DeathManOne/RoverQTH" alt="Release date">
  <img src="https://img.shields.io/github/last-commit/DeathManOne/RoverQTH" alt="Last commit">
  <img src="https://img.shields.io/github/languages/top/DeathManOne/RoverQTH" alt="Primary language">
  <img src="https://img.shields.io/badge/Platform-ESP32-blue" alt="ESP32 platform">
  <img src="https://img.shields.io/badge/Framework-Arduino%20Core-blue" alt="Arduino Core framework">
  <img src="https://img.shields.io/badge/OTA-Ready-success" alt="OTA ready">
  <img src="https://img.shields.io/github/license/DeathManOne/RoverQTH" alt="Project license">
</p>

<p align="center">
  <strong>GNSS Assistant for Portable & Mobile Amateur Radio</strong>
</p>

RoverQTH is a standalone GNSS assistant designed for portable and mobile amateur radio operations. Built around the ESP32 platform, it provides a dedicated touchscreen interface displaying real-time GNSS position, Maidenhead locator, operating information and selected SOTA or POTA references, allowing operators to accurately determine their current operating position in the field.

The project runs on compact portable hardware featuring an ESP32 microcontroller, a u-blox GNSS receiver, a 4-inch ST7796S or ILI9488 touchscreen and SD-card storage. It provides persistent QTH session recording, onboard event logging, secure firmware updates and installable SOTA and POTA databases, simplifying field operation and post-operation analysis while laying the foundation for future synchronization with the RoverQTH web platform and desktop tools.

---

## Features

### GNSS Positioning

* u-blox GNSS receiver support
* Automatic GNSS acquisition during startup
* GNSS acquisition progress indicator
* Automatic acquisition recovery on timeout
* Real-time position updates

### Maidenhead Locator

* Maidenhead locator computation
* Large locator display optimized for field use
* Automatic locator updates from GNSS position

### GNSS Information Display

* Maidenhead locator
* Latitude
* Longitude
* Speed
* Heading
* Altitude (ASL)
* Fix status
* Satellite count
* HDOP precision indicator
* UTC clock

### SOTA and POTA

* Secure download of the official SOTA summit and POTA park lists
* Remote update checks using ETag and content length
* On-device CSV validation and conversion to compact binary databases
* Atomic database installation with backup and rollback
* Binary format, metadata and record-count validation
* Dedicated S/P OTA search page
* Asynchronous searches by proximity or code prefix
* Flexible code entry with optional spaces, slashes and hyphens
* Result sorting by distance or code
* Additional SOTA sorting by points
* Pagination for up to 64 nearest matching results
* Search cancellation without blocking the interface
* Persistent SOTA/POTA selection stored in NVS
* Selected reference, bearing and distance display on the main screen
* SOTA altitude, points and bonus-points display

### Touchscreen Interface

* Automatic ST7796S and ILI9488 display-controller detection
* Persistent touchscreen calibration
* Independent NORMAL and REVERSED calibration profiles
* Runtime screen rotation support
* On-device recalibration from the Settings menu
* Optimized landscape interface
* Embedded fonts and graphical resources
* On-device display configuration

### System Features

* Boot status screen
* Settings menu
* Modular settings page framework
* Network configuration page (WiFi)
* Operational WiFi connectivity
* Persistent configuration storage
* SD card initialization
* Persistent SD card storage
* Automatic SD directory management
* Persistent QTH recording using independent JSON files
* System event logging
* Error logging
* Battery monitoring
* Battery profile configuration
* GNSS-synchronized UTC system clock
* Real-time UTC header clock
* OTA firmware updates
* Online firmware version checking
* Online SOTA database checking and installation
* Online POTA database checking and installation
* Firmware, SOTA and POTA update progress display

### Power Management

* Battery voltage monitoring
* Battery percentage estimation
* Battery presence detection
* Configurable minimal and maximal battery voltage
* Configurable voltage divider ratio (High / Low)
* Dynamic low and critical battery thresholds
* Hardware power-button handling
* Clean display shutdown before deep sleep
* GPIO wake-up from deep sleep

---

## QTH Recording

RoverQTH records operating locations as independent QTH sessions.

Each completed session is stored in its own JSON file. The filename matches the internal QTH identifier:

```text
20260801-142530-0000038092.json
```

Each file contains:

* QTH identifier
* User callsign
* Operating mode
* Start position and UTC timestamp
* End position and UTC timestamp
* Altitude
* Recorded GNSS movement trace

Derived information such as Maidenhead locators, duration, distance, bearing and altitude statistics can be recalculated from the stored positions and trace.

During an active recording, RoverQTH uses temporary metadata and trace files. An interrupted recording can be restored after an unexpected restart.

---

## Storage

The directory structure is automatically created during SD card initialization.
RoverQTH stores its persistent data on the SD card using a dedicated directory structure.

```text
/RoverQTH/
|-- database/
|   |-- sota.bin
|   `-- pota.bin
|-- export/
|-- logs/
|   |-- system.log
|   |-- system.1.log ... system.9.log
|   |-- error.log
|   `-- error.1.log ... error.9.log
|-- qth/
|   |-- <QTH-ID>.json
|   |-- QTH.tmp
|   |-- QTH.trace.tmp
|   `-- QTH.final.tmp
`-- tmp/     <- temporary downloads
```

The `QTH.tmp`, `QTH.trace.tmp` and `QTH.final.tmp` files exist only while recording, recovering or finalizing a QTH.

The SOTA and POTA update processes use temporary download, candidate and backup files inside `/RoverQTH/tmp/`. These files are removed after a successful installation or safely cleaned after a failed operation. Installed databases remain in `/RoverQTH/database/sota.bin` and `/RoverQTH/database/pota.bin`.

### Logging

Two log files are automatically maintained.

* `system.log`
  * System events
  * Boot sequence
  * QTH recording events
  * Firmware, SOTA and POTA update events
  * Search cancellation and service status events
  * ESP and CPU reset reasons

* `error.log`
  * Initialization failures
  * Storage failures
  * Runtime errors

Logs are automatically timestamped using:

* Boot-relative timestamps before GNSS synchronization
* ISO 8601 UTC timestamps maintained by the synchronized system clock

Each active log is rotated during SD card initialization when it reaches 256 KiB. The previous file becomes `.1.log`, older archives are shifted up to `.9.log`, and the oldest archive is permanently removed. Up to nine archives plus the active file are retained independently for system and error logs.

---

## OTA Firmware Updates

RoverQTH supports secure over-the-air firmware updates directly from the Settings menu.
Firmware updates are performed directly to the OTA partition using secure HTTPS streaming and do not require temporary firmware storage on the SD card.

The OTA system provides:

* Automatic firmware version comparison
* Firmware manifest validation
* Secure HTTPS downloads
* SHA-256 firmware integrity verification using the shared hash utilities
* Download progress display
* Automatic installation
* Automatic reboot after successful update
* Detailed error reporting

Firmware updates run asynchronously without blocking the user interface.

## SOTA and POTA Database Updates

RoverQTH can download and install the official SOTA summit and POTA park lists directly from the Updates settings page.

The database update system provides:

* Secure HTTPS download
* Bandwidth-efficient checks using ETag and content length
* Download and conversion progress display
* CSV structure and record validation
* Conversion to a compact fixed-record binary format
* Atomic installation with backup and rollback
* Automatic temporary-file cleanup
* Detailed SOTA and POTA event and error logging

The SOTA database stores the summit code, association area, latitude, longitude, altitude, points and bonus points. The POTA database stores the park code, area, latitude and longitude. Names are intentionally omitted because they are not required by the embedded interface.

SOTA and POTA searches run in background FreeRTOS tasks. Users can search within a configurable radius or enter a normalized code prefix such as `FLNO096` or `FR10026`. Separators are optional, searches can be stopped, and existing results remain displayed until a new search is started.

Firmware updates, database updates and database searches are coordinated so that only one heavy operation runs at a time. A selected SOTA or POTA reference is stored in NVS and restored after restart. No automatic full-database search is performed during startup.

## Architecture

RoverQTH separates persistent data, stateless processing, stateful services and user-interface components into dedicated layers.

```text
RoverQTH
|-- database    Persistent settings and binary SOTA/POTA databases
|-- utilities   Stateless parsing, validation, formatting and calculations
|-- services    Stateful hardware adapters and application services
|-- screens     Stateful user-interface screens
`-- ui          Reusable visual components, settings and resources
```

`services::display` owns the active screens and coordinates their lifecycle, navigation, refresh and touch-event routing. Hardware access and long-running operations remain encapsulated in their corresponding services, while shared transformations remain independent in `utilities`.

## Hardware Requirements

### Supported Controller

* Arduino Nano ESP32

### Supported GNSS Module

* u-blox GNSS receiver supporting UBX-CFG-VALSET on UART1
* UBX NAV-PVT and NAV-DOP message support
* Automatic baud rate detection (9600, 38400 or 115200 baud)
* Operating baud rate of 115200 baud
* Navigation update rate of 5 Hz

### Supported Display

* ST7796S or ILI9488 480x320 touchscreen display
* MSP4020 / MSP4021 compatible hardware
* Automatic display-controller detection during initialization

### Supported SD Reader

* SPI SD card reader

### Supported Battery

* 1S LiPo battery (3.7 V nominal, 4.2 V max)

### Battery Monitoring

* Analog battery monitoring input
* External voltage divider required

---

## Tested Hardware

The following hardware was used during RoverQTH development and testing.

Using the same components is recommended to ensure identical behavior and compatibility.

### Controller

- Arduino Nano ESP32
- Kubii: [Arduino Nano ESP32](https://www.kubii.com/fr/cartes-micro-controleurs/4174-arduino-nano-esp32-avec-header-3272496324718.html)

### GNSS Receiver

- u-blox GNSS module
- Amazon: [GPS-GPSV3 NEO-M8N](https://www.amazon.fr/dp/B0F98669J9)

### Display

- MSP4021 4-inch 480x320 ST7796S touchscreen display
- Amazon: [4" LCD TFT Touch Display Binghe](https://www.amazon.fr/dp/B0CZRV3Q8T)

### SD Reader
- SPI Memory card reader
- Amazon: [Memory Card Module Shield](https://www.amazon.fr/dp/B077MB17JB)

### Battery

- 1S LiPo 3.7V 3000mAh
- Kubii: [Batterie 3000mAh Li-Po](https://www.kubii.com/fr/alimentations-protections/4913-batterie-3000mah-li-po-3272496324541.html)

---

## Dependencies

### GNSS

GPS-GNSS Library

Version:

* v1.0.0

Repository:

* https://github.com/DeathManOne/GPS-GNSS

### Display

ST7796 MSP4020/MSP4021 Display Library

Version:

* v1.5.0

Repository:

* https://github.com/DeathManOne/Screen-4inch-320x480-ST7796---MSP4020-and-MSP4021

### SD Card

SDCard Library

Version:

* v2.1.0

Repository:

* https://github.com/DeathManOne/SDCard.git#2.1.0

### OTA

Uses the built-in ESP32 Arduino Core Update library.

---

## Installation

### PlatformIO

Add the library to your project and install the required dependencies.

Example:

```ini
lib_deps =
    https://github.com/DeathManOne/RoverQTH
```

---

## Configuration

The project uses compile-time configuration through PlatformIO build flags.

Example configuration:

```ini
-D DL_FIRMWARE="https://github.com/DeathManOne/RoverQTH/releases/latest/download/firmware.bin"
-D DL_FIRMWARE_MANIFEST="https://github.com/DeathManOne/RoverQTH/releases/latest/download/update.json"
-D DL_SOTA="https://storage.sota.org.uk/summitslist.csv"
-D DL_POTA="https://pota.app/all_parks_ext.csv"

-D GPS_RX=2
-D GPS_TX=3
-D GPS_BAUD=115200

-D SD_CS=4
-D SD_MOSI=5
-D SD_MISO=6
-D SD_CLK=7

-D TFT_TOUCH_CS=8
-D TFT_TOUCH_MISO=12
-D TFT_SCREEN_CS=9
-D TFT_SCREEN_DC=10
-D TFT_SCREEN_RST=17
-D TFT_SCREEN_MISO=20
-D TFT_SHARED_MOSI=11
-D TFT_SHARED_CLK=13

-D TFT_WIDTH=480
-D TFT_HEIGHT=320

-D BATT_PIN=18
-D BTN_PIN=19
```

`DL_SOTA` and `DL_POTA` define the official CSV sources used by the database update service.

---

## Usage

Initialize the RoverQTH library from your application and call the main processing loop continuously.

```cpp
#include <RoverQTH.h>

void setup() {
    RoverQTH::setup();
}

void loop() {
    RoverQTH::loop();
}
```

---

## Roadmap

Implemented features:

* GNSS positioning
* Maidenhead locator display
* GNSS information display
* Touchscreen interface
* Persistent touchscreen calibration
* Dual calibration profiles (NORMAL / REVERSED)
* Runtime screen rotation support
* Callsign customization
* Callsign suffix support
* Metric / Imperial units support
* Boot status screen
* NVS configuration storage
* Battery voltage monitoring
* Battery percentage estimation
* Battery presence detection
* Settings menu
* Configurable battery profile
* Battery voltage divider configuration
* Dynamic battery low/critical thresholds
* GNSS UTC clock synchronization
* Network configuration page (WiFi)
* Operational WiFi connectivity
* OTA firmware updates
* Online firmware update system
* Persistent SD card storage
* Persistent QTH session recording
* Independent JSON file for each QTH session
* Automatic SD directory management
* Persistent system logging with automatic timestamps
* SOTA database support
* Online SOTA database updates
* POTA database support
* Online POTA database updates
* Dedicated S/P OTA search page
* Asynchronous SOTA and POTA searches
* Proximity and code-prefix searches
* Search sorting and pagination
* Persistent SOTA/POTA selection
* SOTA/POTA bearing and distance display
* Power button and deep sleep

Planned features:

* Export utilities
* Storage actions (export, clear logs)

---

## License

This project is licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later).

See the LICENSE file for complete license information.

---

## Author

DeathManOne

GitHub:
https://github.com/DeathManOne

Project:
https://github.com/DeathManOne/RoverQTH
