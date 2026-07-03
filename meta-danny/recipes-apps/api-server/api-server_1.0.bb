SUMMARY = "LED api"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://api_server.py \
           file://api-server.service \
           "

S = "${WORKDIR}"
inherit systemd

SYSTEMD_SERVICE:${PN} = "api-server.service"
SYSTEMD_AUTO_ENABLE = "enable"

RDEPENDS:${PN} = "python3-flask"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${S}/api_server.py ${D}${bindir}/api_server.py
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/api-server.service ${D}${systemd_system_unitdir}/api-server.service
}