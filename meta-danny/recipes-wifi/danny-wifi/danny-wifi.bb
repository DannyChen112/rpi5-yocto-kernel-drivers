DESCRIPTION = "Auto WiFi connection"
LICENSE = "CLOSED"

SRC_URI = "file://wpa_supplicant.conf"
SRC_URI += "file://rpi-wifi.service"

RDEPENDS:${PN} = "wpa-supplicant"

do_install() {
    install -d ${D}/etc/wpa_supplicant/
    install -m 600 ${WORKDIR}/wpa_supplicant.conf ${D}/etc/wpa_supplicant/wpa_supplicant-wlan0.conf

    install -d ${D}${systemd_unitdir}/system/
    install -m 644 ${WORKDIR}/rpi-wifi.service ${D}${systemd_unitdir}/system/
}

inherit systemd
SYSTEMD_SERVICE:${PN} = "rpi-wifi.service"