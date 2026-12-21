do_install:append() {
    sed -i \
        -e '/^auto eth0$/d' \
        -e '/^auto \/en\*=eth$/d' \
        ${D}${sysconfdir}/network/interfaces
}
