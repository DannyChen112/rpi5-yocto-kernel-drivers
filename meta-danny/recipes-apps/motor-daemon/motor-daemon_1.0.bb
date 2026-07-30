SUMMARY = "Userspace tools for motor driver control"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://motor_test.c \
           file://motor_ioctl.h \
           "

S = "${WORKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} ${S}/motor_test.c -o ${B}/motor_test
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/motor_test ${D}${bindir}/motor_test
}
