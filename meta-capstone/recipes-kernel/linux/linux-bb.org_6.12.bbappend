FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

KERNEL_IMAGETYPES:append = " uImage"

DEPENDS:append = " u-boot-tools-native lzop-native"

SRC_URI:append = " file://0001-add-mpu6050.patch"

# Kernel compression: XZ -> LZO
SRC_URI:append = " file://compression-lzo.cfg"
KERNEL_CONFIG_FRAGMENTS:append = " ${WORKDIR}/compression-lzo.cfg"
SRC_URI:append = " file://disable-smp.cfg"
KERNEL_CONFIG_FRAGMENTS:append = " ${WORKDIR}/disable-smp.cfg"
