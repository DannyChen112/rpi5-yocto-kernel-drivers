FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI:append = " file://danny-i2c.dts"
DEPENDS:append = " dtc-native"

do_compile:append() {
    ${STAGING_BINDIR_NATIVE}/dtc -@ -I dts -O dtb \
        -o ${B}/arch/arm64/boot/dts/overlays/danny-i2c.dtbo \
        ${WORKDIR}/danny-i2c.dts
}

do_deploy:append() {
    install -d ${DEPLOYDIR}/overlays
    install -m 0644 ${B}/arch/arm64/boot/dts/overlays/danny-i2c.dtbo \
        ${DEPLOYDIR}/overlays/danny-i2c.dtbo
}