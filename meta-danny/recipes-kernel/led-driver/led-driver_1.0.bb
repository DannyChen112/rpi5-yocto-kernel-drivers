SUMMARY = "ACT LED character device driver"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

inherit module

SRC_URI = "file://led_driver.c \
           file://led_ioctl.h \
           file://Makefile \
           "

S = "${WORKDIR}"

FILES:${PN} += "${sysconfdir}/modules-load.d/led-driver.conf"

do_install:append() {
    install -d ${D}${sysconfdir}/modules-load.d
    echo "led-driver" > ${D}${sysconfdir}/modules-load.d/led-driver.conf
}
