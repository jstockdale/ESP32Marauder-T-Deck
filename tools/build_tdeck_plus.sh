#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd -- "$(dirname -- "$0")/.." && pwd)"
output_dir="${MARAUDER_BUILD_DIR:-$project_root/.build/tdeck-plus}"

cd "$project_root"
arduino-cli compile \
  --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,FlashMode=qio,UploadSpeed=921600' \
  --libraries ./libraries,./esp32_marauder/libraries \
  --build-property 'compiler.c.elf.extra_flags=-Wl,--allow-multiple-definition' \
  --build-path "$output_dir" \
  ./esp32_marauder
