# Maintainer release tools

The release packaging workflow is documented in the [Release packaging tools wiki article](../docs/wiki/dev-tools.md).

Quick reference:

1. Set the release version in `VERSION`.
2. Commit the release-ready changes.
3. Create a tag named `v<VERSION>` on that exact commit.
4. From the repository root, run:

```sh
bash dev-tools/build-release.sh
```

The script builds inside a Debian 12 Docker image and writes DEB, RPM, Arch Linux and AppImage artifacts to `dist/release-v<VERSION>/`. It does not publish a GitHub Release or upload the artifacts.

To change the package revision without changing the application version:

```sh
CPPCROSSHAIR_PACKAGE_RELEASE=2 bash dev-tools/build-release.sh
```

See the wiki article for requirements, validation steps and details of the release process.
