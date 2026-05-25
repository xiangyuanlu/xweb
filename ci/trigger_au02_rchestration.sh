#!/usr/bin/env bash
set -euo pipefail

if [ -z "${AU02_RCH_PROJECT:-}" ]; then
  echo "AU02_RCH_PROJECT is not set; skip downstream trigger." >&2
  exit 0
fi

if [ -z "${AU02_RCH_TRIGGER_TOKEN:-}" ]; then
  echo "AU02_RCH_TRIGGER_TOKEN is not set; skip downstream trigger." >&2
  exit 0
fi

gitlab_url="${CI_SERVER_URL:-https://gitlab.yanfa.xbrother.com}"
ref_name="${AU02_RCH_REF:-main}"
project="${AU02_RCH_PROJECT}"

trigger_url="${gitlab_url}/api/v4/projects/${project//\//%2F}/trigger/pipeline"

if [ ! -f package/au02_trigger.env ]; then
  echo "Missing package/au02_trigger.env from package_au02_xweb artifacts." >&2
  exit 1
fi

# shellcheck disable=SC1091
source package/au02_trigger.env

if [ -z "${COMPONENT_JOB_ID:-}" ]; then
  echo "COMPONENT_JOB_ID is missing in package/au02_trigger.env." >&2
  exit 1
fi

shopt -s nullglob
xweb_packages=(package/xweb-*.tar.gz)
shopt -u nullglob

if [ "${#xweb_packages[@]}" -ne 1 ]; then
  echo "Expected exactly one xweb AU02 package, found ${#xweb_packages[@]}:" >&2
  printf '  %s\n' "${xweb_packages[@]}" >&2
  exit 1
fi

component_package_file_path="${xweb_packages[0]}"

echo "Triggering au02_rchestration pipeline"
echo "  project: ${project}"
echo "  ref: ${ref_name}"
echo "  package: ${component_package_file_path}"
echo "  package job id: ${COMPONENT_JOB_ID}"

curl --fail --show-error --silent \
  --request POST \
  --form "token=${AU02_RCH_TRIGGER_TOKEN}" \
  --form "ref=${ref_name}" \
  --form "variables[COMPONENT_NAME]=xweb" \
  --form "variables[COMPONENT_TAG]=${CI_COMMIT_TAG:-}" \
  --form "variables[COMPONENT_VERSION]=${CI_VERSION:-}" \
  --form "variables[COMPONENT_COMMIT]=${CI_COMMIT_SHA:-}" \
  --form "variables[COMPONENT_PIPELINE_ID]=${CI_PIPELINE_ID:-}" \
  --form "variables[COMPONENT_JOB_ID]=${COMPONENT_JOB_ID}" \
  --form "variables[COMPONENT_PROJECT_PATH]=${CI_PROJECT_PATH:-}" \
  --form "variables[COMPONENT_PACKAGE_JOB]=package_au02_xweb" \
  --form "variables[COMPONENT_PACKAGE_GLOB]=package/xweb-*.tar.gz" \
  --form "variables[COMPONENT_PACKAGE_FILE_PATH]=${component_package_file_path}" \
  --form "variables[COMPONENT_REF]=${CI_COMMIT_REF_NAME:-}" \
  --form "variables[COMPONENT_ARCH]=arm32" \
  --form "variables[COMPONENT_PRODUCT]=AU02" \
  "${trigger_url}"

echo
echo "Downstream pipeline trigger request sent."
