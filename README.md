# cubelinux Debian

This is a clean Debian-based implementation of cubelinux. The existing Fedora
project is the behavioral reference; its source files are not copied into this
repository. See [the behavioral reference](docs/behavioral-reference.md) for
the feature requirements being carried forward.

The target is a KDE Plasma desktop built as a bootc image from
`ghcr.io/daemoncores/debian-bootc`. The image definition and a new C++/Qt
Updater implementation are in place. The updater is compiled in a separate
image-build stage so development packages do not enter the runtime image.
GitHub Actions builds and publishes the OCI image to GHCR.

## Base image

The current upstream image documentation lists `latest` and does not list a
`minimal` variant. This environment could not query GHCR directly, so check the
tag before the first build:

```sh
podman manifest inspect ghcr.io/daemoncores/debian-bootc:minimal
```

If that succeeds, build with
`BASE_IMAGE=ghcr.io/daemoncores/debian-bootc:minimal bash ./build-image.sh`;
otherwise the local build defaults to `:latest`. The
upstream project currently reports its installer ISOs as broken, so this
repository does not claim to produce an installable ISO.

## Build

On Linux with Podman or Docker installed:

```sh
bash ./build-image.sh
```

Set `CONTAINER_ENGINE` to choose Podman or Docker, `IMAGE_NAME` to select the
local image tag, or `BASE_IMAGE` to select an upstream bootc image.

## Port scope

The Fedora project is used to understand cubelinux's intended behavior and
user-facing features. The desktop image and Updater have new Debian-specific
implementations. Linux Subsystem host integration still needs a fresh
implementation. The existing Fedora Runtime OCI image remains a separate
guest dependency unless a later design replaces it.

## License

New cubelinux source uses GPL-3.0-or-later. Debian and other software in the
image retain their own licenses.
