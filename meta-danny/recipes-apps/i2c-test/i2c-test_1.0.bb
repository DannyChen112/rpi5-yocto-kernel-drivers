SUMMARY = "I2C bring-up test tool"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://imu_test.c"
S = "${WORKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} ${S}/imu_test.c -o ${B}/imu_test
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/imu_test ${D}${bindir}/imu_test
}