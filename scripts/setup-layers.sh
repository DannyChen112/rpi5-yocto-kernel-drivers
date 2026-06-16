#!/bin/bash
# 重建 poky + 第三方 layer，並加入自訂 meta-danny
# 使用方式：在 ~/my-rpi5 底下執行 bash scripts/setup-layers.sh
set -e

git clone -b scarthgap git://git.yoctoproject.org/poky
git clone -b scarthgap https://git.yoctoproject.org/git/meta-raspberrypi
git clone -b scarthgap https://github.com/agherzan/meta-lts-mixins.git

source poky/oe-init-build-env build

bitbake-layers add-layer ../meta-raspberrypi
bitbake-layers add-layer ../meta-lts-mixins
bitbake-layers add-layer ../meta-danny

echo "完成。接著請：cp meta-danny/recipes-wifi/danny-wifi/files/wpa_supplicant.conf.sample meta-danny/recipes-wifi/danny-wifi/files/wpa_supplicant.conf 並填入真實 SSID/密碼"
echo "再把 conf-templates/local.conf.append 的內容貼到 build/conf/local.conf 最後"
