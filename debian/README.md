# ruis-render-metal — debian directory

This directory does **not** contain a Debian package.

`ruis-render-metal` is the Metal renderer for ruis and is **Apple-only**
(macOS and iOS): it requires the Metal and QuartzCore frameworks and the
metal-cpp headers, so it cannot be packaged for Debian/Ubuntu (or any other
non-Apple platform).

The directory still exists because **the debian changelog/version is the
primary location for the version** of this renderer: the CI
(`myci-deb-version.sh` / `myci-deb-version.ps1`) reads the version from
`debian/changelog` and applies it to the vcpkg/doxygen/pkg-config packages,
even though only the macOS/iOS builds of them are actually produced.

* `changelog` — the project's actual changelog, in the standard Debian changelog format
  (release line in `(major.minor.patch[-rev])` form, one bullet per entry,
  `-- Author <email>  Date Time` footer line). The ci tooling parses the
  first line for the version; keep that line's format.
