# Behavioral reference

This document records the behavior to carry forward from the existing
cubelinux project. It is a requirements reference only; implementation files
are written independently for Debian.

## Desktop image

- Identify the operating system as `cubelinux`, always lowercase.
- Provide a Plasma desktop with the core file, settings, display, audio,
  network, Bluetooth, and screenshot tools used by the existing desktop.
- Keep system-image updates transactional through bootc.
- Do not treat KDE kiosk settings as a security boundary. Any restricted
  launch behavior needs a Debian-compatible implementation and its own review.

## Updater

- Check for a newer system image after login and on a daily schedule.
- Stage updates automatically when NetworkManager reports an unmetered
  connection. On metered or unknown connections, let the user start the
  download from the Updater.
- Never reboot without the user's explicit action.
- Restrict privileged operations to checking, downloading, and applying a
  staged bootc update. Do not expose arbitrary commands or arguments.
- Show the current and staged image versions, progress, errors, and release
  notes in the KDE session.

## Linux Subsystem

- Keep the Fedora Runtime as a separate OCI guest image unless its maintainer
  changes that product boundary.
- Run the guest in an unprivileged LXC container with outbound user-mode
  networking and an automatically shared home folder.
- Integrate guest windows and audio with the Plasma session. Keep extra host
  folder sharing and inbound port exposure opt-in.
- Treat the existing implementation as a behavior guide; write Debian host
  integration afresh and validate it independently.

## Implementation boundary

Old source code, manifests, and build scripts are not copied. The old project
may be read to understand user-facing behavior, defaults, and integration
requirements. Debian package choices, build logic, and component source in
this repository must be implemented and reviewed as new code.
