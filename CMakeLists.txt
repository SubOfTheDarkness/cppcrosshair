cmake_minimum_required(VERSION 3.18)
project(CppCrosshair VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

include(GNUInstallDirs)
include(CTest)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Threads REQUIRED)
find_package(X11 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
find_program(WAYLAND_SCANNER_EXECUTABLE wayland-scanner REQUIRED)

if(NOT X11_Xpm_FOUND)
    message(FATAL_ERROR "libXpm development files are required for the X11 backend.")
endif()

set(CPP_CROSSHAIR_LIBEXECDIR_REL "${CMAKE_INSTALL_LIBEXECDIR}/cppcrosshair")

add_executable(cppcrosshair src/cli/main.cpp)
target_include_directories(cppcrosshair PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/common")
target_compile_definitions(cppcrosshair PRIVATE
    CPP_CROSSHAIR_VERSION="${PROJECT_VERSION}"
    CPP_CROSSHAIR_LIBEXECDIR_REL="${CPP_CROSSHAIR_LIBEXECDIR_REL}"
)

set(WAYLAND_PROTOCOL_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(WLR_LAYER_SHELL_XML
    "${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-layer-shell-unstable-v1.xml")
set(WLR_LAYER_SHELL_HEADER
    "${WAYLAND_PROTOCOL_DIR}/wlr-layer-shell-unstable-v1-client-protocol.h")
set(WLR_LAYER_SHELL_CODE
    "${WAYLAND_PROTOCOL_DIR}/wlr-layer-shell-unstable-v1-protocol.c")
set(XDG_SHELL_XML "${CMAKE_CURRENT_SOURCE_DIR}/protocols/xdg-shell.xml")
set(XDG_SHELL_HEADER "${WAYLAND_PROTOCOL_DIR}/xdg-shell-client-protocol.h")
set(XDG_SHELL_CODE "${WAYLAND_PROTOCOL_DIR}/xdg-shell-protocol.c")

add_custom_command(
    OUTPUT "${WLR_LAYER_SHELL_HEADER}" "${WLR_LAYER_SHELL_CODE}"
           "${XDG_SHELL_HEADER}" "${XDG_SHELL_CODE}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${WAYLAND_PROTOCOL_DIR}"
    COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" client-header
            "${WLR_LAYER_SHELL_XML}" "${WLR_LAYER_SHELL_HEADER}"
    COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" private-code
            "${WLR_LAYER_SHELL_XML}" "${WLR_LAYER_SHELL_CODE}"
    COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" client-header
            "${XDG_SHELL_XML}" "${XDG_SHELL_HEADER}"
    COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" private-code
            "${XDG_SHELL_XML}" "${XDG_SHELL_CODE}"
    DEPENDS "${WLR_LAYER_SHELL_XML}" "${XDG_SHELL_XML}"
    VERBATIM
)

add_executable(cppcrosshair-overlay
    src/overlay/overlay-main.cpp
    src/overlay/x11-backend.cpp
    src/overlay/wayland-backend.cpp
    "${WLR_LAYER_SHELL_HEADER}"
    "${WLR_LAYER_SHELL_CODE}"
    "${XDG_SHELL_HEADER}"
    "${XDG_SHELL_CODE}"
)
target_include_directories(cppcrosshair-overlay PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/overlay"
    "${WAYLAND_PROTOCOL_DIR}"
)
target_link_libraries(cppcrosshair-overlay PRIVATE
    X11::X11 X11::Xext X11::Xpm
    Qt6::Gui
    PkgConfig::WAYLAND_CLIENT
)
target_compile_options(cppcrosshair-overlay PRIVATE -Wall -Wextra -Wpedantic)

add_executable(cppcrosshair-editor
    src/editor/editor-main.cpp
    src/editor/editor-window.h
    src/editor/editor-window.cpp
    overlay_editor_window.ui
    pixel_canvas.h
    pixel_canvas.cpp
    terminal_about_dialog.cpp
    terminal_about_dialog.h
)
target_include_directories(cppcrosshair-editor PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common"
)
target_link_libraries(cppcrosshair-editor PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Threads::Threads)
# The editor uses a Qt Designer .ui form and Q_OBJECT classes.
set_target_properties(cppcrosshair-editor PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_compile_options(cppcrosshair-editor PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS cppcrosshair RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT app)
install(TARGETS cppcrosshair-overlay cppcrosshair-editor
    RUNTIME DESTINATION "${CPP_CROSSHAIR_LIBEXECDIR_REL}" COMPONENT app)
install(FILES cppcrosshair.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications" COMPONENT app)
install(FILES icon.png
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps" RENAME cppcrosshair.png COMPONENT app)
install(FILES LICENSE
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/cppcrosshair" COMPONENT app)

set(CPACK_PACKAGE_NAME "cppcrosshair")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_RELEASE "1")
set(CPACK_PACKAGE_CONTACT "SubOfTheDarkness <204970490+SubOfTheDarkness@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Pixel-art crosshair editor and overlay manager")
set(CPACK_PACKAGE_VENDOR "SubOfTheDarkness")
set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_APP_PACKAGE_NAME "cppcrosshair")
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libc6, libqt6widgets6 (>= 6.0), libqt6gui6 (>= 6.0), libx11-6, libxext6, libxpm4, libwayland-client0")
set(CPACK_STRIP_FILES TRUE)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_ALL app)
include(CPack)
