FROM ubuntu:24.04

ARG ZEPHYR_REV=698da682f7ec7482c32b1f92819d9d2d7b20f121
ARG SDK_VER=1.0.1
ARG TARGETARCH
ENV DEBIAN_FRONTEND=noninteractive

# Outils de compilation (+ QEMU pour make run_test)
RUN apt-get update && apt-get install -y --no-install-recommends \
      git cmake ninja-build gperf ccache device-tree-compiler wget xz-utils \
      file make python3 python3-venv python3-pip ca-certificates qemu-system-arm \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m venv /opt/venv
ENV PATH=/opt/venv/bin:$PATH

# Zephyr figé sur une version précise + seulement les modules STM32
WORKDIR /workdir
RUN git init zephyr && cd zephyr \
    && git remote add origin https://github.com/zephyrproject-rtos/zephyr.git \
    && git fetch --depth 1 origin ${ZEPHYR_REV} && git checkout FETCH_HEAD \
    && cd .. && pip install --no-cache-dir west \
    && west init -l zephyr \
    && west config manifest.project-filter -- '-.*,+cmsis,+cmsis_6,+hal_stm32,+picolibc,+mbedtls,+tf-psa-crypto' \
    && west update --narrow -o=--depth=1 \
    && pip install --no-cache-dir -r zephyr/scripts/requirements-base.txt

# SDK Zephyr : compilateur ARM uniquement (x86 ou ARM selon la machine)
RUN ARCH=$([ "$TARGETARCH" = "arm64" ] && echo aarch64 || echo x86_64) \
    && wget -q https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v${SDK_VER}/zephyr-sdk-${SDK_VER}_linux-${ARCH}_minimal.tar.xz \
    && tar -xf zephyr-sdk-*.tar.xz -C /opt && rm zephyr-sdk-*.tar.xz \
    && /opt/zephyr-sdk-${SDK_VER}/setup.sh -t arm-zephyr-eabi

ENV ZEPHYR_BASE=/workdir/zephyr \
    ZEPHYR_TOOLCHAIN_VARIANT=zephyr \
    ZEPHYR_SDK_INSTALL_DIR=/opt/zephyr-sdk-1.0.1
WORKDIR /workdir/le_guily
