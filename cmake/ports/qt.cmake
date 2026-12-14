set(qt_version 6.12.1)

set(qt_common_args
  -DBUILD_SHARED_LIBS=OFF
  -DQT_BUILD_EXAMPLES=OFF
  -DQT_BUILD_TESTS=OFF
  -DQT_BUILD_BENCHMARKS=OFF
  -DQT_GENERATE_SBOM=OFF
  -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew
)

set(qtbase_features
  -DFEATURE_widgets=OFF
  -DFEATURE_sql=OFF
  -DFEATURE_printsupport=OFF
  -DFEATURE_testlib=OFF
  -DFEATURE_network=OFF
  -DFEATURE_dbus=OFF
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

# The build of Qt for the host only provides the tools that a cross build of Qt
# runs, which don't need its platform plugins.
set(qt_host_args
  ${qt_common_args}
)

set(qt_args
  ${qt_common_args}

  # The runtime exports Qt for the addon to resolve, and a static build would
  # otherwise hide every symbol of it.
  -DFEATURE_reduce_exports=OFF
)

if(APPLE AND NOT IOS)
  list(APPEND qt_args -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4)
endif()

# Qt takes a toolchain file to mean cross compiling, which needs a build of Qt
# for the host to provide its tools, so a build for the host goes without one.
if(CMAKE_SYSTEM_NAME STREQUAL CMAKE_HOST_SYSTEM_NAME AND CMAKE_SYSTEM_PROCESSOR STREQUAL CMAKE_HOST_SYSTEM_PROCESSOR)
  list(APPEND qt_args -UCMAKE_TOOLCHAIN_FILE)

  set(qt_cross OFF)
else()
  set(qt_cross ON)
endif()
