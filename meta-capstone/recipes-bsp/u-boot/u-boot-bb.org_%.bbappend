FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://0001-configs-am335x-enable-bootstage-profiling.patch \
            file://0002-configs-am335x-remove-autoboot-delay.patch \
            file://0004-board-am335x-boot-Linux-directly-in-Falcon-mode.patch file://0003-configs-am335x-enable-legacy-image-support-for-Falco.patch \
            "


# Avoid overlap between LZO kernel image and SPL BSS/malloc.
do_configure:append() {
    ${S}/scripts/config --file ${B}/.config \
        --set-val SPL_BSS_START_ADDR 0x84000000
    oe_runmake -C ${S} O=${B} olddefconfig
}
