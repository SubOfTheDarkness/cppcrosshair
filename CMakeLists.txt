cmake_minimum_required(VERSION 3.16)
project(CppCrosshair VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

include(GNUInstallDirs)
include(CTest)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(X11 REQUIRED)

if(NOT X11_Xpm_FOUND)
    message(FATAL_ERROR "libXpm development files are required for the X11 backend.")
endif()

set(CPP_CROSSHAIR_LIBEXECDIR_REL "\${CMAKE_INSTALL_LIBEXECDIR}/cppcrosshair")

add_executable(cppcrosshair src/cli/main.cpp)
target_include_directories(cppcrosshair PRIVATE "\${CMAKE_CURRENT_SOURCE_DIR}/src/common")
target_compile_definitions(cppcrosshair PRIVATE
    CPP_CROSSHAIR_VERSION="\${PROJECT_VERSION}"
    CPP_CROSSHAIR_LIBEXECDIR_REL="\${CPP_CROSSHAIR_LIBEXECDIR_REL}"
)

add_executable(cppcrosshair-overlay src/overlay/overlay-main.cpp)
target_include_directories(cppcrosshair-overlay PRIVATE
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/common"
)
target_link_libraries(cppcrosshair-overlay PRIVATE X11::X11 X11::Xext X11::Xpm)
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
    "\${CMAKE_CURRENT_SOURCE_DIR}"
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/common"
)
target_link_libraries(cppcrosshair-editor PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_options(cppcrosshair-editor PRIVATE -Wall -Wextra -Wpedantic)

option(BUILD_PLASMA_WIDGET "Build KDE Plasma 6 configuration widget plugin" OFF)
if(BUILD_PLASMA_WIDGET)
    find_package(Qt6 REQUIRED COMPONENTS Qml)
    add_subdirectory(plasma-widget)
endif()

install(TARGETS cppcrosshair RUNTIME DESTINATION "\${CMAKE_INSTALL_BINDIR}" COMPONENT app)
install(TARGETS cppcrosshair-overlay cppcrosshair-editor
    RUNTIME DESTINATION "\${CPP_CROSSHAIR_LIBEXECDIR_REL}" COMPONENT app)
install(FILES cppcrosshair.desktop
    DESTINATION "\${CMAKE_INSTALL_DATADIR}/applications" COMPONENT app)
install(FILES icon.png
    DESTINATION "\${CMAKE_INSTALL_DATADIR}/pixmaps" RENAME cppcrosshair.png COMPONENT app)

set(CPACK_PACKAGE_NAME "cppcrosshair")
set(CPACK_PACKAGE_VERSION "\${PROJECT_VERSION}")
set(CPACK_PACKAGE_RELEASE "1")
set(CPACK_PACKAGE_CONTACT "SubOfTheDarkness <204970490+SubOfTheDarkness@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Pixel-art crosshair editor and overlay manager")
set(CPACK_PACKAGE_VENDOR "SubOfTheDarkness")
set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6, libqt6widgets6 (>= 6.0), libx11-6, libxext6, libxpm4")
set(CPACK_STRIP_FILES TRUE)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_ALL app)
include(CPack)
