#!/bin/bash
# 重建 poky + 第三方 layer（固定在已驗證可 build 的 commit），並加入自訂 meta-danny
# 使用方式：在 my-rpi5/ 底下執行 bash scripts/setup-layers.sh
set -euo pipefail

# 名稱 | URL | branch | 已驗證的 commit
LAYERS=(
  "poky|https://git.yoctoproject.org/poky|scarthgap|a53cae3de9f45417b97efc4c46c42e4c8ebdb939"
  "meta-openembedded|https://git.openembedded.org/meta-openembedded|scarthgap|5124ac4a658899158f4a7a2ddf1d2ca931ec7d0e"
  "meta-raspberrypi|https://github.com/agherzan/meta-raspberrypi|scarthgap|2c646d29912dcc873469a57b1c207e1549c5094d"
  "meta-lts-mixins|https://git.yoctoproject.org/meta-lts-mixins|scarthgap/u-boot|a44882db02a0ed0f149371831bfbe067665eb42b"
)

for entry in "${LAYERS[@]}"; do
  IFS="|" read -r name url branch sha <<< "$entry"
  if [ ! -d "$name/.git" ]; then
    git clone -b "$branch" "$url" "$name"
  fi
  git -C "$name" checkout --detach "$sha"
done

# oe-init-build-env 在 set -u 下會出錯，載入時暫時關閉
set +u
source poky/oe-init-build-env build
set -u

# 順序有相依：meta-python 需要 meta-oe
bitbake-layers add-layer ../meta-raspberrypi
bitbake-layers add-layer ../meta-openembedded/meta-oe
bitbake-layers add-layer ../meta-openembedded/meta-python
bitbake-layers add-layer ../meta-lts-mixins
bitbake-layers add-layer ../meta-danny

# 套用 local.conf 設定（避免重複附加）
cd ..
if ! grep -q "danny-i2c" build/conf/local.conf; then
  cat conf-templates/local.conf.append >> build/conf/local.conf
fi

# 建立 WiFi 設定檔範本（含真實密碼，已被 .gitignore 排除）
WPA=meta-danny/recipes-wifi/danny-wifi/files/wpa_supplicant.conf
[ -f "$WPA" ] || cp "$WPA.sample" "$WPA"

echo "完成。請編輯 $WPA，填入真實 SSID/密碼，然後執行："
echo "  source poky/oe-init-build-env build && bitbake core-image-base"
