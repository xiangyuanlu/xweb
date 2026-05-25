# xweb Runner Image And Operations

This directory records the repeatable setup for the dedicated `xweb` GitLab Runner.

## Layout

```text
ci/runner/
  Dockerfile
  README.md
  assets/
    arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz
    node-v16.20.2-linux-x64.tar.xz
  scripts/
    build-image.sh
    register-runner.sh
    start-runner.sh
    export-image.sh
```

The files under `assets/` are intentionally not committed. Put the SDK archive and Node.js binary archive there before rebuilding the image.

## Build The Runner Image

Run from the repository root:

```bash
ci/runner/scripts/build-image.sh
```

The default output image is:

```text
xweb-runner-base:latest
```

The Dockerfile expects the SDK archive to extract to:

```text
/opt/xweb-tools/arm-buildroot-linux-gnueabihf_sdk-buildroot
```

## Register The Runner

Run on the Runner host:

```bash
RUNNER_TOKEN='<gitlab runner token>' ci/runner/scripts/register-runner.sh
```

Useful optional variables:

```bash
GITLAB_URL='https://gitlab.yanfa.xbrother.com/'
RUNNER_TAGS='xweb'
RUNNER_DESCRIPTION='xweb-build-runner'
```

## Start The Runner

```bash
ci/runner/scripts/start-runner.sh
```

The default directories are:

```text
/opt/gitlab-runner/xweb/config
/opt/gitlab-runner/xweb/builds
/opt/gitlab-runner/xweb/cache
```

## Export The Runner Image

```bash
ci/runner/scripts/export-image.sh
```

The default archive path is:

```text
/opt/gitlab-runner/xweb/images/xweb-runner-base-latest-YYYYmmdd-HHMMSS.tar.gz
```

Keep this archive outside temporary build directories so the Runner can be restored if the local Docker image is deleted.
