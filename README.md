# cubelinux Debian

A small Debian bootc image that starts from the upstream Debian bootc image and
adds Hyprland with Quickshell.

## Image contents

- Base: `ghcr.io/daemoncores/debian-bootc:latest`
- Debian kernel and matching headers replace the inherited XanMod packages
- The kernel initramfs explicitly includes bootc's ComposeFS root setup
- Hyprland, Quickshell, and the Hyprland portal backend from matching Debian
  backports
- The generic XDG portal and XWayland from the normal Debian sources

The Containerfile reads Debian's `VERSION_CODENAME` from the base image and
configures that release's stable, updates, security, and backports repositories.
Backports are selected explicitly for the desktop packages and dependencies
that require newer versions; packages such as Foot, Fuzzel, and SDDM come from
the stable repositories. It replaces the base Debian source file so both
stable and backports package indexes are available without duplicate entries.
It also removes the base's unavailable DaemonCores APT source; the inherited
bootc packages remain installed and system updates use bootc images.

Before installing the Debian kernel, the image enables dracut's `bootc` module
and disables host-only initramfs generation. It replaces the base image's
explicit driver list to omit `simpledrm`, which the Debian kernel does not
provide as a loadable module, while retaining its EROFS, overlay, graphics, and
Hyper-V drivers. It places the Debian kernel and rebuilt initramfs at bootc's
canonical paths under
`/usr/lib/modules/<kernel-version>/`. The last-loaded dracut configuration
overrides the base driver's list, and the final dracut run fails the image
build if driver installation reports an error. The build checks for bootc's
`initramfs-setup` and `bootc-root-setup.service`, and verifies that EROFS and
overlay support is either listed in the kernel's built-in module metadata or
included as modules in the initramfs. Both filesystems are required for the
ComposeFS root mount.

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
