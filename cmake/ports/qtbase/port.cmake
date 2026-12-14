include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

# Qt finds the X11 and Wayland libraries through pkg-config, and elsewhere it
# would only find libraries from outside the build, such as those of Homebrew.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(qtbase_pkg_config ON)
else()
  set(qtbase_pkg_config OFF)
endif()

declare_port(
  "github:qt/qtbase@${qt_version}"
  qtbase
  IMMEDIATE
  ARGS
    ${qt_args}

    -DFEATURE_widgets=OFF
    -DFEATURE_sql=OFF
    -DFEATURE_printsupport=OFF
    -DFEATURE_testlib=OFF
    -DFEATURE_network=OFF
    -DFEATURE_dbus=OFF
    -DFEATURE_pkg_config=${qtbase_pkg_config}
    -DFEATURE_icu=OFF
    -DFEATURE_glib=OFF
    -DFEATURE_openssl=OFF
    -DFEATURE_zstd=OFF

    -DFEATURE_system_pcre2=OFF
    -DFEATURE_system_harfbuzz=OFF
    -DFEATURE_system_freetype=OFF
    -DFEATURE_system_png=OFF
    -DFEATURE_system_jpeg=OFF
    -DFEATURE_system_doubleconversion=OFF
    -DFEATURE_system_libb2=OFF
)
