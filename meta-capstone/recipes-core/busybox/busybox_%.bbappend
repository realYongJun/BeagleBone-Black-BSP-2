# Disable unnecessary mdev automount
do_install:append() {
    if [ -f "${D}${sysconfdir}/mdev/mdev-mount.sh" ]; then
        # Disable automatic mounting
        install -d ${D}${sysconfdir}/default
        printf '\nMDEV_AUTOMOUNT=n\n' >> ${D}${sysconfdir}/default/mdev

        # Disable coldplug module scanning
        sed -i '/# coldplug modules/,/xargs -0 modprobe -abq/d' \
            ${D}${sysconfdir}/init.d/mdev
    fi
}

FILES:${PN}-mdev += "${sysconfdir}/default/mdev"
