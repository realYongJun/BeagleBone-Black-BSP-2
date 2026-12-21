SUMMARY = "Falcon Mode boot arguments"
LICENSE = "CLOSED"

SRC_URI = "file://args"

inherit deploy

do_deploy() {
    install -d ${DEPLOYDIR}
    install -m 0644 ${WORKDIR}/args ${DEPLOYDIR}/args
}

addtask deploy after do_unpack before do_build
