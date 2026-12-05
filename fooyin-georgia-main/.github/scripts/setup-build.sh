#!/usr/bin/env bash
# Installs the Ubuntu 24.04 build environment described in fooyin's SDK.md and unpacks an SDK.
# Usage: setup-build.sh <fooyin tag> <sdk archive name> <destination>
set -euo pipefail
sudo apt-get update -qq
sudo apt-get install -y -qq --no-install-recommends \
  build-essential cmake ninja-build pkg-config ca-certificates curl xz-utils \
  qt6-base-dev qt6-declarative-dev libqt6svg6 libqt6sql6-sqlite \
  libavcodec60 libavfilter9 libavformat60 libavutil58 libswresample4 \
  libicu74 libtag1v5 libarchive13t64 zlib1g libqcoro6core0t64 libqcoro6network0t64
curl --fail --location --retry 3 --output /tmp/sdk.tar.xz \
  "https://github.com/fooyin/fooyin/releases/download/$1/$2"
mkdir -p "$3"
tar -xJf /tmp/sdk.tar.xz -C "$3" --strip-components=1
