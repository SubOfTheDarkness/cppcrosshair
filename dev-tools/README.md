# Maintainer release tools

These tools are for preparing release artifacts; they are not required by users
who build CppCrosshair through CMake or use the Arch PKGBUILD/AUR recipe.

## Build a release

1. Set the release version in the root `VERSION` file.
2. Commit the version change.
3. Create an annotated or lightweight tag named `v<VERSION>` on that exact commit.
4. Run from the repository root:

   ```sh
   bash dev-tools/build-release.sh
   ```

The script verifies that the current commit is tagged with the version from
`VERSION`, builds the Debian 12 release image, and runs the rest of the build
inside that container.

The application is compiled once with both overlay backends enabled. The
staged installation is then used to create:

- DEB package
- RPM package
- Arch Linux package
- AppImage built with linuxdeploy and its Qt/AppImage plugins

Artifacts are written to `dist/release-v<VERSION>/`.

The Docker image pins nFPM and the linuxdeploy tools to versioned releases.
SHA-256 checks are used for release assets for which the upstream digest is
pinned in the Dockerfile. The Qt plugin is pinned to its versioned release
asset; upstream does not currently publish a separate checksum file for it.

## Package release revision

The package revision defaults to `1`. To rebuild packages for the same
application version with a different package revision:

```sh
CPPCROSSHAIR_PACKAGE_RELEASE=2 bash dev-tools/build-release.sh
```

This changes the package release metadata without changing the application
version from `VERSION`.

## Manual single-backend builds

The release script always enables both backends. To create a local
single-backend build, use CMake directly as documented in the root README.
