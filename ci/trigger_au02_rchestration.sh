#!/usr/bin/env bash
set -euo pipefail

if [ -z "${AU02_PROJECT:-}" ]; then
  echo "AU02_PROJECT is not set; skip downstream trigger." >&2
  exit 0
fi

if [ -z "${AU02_TRIGGER_TOKEN:-}" ]; then
  echo "AU02_TRIGGER_TOKEN is not set; skip downstream trigger." >&2
  exit 0
fi

gitlab_url="${CI_SERVER_URL:-https://gitlab.yanfa.xbrother.com}"
ref_name="${AU02_REF:-feature/V3R4/workflow_test}"
project="${AU02_PROJECT}"

trigger_url="${gitlab_url}/api/v4/projects/${project//\//%2F}/trigger/pipeline"

echo "Triggering AU02 product pipeline"
echo "  project: ${project}"
echo "  ref: ${ref_name}"
echo "  xweb ref: ${CI_COMMIT_REF_NAME:-}"
echo "  xweb commit: ${CI_COMMIT_SHA:-}"

curl --fail --show-error --silent \
  --request POST \
  --form "token=${AU02_TRIGGER_TOKEN}" \
  --form "ref=${ref_name}" \
  --form "variables[TRIGGER_SOURCE]=xweb" \
  --form "variables[XWEB_REF]=${CI_COMMIT_REF_NAME:-}" \
  --form "variables[XWEB_COMMIT]=${CI_COMMIT_SHA:-}" \
  --form "variables[XWEB_PIPELINE_ID]=${CI_PIPELINE_ID:-}" \
  --form "variables[XWEB_PROJECT_PATH]=${CI_PROJECT_PATH:-}" \
  "${trigger_url}"

echo
echo "AU02 product pipeline trigger request sent."
