#!/bin/bash
# Rebuild poky and the third-party layers (pinned to known-good commits) and add the custom meta-danny layer
# Usage: run "bash scripts/setup-layers.sh" from the top-level working directory
set -euo pipefail

# name | URL | branch | verified commit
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

# oe-init-build-env fails under "set -u", so disable it while sourcing
set +u
source poky/oe-init-build-env build
set -u

# Order matters: meta-python depends on meta-oe
bitbake-layers add-layer ../meta-raspberrypi
bitbake-layers add-layer ../meta-openembedded/meta-oe
bitbake-layers add-layer ../meta-openembedded/meta-python
bitbake-layers add-layer ../meta-lts-mixins
bitbake-layers add-layer ../meta-danny

# Apply local.conf settings (skip if already applied)
cd ..
if ! grep -q "danny-i2c" build/conf/local.conf; then
  cat conf-templates/local.conf.append >> build/conf/local.conf
fi

# Create the WiFi config from the sample (the real file is excluded by .gitignore)
WPA=meta-danny/recipes-wifi/danny-wifi/files/wpa_supplicant.conf
[ -f "$WPA" ] || cp "$WPA.sample" "$WPA"

echo "Done. Edit $WPA with your real SSID/password, then run:"
echo "  source poky/oe-init-build-env build && bitbake core-image-base"
