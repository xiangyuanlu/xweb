#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="${IMAGE_NAME:-xweb-runner-base:latest}"
RUNNER_ROOT="${RUNNER_ROOT:-/opt/gitlab-runner/xweb}"
EXPORT_DIR="${EXPORT_DIR:-${RUNNER_ROOT}/images}"
timestamp="$(date +%Y%m%d-%H%M%S)"
safe_image_name="${IMAGE_NAME//[:\/]/-}"
archive="${EXPORT_ARCHIVE:-${EXPORT_DIR}/${safe_image_name}-${timestamp}.tar.gz}"

mkdir -p "$(dirname "${archive}")"

docker image inspect "${IMAGE_NAME}" >/dev/null
docker save "${IMAGE_NAME}" | gzip -c > "${archive}"

sha256sum "${archive}" > "${archive}.sha256"
ls -lh "${archive}" "${archive}.sha256"
