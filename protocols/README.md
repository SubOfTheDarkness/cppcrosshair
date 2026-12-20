# Vendored Wayland protocols

`wlr-layer-shell-unstable-v1.xml` is vendored from the wlroots protocol
repository. `xdg-shell.xml` is vendored from wayland-protocols. Both are used
to generate client bindings with `wayland-scanner`; the xdg-shell protocol
definitions are linked because the layer-shell protocol references
`xdg_popup`, although CppCrosshair does not create popups.

The source XML files retain their upstream copyright and permission notices.

The vendored layer-shell XML uses `surface_namespace` for the final
`get_layer_surface` argument instead of the upstream parameter name
`namespace`. This is a source-level rename only: it avoids generating an
invalid C++ parameter declaration and does not change the Wayland wire
protocol or the argument's meaning.
