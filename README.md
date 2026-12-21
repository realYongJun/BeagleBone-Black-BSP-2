# BeagleBone Black BSP 2

Yocto-based embedded Linux system development and
boot time optimization for BeagleBone Black.

## Development Environment

- Hardware: BeagleBone Black Rev C (TI AM335x)
- Sensor: MPU-6050
- Yocto Project: Scarthgap
- Linux Kernel: 6.12
- Bootloader: U-Boot
- Init System: SysVinit

## Features

- Custom I2C and IIO device driver
- MPU-6050 user-space application
- Custom Yocto layer and BitBake recipes
- Device Tree integration
- Automatic application startup

## Boot Optimization

- U-Boot Autoboot Delay Removal
- U-Boot Falcon Mode
- LZO Kernel Compression
- SMP Disabling
- Delay Loop Calibration Skipping
- DHCP Auto-Discovery Disabling
- Migration from eudev to BusyBox mdev

## Performance

- Boot time after Falcon Mode: 24.338 seconds
- Final average boot time: 9.886 seconds
- Reduction between these stages: approximately 59.4%

## Repository Structure

- configs/: Reference build configurations
- manifests/: kas configuration and pinned source revisions
- meta-capstone/: Custom Yocto layer
- docs/: Project documentation

## Build

With kas and Yocto host dependencies installed,
run the following command from the repository root:

    kas build manifests/scarthgap.yml

The build configuration is based on the original
development environment. A clean rebuild using kas
has not yet been independently verified.
