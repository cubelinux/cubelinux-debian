# cubelinux Debian

A small Debian bootc image that starts from the upstream Debian bootc image and
adds Hyprland with Quickshell.

## Image contents

- Base: `ghcr.io/daemoncores/debian-bootc:latest`
- Hyprland, Quickshell, and the Hyprland portal backend from matching Debian
  backports
- The generic XDG portal and XWayland from the normal Debian sources

The Containerfile reads Debian's `VERSION_CODENAME` from the base image and
adds `<codename>-backports`. Backports are selected explicitly only for the
desktop packages and dependencies that require newer backport versions; other
packages and available dependencies continue to come from the default Debian
sources.

The current base image already configures Debian backports. The Containerfile
reuses that source instead of adding a duplicate. It also removes the base's
unavailable DaemonCores APT source, which currently has no Trixie Release file;
the inherited bootc packages remain installed and system updates use bootc
images.

## Test desktop session

The local `build-image.sh` build enables a test session by default. It creates
a `cubelinux` account with password `cubelinux` and starts SDDM. Sign in with
those credentials and choose the Hyprland session; Hyprland starts the bundled
Quickshell panel. Use **Super+Enter** to open Foot, **Super+D** to open Fuzzel,
and **Super+Q** to close a window. The password is also used by `sudo` in the
test VM.

Quickshell (`qs`) provides the panel and shell UI; SDDM handles graphical
login. The local build and GitHub Actions currently enable this test session,
so CI-published images include the shared `cubelinux` / `cubelinux` test login.
These credentials are for disposable test VMs. Set `CUBELINUX_TEST_SESSION=0`
to disable the test account and SDDM setup in a local build; remove or change
the workflow build argument before publishing a public release image.

## Build

On Linux with Podman or Docker installed:

```sh
bash ./build-image.sh
```

Use `CONTAINER_ENGINE` to select Podman or Docker, `IMAGE_NAME` to set the local
image tag, `BASE_IMAGE` to build from another Debian bootc tag, or
`CUBELINUX_TEST_SESSION=0` to build without the local test account/session.

GitHub Actions builds the image for `linux/amd64` and publishes it to
`ghcr.io/cubelinux/cubelinux-debian` on pushes to `main` and version tags.
