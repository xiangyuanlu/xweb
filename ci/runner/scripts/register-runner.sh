#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="${IMAGE_NAME:-xweb-runner-base:latest}"
RUNNER_ROOT="${RUNNER_ROOT:-/opt/gitlab-runner/xweb}"
GITLAB_URL="${GITLAB_URL:-https://gitlab.yanfa.xbrother.com/}"
RUNNER_DESCRIPTION="${RUNNER_DESCRIPTION:-xweb-build-runner}"
RUNNER_TAGS="${RUNNER_TAGS:-xweb}"

if [ -z "${RUNNER_TOKEN:-}" ]; then
  echo "RUNNER_TOKEN is required" >&2
  exit 1
fi

mkdir -p "${RUNNER_ROOT}/config" "${RUNNER_ROOT}/builds" "${RUNNER_ROOT}/cache"

docker run --rm \
  --entrypoint gitlab-runner \
  -v "${RUNNER_ROOT}/config:/etc/gitlab-runner" \
  -v "${RUNNER_ROOT}/builds:/builds" \
  -v "${RUNNER_ROOT}/cache:/cache" \
  "${IMAGE_NAME}" register \
  --non-interactive \
  --url "${GITLAB_URL}" \
  --registration-token "${RUNNER_TOKEN}" \
  --executor shell \
  --description "${RUNNER_DESCRIPTION}" \
  --tag-list "${RUNNER_TAGS}" \
  --run-untagged="false" \
  --locked="false" \
  --builds-dir "/builds" \
  --cache-dir "/cache"
