# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a Yocto/OpenEmbedded build environment targeting the Raspberry Pi 5 (64-bit). It uses Poky as the base distribution with `meta-raspberrypi` and `meta-openembedded` as additional BSP/feature layers.

## Build Setup and Commands

The build environment must be initialized before running any `bitbake` commands:

```bash
# Initialize the build environment (run from my-rpi5/)
source poky/oe-init-build-env build
```

This sets up PATH and shell variables; `build/` becomes the working directory.

### Building Images

```bash
# Build the base image (recommended starting point)
bitbake core-image-base

# Build the RPi test image (includes packagegroup-rpi-test)
bitbake rpi-test-image

# Build minimal image
bitbake core-image-minimal
```

### Inspecting Recipes and Tasks

```bash
# Show all tasks for a recipe
bitbake <recipe> -c listtasks

# Run a specific task
bitbake <recipe> -c <task>

# Force a task to re-run (ignore sstate cache)
bitbake <recipe> -c <task> --force

# Open devshell for a package (interactive build environment)
bitbake <recipe> -c devshell

# Show recipe environment variables
bitbake -e <recipe> | grep ^<VAR>

# Find which recipe provides a package
bitbake-layers show-recipes | grep <name>

# Show layer priorities and order
bitbake-layers show-layers
```

### Flashing Output

```bash
# Flash .wic.bz2 image to SD card using bmaptool
bmaptool copy build/tmp/deploy/images/raspberrypi5/<image>.wic.bz2 /dev/sdX
```

## Current Configuration (`build/conf/local.conf`)

Key settings already in place:
- `MACHINE = "raspberrypi5"` — targets RPi 5 (Cortex-A76, arm64)
- `RPI_USE_U_BOOT = "1"` — U-Boot bootloader enabled; kernel must be `Image` format
- `INIT_MANAGER = "systemd"`
- `LICENSE_FLAGS_ACCEPTED = "synaptics-killswitch"`
- `DISTRO = "poky"`
- `EXTRA_IMAGE_FEATURES = "debug-tweaks"` — enables blank-password SSH root access

## Layer Architecture

```
my-rpi5/
├── poky/               # Yocto base (meta, meta-poky, meta-yocto-bsp)
├── meta-raspberrypi/   # RPi BSP layer (BBFILE_PRIORITY=9)
├── meta-openembedded/  # Extended packages (meta-oe, meta-python, etc.)
└── build/              # Build output, conf, sstate-cache, downloads
```

**Active layers** (from `bblayers.conf`): `meta`, `meta-poky`, `meta-yocto-bsp`, `meta-raspberrypi`. The `meta-openembedded` sub-layers are **not** currently enabled — they must be added to `bblayers.conf` to use recipes that depend on them.

`meta-raspberrypi` uses `dynamic-layers/` to conditionally include recipes when optional layers (meta-oe, meta-networking, meta-qt5, meta-multimedia) are present.

## Common local.conf Knobs for RPi 5

```bitbake
# Hardware interfaces
ENABLE_I2C = "1"
ENABLE_SPI_BUS = "1"
ENABLE_UART = "1"

# Camera modules
RASPBERRYPI_CAMERA_V2 = "1"   # IMX219
RASPBERRYPI_CAMERA_V3 = "1"   # IMX708

# GPU memory split (MB)
GPU_MEM = "128"

# Extra config.txt lines
RPI_EXTRA_CONFIG = "dtoverlay=<overlay>"

# Disable VC4 graphics (needed for MMAL/VLC HW decode)
DISABLE_VC4GRAPHICS = "1"

# Add packages to image
IMAGE_INSTALL:append = " <package>"

# Enable WM8960 audio HAT
MACHINE_FEATURES += "wm8960"
```

## Key Recipe Locations

- Boot config: `meta-raspberrypi/recipes-bsp/bootfiles/rpi-config_git.bb`
- Kernel: `meta-raspberrypi/recipes-kernel/linux/`
- U-Boot: `meta-raspberrypi/recipes-bsp/u-boot/`
- RPi EEPROM: `meta-raspberrypi/recipes-bsp/rpi-eeprom/`
- Images: `meta-raspberrypi/recipes-core/images/rpi-test-image.bb`

## Build Artifacts

Output lands in `build/tmp/deploy/images/raspberrypi5/`:
- `*.wic.bz2` + `*.wic.bmap` — SD card image (flash with bmaptool)
- `*.ext3` — root filesystem
- `*.tar.bz2` — rootfs tarball
- `kernel_2712.img` — RPi 5 kernel image (set by `SDIMG_KERNELIMAGE`)
