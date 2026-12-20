# Vendored Wayland protocols

`wlr-layer-shell-unstable-v1.xml` is vendored from the wlroots protocol
repository. `xdg-shell.xml` is vendored from wayland-protocols. Both are used
to generate client bindings with `wayland-scanner`; the xdg-shell protocol
definitions are linked because the layer-shell protocol references
`xdg_popup`, although CppCrosshair does not create popups.

The source XML files retain their upstream copyright and permission notices.
