SUMMARY = "L298N motor driver character device"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

inherit module

SRC_URI = "file://motor_driver.c \
           file://motor_ioctl.h \
           file://Makefile \
           "

S = "${WORKDIR}"

FILES:${PN} += "${sysconfdir}/modules-load.d/motor-control.conf"

do_install:append() {
    install -d ${D}${sysconfdir}/modules-load.d
    echo "motor_driver" > ${D}${sysconfdir}/modules-load.d/motor-control.conf
}
