FROM --platform=linux/amd64 ubuntu:24.04

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        clang-18 lld-18 llvm-18 llvm-18-dev make wget unzip python3 ca-certificates \
 && rm -rf /var/lib/apt/lists/*

ARG SDK_VERSION=v0.50
ARG SDK_CRT_COMMIT=dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0
ARG SDK_CRT_SHA256=6437a882b43d135dc131d91b6b2b7b881d6953761c978aa5226e7ddeba275b8d
RUN wget -q -O /tmp/sdk.zip \
        https://github.com/ps5-payload-dev/sdk/releases/download/${SDK_VERSION}/ps5-payload-sdk.zip \
 && unzip -q -d /opt /tmp/sdk.zip \
 && rm /tmp/sdk.zip \
 && wget -q -O /tmp/sdk-crt.zip \
        https://github.com/ps5-payload-dev/sdk/archive/${SDK_CRT_COMMIT}.zip \
 && echo "${SDK_CRT_SHA256}  /tmp/sdk-crt.zip" | sha256sum -c - \
 && unzip -q -d /tmp /tmp/sdk-crt.zip \
 && LLVM_CONFIG=/usr/bin/llvm-config-18 DESTDIR=/opt/ps5-payload-sdk \
        make -C /tmp/sdk-${SDK_CRT_COMMIT}/crt install \
 && rm -rf /tmp/sdk-crt.zip /tmp/sdk-${SDK_CRT_COMMIT}

ENV LLVM_CONFIG=/usr/bin/llvm-config-18 \
    PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk

WORKDIR /work
