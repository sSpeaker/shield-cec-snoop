#!/bin/bash
# Builds tegra_cec_snoop.ko for the Shield TV kernel (4.9.141-tegra) in an arm64 Debian buster container (gcc 8).
# Uses upstream linux-4.9.141 + the Shield's kernel config (shield.config, from /proc/config.gz) and CRCs collected
# from the Shield's stock modules (Module.symvers). NVIDIA's kernel uses 64-byte cache lines, upstream 4.9 arm64
# uses 128; the patch below keeps sizeof(struct module) identical (832 bytes) to the stock modules.
set -e
cd "$(dirname "$0")"
KSRC=${KSRC:-$HOME/Downloads/linux-src/linux-4.9.141}
if [ ! -d "$KSRC" ]; then
  mkdir -p "$(dirname "$KSRC")"
  (cd "$(dirname "$KSRC")" &&
   curl -sSfLO https://cdn.kernel.org/pub/linux/kernel/v4.x/linux-4.9.141.tar.xz &&
   echo "57bb5f70111a9d5c9b97fe6e3a18935529c095523552bd81d0b3f6ffbb2eac26  linux-4.9.141.tar.xz" | shasum -a 256 -c &&
   tar xf linux-4.9.141.tar.xz)
fi
sed -i.bak 's/^#define L1_CACHE_SHIFT\t\t7/#define L1_CACHE_SHIFT\t\t6/' "$KSRC/arch/arm64/include/asm/cache.h"
docker run --rm -v "$KSRC":/ksrc -v "$PWD":/mod -w /mod debian:buster bash -ec '
  printf "deb http://archive.debian.org/debian buster main\ndeb http://archive.debian.org/debian-security buster/updates main\n" > /etc/apt/sources.list
  apt-get -qq update >/dev/null && apt-get -qq install -y gcc make bc bison flex libssl-dev libelf-dev >/dev/null
  cp /mod/shield.config /ksrc/.config
  cd /ksrc && make -s olddefconfig LOCALVERSION=-tegra && make -s modules_prepare LOCALVERSION=-tegra 2>&1 | tail -5
  cp /mod/Module.symvers /ksrc/Module.symvers
  cd /mod && make -s -C /ksrc M=/mod modules LOCALVERSION=-tegra
'
strings tegra_cec_snoop.ko | grep ^vermagic=
