# Release and packaging tools

This page describes the maintainer-side release tooling. It is not required for normal development builds or for users running an already-built application.

## Linux release packaging

The scripts in `dev-tools/` build Linux release artifacts. The release workflow builds the application in a pinned Debian 12 Docker environment with both Linux overlay backends enabled. It stages the installed files and uses nFPM to create native packages, then uses linuxdeploy to assemble an AppImage with the required Qt and platform plugins.

The generated formats are:

- Debian package (`.deb`).
- RPM package (`.rpm`).
- Arch Linux package (`.pkg.tar.zst`).
- AppImage (`.AppImage`).

The workflow also runs package metadata checks and an AppImage startup smoke test before reporting the artifacts.

### Why use a container?

Building release packages in a fixed container keeps the build environment consistent across machines. The application is compiled once, and the staged installation is reused for the different package formats. This avoids maintaining separate manual packaging procedures for each format.

### Requirements

- Git working tree with the release commit checked out.
- Docker available to build and run the Debian 12 release image.
- An x86_64 Linux host with enough disk space for the container, build tree and artifacts.

The Dockerfile installs the compiler, CMake, Qt 6 development packages, X11 and Wayland development libraries, and pinned packaging tools.

### Build Linux release artifacts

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

### Package revision

The package revision defaults to `1`. To rebuild packages for the same application version with a different package revision:

```sh
CPPCROSSHAIR_PACKAGE_RELEASE=2 bash dev-tools/build-release.sh
```

This changes package metadata without changing the application version in `VERSION`.

## Windows build workflow

Windows builds use a separate GitHub Actions workflow. It runs on Windows Server 2022 with the Visual Studio 2022 x64 toolchain and Qt 6.8.3 for MSVC 2022.

The workflow:

1. Checks out the tagged source.
2. Configures CMake for x64 and the native Win32 overlay backend.
3. Builds the CLI/TUI manager, editor and overlay in Release mode.
4. Installs the three executables into a staging directory.
5. Runs `windeployqt` for each executable to include the Qt runtime and platform plugins.
6. Checks that the executables and `platforms/qwindows.dll` exist.
7. Runs CLI version and backend-help smoke tests.
8. Creates `CppCrosshair-windows-x64.zip` and uploads it as an Actions artifact.

The workflow is triggered by version tags matching `v*`. The uploaded artifact is temporary (14-day retention in the current workflow); this workflow does not create a GitHub Release or attach the ZIP to one automatically.

For a manual Windows build and portable deployment instructions, see [Installation and building](installation.md).

## Normal development builds

For local development or testing, use CMake directly (or `PKGBUILD` for Arch-based distributions). The Linux release packaging script is intended for maintainers preparing distributable Linux artifacts, not for routine user builds. Windows users can follow the manual MSVC build instructions or download the Windows artifact produced by the tagged workflow.
