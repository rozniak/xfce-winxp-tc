cmake_minimum_required(VERSION 3.14)

project(
    libwintc-cards
    VERSION 1.0
    DESCRIPTION "Windows Total Conversion Windows cardplaying library."
    LANGUAGES C
)

set(PROJECT_ANYARCH    false)
set(PROJECT_FREESTATUS false)
set(PROJECT_MAINTAINER "Rory Fewell <roryf@oddmatics.uk>")

set(PROJECT_ROOT ${CMAKE_CURRENT_LIST_DIR})

include(GNUInstallDirs)

include(../../packaging/cmake-inc/common/CMakeLists.txt)
include(../../packaging/cmake-inc/libraries/CMakeLists.txt)
include(../../packaging/cmake-inc/linking/CMakeLists.txt)
include(../../packaging/cmake-inc/packaging/CMakeLists.txt)
include(../../packaging/cmake-inc/resources/CMakeLists.txt)

wintc_resolve_library(gdk-pixbuf-2.0 GDK_PIXBUF   PUBLIC)
wintc_resolve_library(glib-2.0       GLIB         PUBLIC)
wintc_resolve_library(gtk+-3.0       GTK3         PUBLIC)
wintc_resolve_library(wintc-comgtk   WINTC_COMGTK PRIVATE)

wintc_compile_resources()

add_library(
    libwintc-cards
    public/cards.h
    src/cards.c
    src/resources.c
)

set_target_properties(
    libwintc-cards
    PROPERTIES
    SOVERSION 1
    VERSION ${PROJECT_VERSION}
)

target_compile_options(
    libwintc-cards
    PRIVATE ${WINTC_COMPILE_OPTIONS}
)

target_include_directories(
    libwintc-cards
    SYSTEM
    BEFORE
    PUBLIC  ${GDK_PIXBUF_INCLUDE_DIRS}
    PUBLIC  ${GLIB_INCLUDE_DIRS}
    PUBLIC  ${GTK3_INCLUDE_DIRS}
    PRIVATE ${WINTC_COMGTK_INCLUDE_DIRS}
)

target_link_directories(
    libwintc-cards
    PUBLIC  ${GDK_PIXBUF_LIBRARY_DIRS}
    PUBLIC  ${GLIB_LIBRARY_DIRS}
    PUBLIC  ${GTK3_LIBRARY_DIRS}
    PRIVATE ${WINTC_COMGTK_LIBRARY_DIRS}
)

target_link_libraries(
    libwintc-cards
    PUBLIC  ${GDK_PIXBUF_LIBRARIES}
    PUBLIC  ${GLIB_LIBRARIES}
    PUBLIC  ${GTK3_LIBRARIES}
    PRIVATE ${WINTC_COMGTK_LIBRARIES}
)

# Installation
#
wintc_configure_and_install_packaging()
wintc_add_pkgconfig_install()
wintc_install_public_headers()

install(
    TARGETS libwintc-cards
    LIBRARY DESTINATION ${LIB_DIR}
)
