SUMMARY = "MPU6050 IIO kernel driver"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=12f884d2ae1ff87c09e5b7ccc2c4ca7e"

SRC_URI = " \
    file://Makefile \
    file://mpu6050_iio.c \
    file://COPYING \
"

S = "${WORKDIR}"

inherit module

KERNEL_MODULE_AUTOLOAD += "mpu6050_iio"

