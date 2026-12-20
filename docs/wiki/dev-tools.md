# Release packaging tools

The scripts in `dev-tools/` are maintainer tools for producing release artifacts. They are separate from the normal CMake build and the Arch Linux `PKGBUILD`; users do not need them to install or run CppCrosshair.

## What they do

The release workflow builds the application once in a pinned Debian 12 Docker environment with both overlay backends enabled. It stages the installed files and uses nFPM to create native packages, then uses linuxdeploy to assemble an AppImage with the required Qt and platform plugins.

The generated formats are:

- Debian package (`.deb`).
- RPM package (`.rpm`).
- Arch Linux package (`.pkg.tar.zst`).
- AppImage (`.AppImage`).

The workflow also runs package metadata checks and an AppImage startup smoke test before reporting the artifacts.

## Why this exists

Building release packages in a fixed container keeps the build environment consistent across machines. The application is compiled once, and the staged installation is reused for the different package formats. This avoids maintaining separate manual packaging procedures for each format.

## Requirements

- Git working tree with the release commit checked out.
- Docker available to build and run the Debian 12 release image.
- An x86_64 Linux host with enough disk space for the container, build tree and artifacts.

The Dockerfile installs the compiler, CMake, Qt 6 development packages, X11 and Wayland development libraries, and pinned packaging tools.

## Build a release

1. Set the application version in the root `VERSION` file using `MAJOR.MINOR.PATCH` format.
2. Commit the version change and all release-ready source changes.
3. Create a tag named `v<VERSION>` on that exact commit. The build script refuses to run if `HEAD` is not the commit referenced by that tag.
4. From the repository root, run:

```sh
bash dev-tools/build-release.sh
```

The script builds the Docker image, runs the packaging workflow inside the container and writes the artifacts to:

```text
dist/release-v<VERSION>/
```

The script builds packages; it does not create a GitHub Release or upload files. Publish the release separately and attach the generated artifacts.

## Package revision

The package revision defaults to `1`. To rebuild packages for the same application version with a different package revision:

```sh
CPPCROSSHAIR_PACKAGE_RELEASE=2 bash dev-tools/build-release.sh
```

This changes package metadata without changing the application version in `VERSION`.

## Normal development builds

For local development or testing, use CMake directly. For Arch Linux package installation from the repository, use the included `PKGBUILD`. The release script is intended for maintainers preparing distributable artifacts, not for routine user builds.
