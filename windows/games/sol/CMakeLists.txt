cmake_minimum_required(VERSION 3.14)

project(
    wintc-solitaire
    VERSION 1.0
    DESCRIPTION "Windows Total Conversion 'Solitaire' application."
    LANGUAGES C
)

set(PROJECT_ANYARCH    false)
set(PROJECT_FREESTATUS true)
set(PROJECT_MAINTAINER "Rory Fewell <roryf@oddmatics.uk>")

set(PROJECT_ROOT ${CMAKE_CURRENT_LIST_DIR})

include(GNUInstallDirs)

include(../../../packaging/cmake-inc/common/CMakeLists.txt)
include(../../../packaging/cmake-inc/linking/CMakeLists.txt)
include(../../../packaging/cmake-inc/packaging/CMakeLists.txt)
include(../../../packaging/cmake-inc/resources/CMakeLists.txt)

wintc_resolve_library(glib-2.0     GLIB         PRIVATE)
wintc_resolve_library(gtk+-3.0     GTK3         PRIVATE)
wintc_resolve_library(wintc-comgtk WINTC_COMGTK PRIVATE)
wintc_resolve_library(wintc-cards  WINTC_CARDS  PRIVATE)

wintc_compile_resources()

add_executable(
    wintc-solitaire
    src/application.c
    src/application.h
    src/felt.c
    src/felt.h
    src/game.c
    src/game.h
    src/main.c
    src/resources.c
    src/window.c
    src/window.h
)

set_target_properties(
    wintc-solitaire
    PROPERTIES
    OUTPUT_NAME sol
)

target_compile_options(
    wintc-solitaire
    PRIVATE ${WINTC_COMPILE_OPTIONS}
)

target_include_directories(
    wintc-solitaire
    SYSTEM
    PRIVATE ${GLIB_INCLUDE_DIRS}
    PRIVATE ${GTK3_INCLUDE_DIRS}
    PRIVATE ${WINTC_COMGTK_INCLUDE_DIRS}
    PRIVATE ${WINTC_CARDS_INCLUDE_DIRS}
)

target_link_directories(
    wintc-solitaire
    PRIVATE ${GLIB_LIBRARY_DIRS}
    PRIVATE ${GTK3_LIBRARY_DIRS}
    PRIVATE ${WINTC_COMGTK_LIBRARY_DIRS}
    PRIVATE ${WINTC_CARDS_LIBRARY_DIRS}
)

target_link_libraries(
    wintc-solitaire
    PRIVATE ${GLIB_LIBRARIES}
    PRIVATE ${GTK3_LIBRARIES}
    PRIVATE ${WINTC_COMGTK_LIBRARIES}
    PRIVATE ${WINTC_CARDS_LIBRARIES}
)

# Installation
#
wintc_configure_and_install_packaging()
wintc_install_icons_into_package()

install(
    FILES uk.co.oddmatics.wintc.sol.desktop
    DESTINATION share/applications
)
install(
    TARGETS wintc-solitaire
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
