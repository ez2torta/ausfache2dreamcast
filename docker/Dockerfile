# Linux dev environment: instrumented Flycast build + headless legs, dat-extract, host tests.
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential clang cmake ninja-build ccache git python3 python3-pil 7zip pkg-config \
      xvfb xauth libgl1-mesa-dri libglx-mesa0 libegl1 \
      libgl1-mesa-dev libegl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
      libxfixes-dev libxi-dev libxss-dev libxkbcommon-dev libasound2-dev libpulse-dev \
      libudev-dev libevdev-dev libzip-dev libcurl4-openssl-dev zlib1g-dev \
 && rm -rf /var/lib/apt/lists/*
# cart2dat.py hardcodes the Homebrew path of 7zz
RUN mkdir -p /opt/homebrew/bin && ln -s "$(command -v 7zz || command -v 7z)" /opt/homebrew/bin/7zz
# kit test_gdemu_deploy.py + CDI mastering; separate layer so the big one stays cached
RUN apt-get update && apt-get install -y --no-install-recommends genisoimage && rm -rf /var/lib/apt/lists/*
# macOS dot_clean stand-in for kit/scripts/gdemu_deploy.py ("dot_clean -m <dir>": drop AppleDouble ._* files)
RUN printf '#!/bin/sh\nfor d; do :; done\nexec find "$d" -name "._*" -type f -delete\n' > /usr/local/bin/dot_clean && chmod +x /usr/local/bin/dot_clean
# SH-4 disassembly (capstone >= 5 has CS_ARCH_SH)
RUN apt-get update && apt-get install -y --no-install-recommends python3-pip && rm -rf /var/lib/apt/lists/* && pip install --break-system-packages --no-cache-dir capstone==5.0.6
# Ghidra 12.1.2 (tools/ghidra_12.1.2_PUBLIC, docs/kb/tooling.md) needs a JDK 21+
RUN apt-get update && apt-get install -y --no-install-recommends openjdk-21-jdk-headless && rm -rf /var/lib/apt/lists/*
