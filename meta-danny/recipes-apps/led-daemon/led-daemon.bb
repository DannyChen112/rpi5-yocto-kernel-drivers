SUMMARY = "LED control daemon"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://led_daemon.cpp \
           file://led-daemon.service \
           file://led_ioctl.h \
           "

S = "${WORKDIR}"
inherit systemd

SYSTEMD_SERVICE:${PN} = "led-daemon.service"
SYSTEMD_AUTO_ENABLE = "enable"

do_compile() {
    ${CXX} ${CXXFLAGS} ${LDFLAGS} ${S}/led_daemon.cpp -o ${B}/led_daemon -lpthread
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/led_daemon ${D}${bindir}/led_daemon
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/led-daemon.service ${D}${systemd_system_unitdir}/led-daemon.service
}
