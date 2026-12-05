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

This image does not yet configure a display manager or a custom Quickshell
interface. Log in on a TTY and run `Hyprland` to start the compositor. Quickshell
is installed as `qs`; place a configuration at
`~/.config/quickshell/<name>/shell.qml` and start it with `qs -c <name>`.

## Build

On Linux with Podman or Docker installed:

```sh
bash ./build-image.sh
```

Use `CONTAINER_ENGINE` to select Podman or Docker, `IMAGE_NAME` to set the local
image tag, or `BASE_IMAGE` to build from another Debian bootc tag.

GitHub Actions builds the image for `linux/amd64` and publishes it to
`ghcr.io/cubelinux/cubelinux-debian` on pushes to `main` and version tags.
