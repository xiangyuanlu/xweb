#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="${IMAGE_NAME:-xweb-runner-base:latest}"
BASE_IMAGE="${BASE_IMAGE:-base}"
SDK_ARCHIVE="${SDK_ARCHIVE:-ci/runner/assets/arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz}"
NODE_ARCHIVE="${NODE_ARCHIVE:-ci/runner/assets/node-v16.20.2-linux-x64.tar.xz}"

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
cd "${repo_root}"

if [ ! -f "${SDK_ARCHIVE}" ]; then
  echo "missing SDK archive: ${SDK_ARCHIVE}" >&2
  exit 1
fi

if [ ! -f "${NODE_ARCHIVE}" ]; then
  echo "missing Node.js archive: ${NODE_ARCHIVE}" >&2
  exit 1
fi

docker build \
  --build-arg "BASE_IMAGE=${BASE_IMAGE}" \
  --build-arg "SDK_ARCHIVE=${SDK_ARCHIVE}" \
  --build-arg "NODE_ARCHIVE=${NODE_ARCHIVE}" \
  -f ci/runner/Dockerfile \
  -t "${IMAGE_NAME}" \
  .
