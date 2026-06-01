#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="${IMAGE_NAME:-xweb-runner-base:latest}"
RUNNER_NAME="${RUNNER_NAME:-xweb-gitlab-runner}"
RUNNER_ROOT="${RUNNER_ROOT:-/opt/gitlab-runner/xweb}"

mkdir -p "${RUNNER_ROOT}/config" "${RUNNER_ROOT}/builds" "${RUNNER_ROOT}/cache"

if docker ps --format '{{.Names}}' | grep -Fxq "${RUNNER_NAME}"; then
  echo "runner container already running: ${RUNNER_NAME}"
  exit 0
fi

if docker ps -a --format '{{.Names}}' | grep -Fxq "${RUNNER_NAME}"; then
  echo "starting existing runner container: ${RUNNER_NAME}"
  docker start "${RUNNER_NAME}"
  exit 0
fi

docker run -d \
  --name "${RUNNER_NAME}" \
  --restart always \
  -v "${RUNNER_ROOT}/config:/etc/gitlab-runner" \
  -v "${RUNNER_ROOT}/builds:/builds" \
  -v "${RUNNER_ROOT}/cache:/cache" \
  -v /var/run/docker.sock:/var/run/docker.sock \
  "${IMAGE_NAME}"
