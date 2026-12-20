cmake_minimum_required(VERSION 3.18)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" CPPCROSSHAIR_VERSION)
string(STRIP "${CPPCROSSHAIR_VERSION}" CPPCROSSHAIR_VERSION)
if(NOT CPPCROSSHAIR_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR
        "VERSION must contain a numeric MAJOR.MINOR.PATCH version; got '${CPPCROSSHAIR_VERSION}'.")
endif()

project(CppCrosshair VERSION "${CPPCROSSHAIR_VERSION}" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)

if(WIN32)
    option(CPPCROSSHAIR_ENABLE_WIN32 "Build the native Win32 overlay backend" ON)
    set(CPPCROSSHAIR_ENABLE_X11 OFF)
    set(CPPCROSSHAIR_ENABLE_WAYLAND OFF)
    if(NOT CPPCROSSHAIR_ENABLE_WIN32)
        message(FATAL_ERROR "The Win32 overlay backend is required on Windows.")
    endif()
else()
    option(CPPCROSSHAIR_ENABLE_X11 "Build the X11 overlay backend" ON)
    option(CPPCROSSHAIR_ENABLE_WAYLAND "Build the Wayland overlay backend" ON)
    set(CPPCROSSHAIR_ENABLE_WIN32 OFF)
    if(NOT CPPCROSSHAIR_ENABLE_X11 AND NOT CPPCROSSHAIR_ENABLE_WAYLAND)
        message(FATAL_ERROR "At least one overlay backend must be enabled.")
    endif()

    if(CPPCROSSHAIR_ENABLE_X11)
        message(STATUS "CppCrosshair X11 backend: enabled")
        find_package(X11 REQUIRED COMPONENTS Xext Xpm Xrender)
    else()
        message(WARNING
            "CppCrosshair X11 backend is disabled. '--backend x11' will be unavailable.")
    endif()

    if(CPPCROSSHAIR_ENABLE_WAYLAND)
        message(STATUS "CppCrosshair Wayland backend: enabled")
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
        find_program(WAYLAND_SCANNER_EXECUTABLE wayland-scanner REQUIRED)
    else()
        message(WARNING
            "CppCrosshair Wayland backend is disabled. '--backend wayland' will be unavailable.")
    endif()
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network LinguistTools)

if(CPPCROSSHAIR_ENABLE_X11)
    set(CPP_CROSSHAIR_HAS_X11 1)
else()
    set(CPP_CROSSHAIR_HAS_X11 0)
endif()

if(CPPCROSSHAIR_ENABLE_WAYLAND)
    set(CPP_CROSSHAIR_HAS_WAYLAND 1)
else()
    set(CPP_CROSSHAIR_HAS_WAYLAND 0)
endif()

if(CPPCROSSHAIR_ENABLE_WIN32)
    set(CPP_CROSSHAIR_HAS_WINDOWS 1)
else()
    set(CPP_CROSSHAIR_HAS_WINDOWS 0)
endif()

function(cppcrosshair_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

if(WIN32)
    set(CPP_CROSSHAIR_LIBEXECDIR_REL "${CMAKE_INSTALL_BINDIR}")
else()
    set(CPP_CROSSHAIR_LIBEXECDIR_REL "${CMAKE_INSTALL_LIBEXECDIR}/cppcrosshair")
endif()

qt_add_executable(cppcrosshair src/cli/main.cpp)
target_include_directories(cppcrosshair PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/common")
target_compile_definitions(cppcrosshair PRIVATE
    CPP_CROSSHAIR_VERSION="${PROJECT_VERSION}"
    CPP_CROSSHAIR_LIBEXECDIR_REL="${CPP_CROSSHAIR_LIBEXECDIR_REL}"
    CPP_CROSSHAIR_HAS_X11=${CPP_CROSSHAIR_HAS_X11}
    CPP_CROSSHAIR_HAS_WAYLAND=${CPP_CROSSHAIR_HAS_WAYLAND}
    CPP_CROSSHAIR_HAS_WINDOWS=${CPP_CROSSHAIR_HAS_WINDOWS}
)
cppcrosshair_set_warnings(cppcrosshair)
target_link_libraries(cppcrosshair PRIVATE Qt6::Core Qt6::Network)

set(OVERLAY_SOURCES
    src/overlay/overlay-main.cpp
)
set(OVERLAY_LIBRARIES Qt6::Core Qt6::Network)

if(WIN32)
    list(APPEND OVERLAY_SOURCES src/overlay/windows-backend.cpp)
    list(APPEND OVERLAY_LIBRARIES Qt6::Gui user32 gdi32)
elseif(CPPCROSSHAIR_ENABLE_X11)
    list(APPEND OVERLAY_SOURCES src/overlay/x11-backend.cpp)
    list(APPEND OVERLAY_LIBRARIES X11::X11 X11::Xext X11::Xpm X11::Xrender)
endif()

if(CPPCROSSHAIR_ENABLE_WAYLAND)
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

    list(APPEND OVERLAY_SOURCES
        src/overlay/wayland-backend.cpp
        "${WLR_LAYER_SHELL_HEADER}"
        "${WLR_LAYER_SHELL_CODE}"
        "${XDG_SHELL_HEADER}"
        "${XDG_SHELL_CODE}"
    )
    list(APPEND OVERLAY_LIBRARIES Qt6::Gui PkgConfig::WAYLAND_CLIENT)
endif()

if(WIN32)
    set(CPPCROSSHAIR_GUI_TARGET_ARG WIN32)
endif()
qt_add_executable(cppcrosshair-overlay ${CPPCROSSHAIR_GUI_TARGET_ARG} ${OVERLAY_SOURCES})
target_include_directories(cppcrosshair-overlay PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/overlay"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/platform"
)
if(CPPCROSSHAIR_ENABLE_WAYLAND)
    target_include_directories(cppcrosshair-overlay PRIVATE "${WAYLAND_PROTOCOL_DIR}")
endif()
target_link_libraries(cppcrosshair-overlay PRIVATE ${OVERLAY_LIBRARIES})
target_compile_definitions(cppcrosshair-overlay PRIVATE
    CPP_CROSSHAIR_HAS_X11=${CPP_CROSSHAIR_HAS_X11}
    CPP_CROSSHAIR_HAS_WAYLAND=${CPP_CROSSHAIR_HAS_WAYLAND}
    CPP_CROSSHAIR_HAS_WINDOWS=${CPP_CROSSHAIR_HAS_WINDOWS}
)
cppcrosshair_set_warnings(cppcrosshair-overlay)

qt_add_executable(cppcrosshair-editor ${CPPCROSSHAIR_GUI_TARGET_ARG}
    src/editor/editor-main.cpp
    src/editor/editor-window.h
    src/editor/editor-window.cpp
    src/editor/overlay_editor_window.ui
    src/editor/pixel-canvas.h
    src/editor/pixel-canvas.cpp
    src/editor/terminal-about-dialog.h
    src/editor/terminal-about-dialog.cpp
)
target_include_directories(cppcrosshair-editor PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/editor"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/platform"
)
target_link_libraries(cppcrosshair-editor PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network
)
target_compile_definitions(cppcrosshair-editor PRIVATE
    CPP_CROSSHAIR_VERSION="${PROJECT_VERSION}"
)
set_target_properties(cppcrosshair-editor PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/src/editor"
)
cppcrosshair_set_warnings(cppcrosshair-editor)

if(WIN32)
    target_link_libraries(cppcrosshair-editor PRIVATE user32)
    foreach(target cppcrosshair-editor cppcrosshair-overlay)
        target_compile_definitions(${target} PRIVATE
            WINVER=0x0A00
            _WIN32_WINNT=0x0A00
        )
    endforeach()
endif()

set(CPPCROSSHAIR_TRANSLATION_TS_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/cppcrosshair_en.ts"
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/cppcrosshair_ru.ts"
)
set_source_files_properties(${CPPCROSSHAIR_TRANSLATION_TS_FILES}
    PROPERTIES OUTPUT_LOCATION "${CMAKE_CURRENT_BINARY_DIR}/translations")
# Qt 6.10+ detects ID-based entries by their empty TS context. Keep the
# catalogue context names empty; -idbased is still needed by older Qt 6.
qt_add_translations(cppcrosshair
    TS_FILES ${CPPCROSSHAIR_TRANSLATION_TS_FILES}
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/common/translation-ids.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/editor/overlay_editor_window.ui"
    QM_FILES_OUTPUT_VARIABLE CPPCROSSHAIR_QM_FILES
    LRELEASE_OPTIONS "-idbased"
)

# Give each generated catalogue an explicit runtime resource name. This keeps
# the :/cppcrosshair/i18n lookup stable across Qt/CMake versions.
foreach(qm_file IN LISTS CPPCROSSHAIR_QM_FILES)
    get_filename_component(qm_name "${qm_file}" NAME)
    set_source_files_properties("${qm_file}" PROPERTIES
        QT_RESOURCE_ALIAS "${qm_name}")
endforeach()

qt_add_resources(cppcrosshair "cli_translations"
    PREFIX "/cppcrosshair/i18n"
    FILES ${CPPCROSSHAIR_QM_FILES}
)
qt_add_resources(cppcrosshair-overlay "overlay_translations"
    PREFIX "/cppcrosshair/i18n"
    FILES ${CPPCROSSHAIR_QM_FILES}
)
qt_add_resources(cppcrosshair-editor "editor_translations"
    PREFIX "/cppcrosshair/i18n"
    FILES ${CPPCROSSHAIR_QM_FILES}
)
add_dependencies(cppcrosshair release_translations)
add_dependencies(cppcrosshair-overlay release_translations)
add_dependencies(cppcrosshair-editor release_translations)

install(TARGETS cppcrosshair
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT app)
install(TARGETS cppcrosshair-overlay cppcrosshair-editor
    RUNTIME DESTINATION "${CPP_CROSSHAIR_LIBEXECDIR_REL}" COMPONENT app)
install(FILES LICENSE
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/cppcrosshair" COMPONENT app)

if(NOT WIN32)
install(FILES cppcrosshair.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications" COMPONENT app)
install(FILES icon.png
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps"
    RENAME cppcrosshair.png COMPONENT app)
install(FILES docs/man/man1/cppcrosshair.1
    DESTINATION "${CMAKE_INSTALL_MANDIR}/man1" COMPONENT app)
install(FILES docs/man/ru/man1/cppcrosshair.1
    DESTINATION "${CMAKE_INSTALL_MANDIR}/ru/man1" COMPONENT app)
set(CPACK_PACKAGE_NAME "cppcrosshair")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_RELEASE "1")
set(CPACK_PACKAGE_CONTACT "SubOfTheDarkness <204970490+SubOfTheDarkness@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Pixel-art crosshair editor and overlay manager")
set(CPACK_PACKAGE_VENDOR "SubOfTheDarkness")
set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_APP_PACKAGE_NAME "cppcrosshair")
set(CPACK_DEBIAN_PACKAGE_CONFLICTS
    "cppcrosshair-toolkit, cppcrosshair-toolkit-git")

set(CPP_CROSSHAIR_DEB_DEPENDS
    "libc6"
    "libqt6widgets6 (>= 6.0)"
    "libqt6gui6 (>= 6.0)"
    "libqt6network6 (>= 6.0)"
)
if(CPPCROSSHAIR_ENABLE_X11)
    list(APPEND CPP_CROSSHAIR_DEB_DEPENDS
        "libx11-6" "libxext6" "libxpm4" "libxrender1")
endif()
if(CPPCROSSHAIR_ENABLE_WAYLAND)
    list(APPEND CPP_CROSSHAIR_DEB_DEPENDS "libwayland-client0")
endif()
list(JOIN CPP_CROSSHAIR_DEB_DEPENDS ", " CPACK_DEBIAN_PACKAGE_DEPENDS)

set(CPACK_STRIP_FILES TRUE)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_ALL app)
include(CPack)
endif()
