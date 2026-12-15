# Embedded Linux on Raspberry Pi 5: Yocto Platform and Kernel Drivers

A custom embedded Linux platform for the Raspberry Pi 5, built with Yocto (scarthgap). It covers the whole stack from the bootloader and device tree up to kernel drivers and systemd services, using a self-authored layer, `meta-danny`.

## Architecture

```
  HTTP client
      |  REST (JSON)
      v
  api-server (Python / Flask)
      |  Unix domain socket
      v
  led-daemon (C++, multithreaded)
      |  ioctl
      v
  kernel driver (C)  --->  hardware (LEDs, L298N motor driver, encoder)
```

All userspace components are packaged as Yocto recipes and started as systemd services.

## What is in this repository

| Path | Description |
|---|---|
| `meta-danny/` | Custom Yocto layer (all recipes below) |
| `scripts/setup-layers.sh` | Recreates the build tree with every upstream layer pinned to a verified commit |
| `conf-templates/local.conf.append` | `local.conf` settings applied by the setup script |

Recipes in `meta-danny/`:

| Recipe | Description |
|---|---|
| `recipes-kernel/led-driver` | Character device driver for the ACT/PWR LEDs, built on the kernel LED trigger framework and controlled through `ioctl` |
| `recipes-kernel/motor-control` | Character device driver for an L298N motor driver with an encoder: 1 kHz software PWM from an `hrtimer`, interrupt-driven quadrature decoding, and speed sampling every 100 ms (692 counts per revolution) |
| `recipes-kernel/linux` | `bbappend` that builds and deploys the `danny-i2c` device tree overlay (enables the RP1 I2C1 bus on GPIO2/3) |
| `recipes-bsp/u-boot` | U-Boot configuration fragment (boot delay and autoboot stop key) |
| `recipes-apps/led-daemon` | C++ daemon that owns the LED device and serves commands over a Unix domain socket, with one thread per LED |
| `recipes-apps/api-server` | Flask REST API (`/led/status`, `/led/start`, `/led/stop`, `/led/blink`) that forwards requests to the daemon |
| `recipes-apps/led-tools`, `motor-daemon` | Userspace test utilities for the LED and motor drivers |
| `recipes-apps/i2c-test` | Small program that reads an IMU over `/dev/i2c-1` (scaffold for an I2C sensor driver) |
| `recipes-wifi/danny-wifi` | Headless Wi-Fi bring-up through `wpa_supplicant` and a systemd service |

## Notable problems solved

- **BCM2712 boot failure.** The U-Boot version shipped with the default layers hardcodes the firmware mailbox offset of an older SoC (`0xb880`), while the BCM2712 uses `0x13880`, so the mailbox call times out and boot stops. Upstream U-Boot has the fix, so the build uses a newer U-Boot (2025.04) through the `meta-lts-mixins` backport layer.
- **Device tree overlay not applied.** The I2C overlay silently did nothing at first because the compiled `.dtbo` was missing from the boot partition. The recipe now compiles it with `dtc`, deploys it, and adds it to `IMAGE_BOOT_FILES`.
- **Reproducible builds.** Every upstream layer is pinned to a verified commit in `scripts/setup-layers.sh`.

## Building

Requirements: a Linux host (or VM) with the standard Yocto build dependencies.

```bash
# 1. Clone this repository, then from its top-level directory:
bash scripts/setup-layers.sh

# 2. Enter your Wi-Fi details (this file is excluded from git)
$EDITOR meta-danny/recipes-wifi/danny-wifi/files/wpa_supplicant.conf

# 3. Build the image
source poky/oe-init-build-env build
bitbake core-image-base

# 4. Flash it to an SD card
bmaptool copy tmp/deploy/images/raspberrypi5/<image>.wic.bz2 /dev/sdX
```

## Hardware

- Raspberry Pi 5
- L298N motor driver, DC motor with a quadrature encoder
- MPU6050-class IMU on I2C (address `0x68`)

## Status

Work in progress. Next up: an I2C sensor driver for the IMU, with interrupt handling and a `/dev` interface.
