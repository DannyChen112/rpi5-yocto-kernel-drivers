SUMMARY = "Userspace tools for LED driver control"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://led_test.c \
           file://led_blink.cpp \
           file://led_ctl.c \
           file://led_ioctl.h \
           "

S = "${WORKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} ${S}/led_test.c -o ${B}/led_test
    ${CXX} ${CXXFLAGS} ${LDFLAGS} ${S}/led_blink.cpp -o ${B}/led_blink -lpthread
    ${CC} ${CFLAGS} ${LDFLAGS} ${S}/led_ctl.c -o ${B}/led_ctl
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/led_test ${D}${bindir}/led_test
    install -m 0755 ${B}/led_blink ${D}${bindir}/led_blink
    install -m 0755 ${B}/led_ctl ${D}${bindir}/led_ctl
}
