SUMMARY = "MPU6050 userspace application"
LICENSE = "CLOSED"

SRC_URI = " \
    file://Makefile \
    file://main.c \
    file://mpu6050-init \
"

S = "${WORKDIR}"

inherit update-rc.d

INITSCRIPT_NAME = "mpu6050-init"
INITSCRIPT_PARAMS = "start 41 S . stop 20 0 1 6 ."

do_compile() {
    oe_runmake \
        CC="${CC}" \
        CFLAGS="${CFLAGS}" \
        CPPFLAGS="${CPPFLAGS}" \
        LDFLAGS="${LDFLAGS}"
}

do_install() {
    oe_runmake \
        DESTDIR="${D}" \
        PREFIX="${prefix}" \
        install

    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${WORKDIR}/mpu6050-init \
        ${D}${sysconfdir}/init.d/mpu6050-init
}

FILES:${PN} += "${sysconfdir}/init.d/mpu6050-init"
