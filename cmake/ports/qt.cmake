set(qt_version 6.12.1)

set(qt_common_args
  -DBUILD_SHARED_LIBS=OFF
  -DQT_BUILD_EXAMPLES=OFF
  -DQT_BUILD_TESTS=OFF
  -DQT_BUILD_BENCHMARKS=OFF
  -DQT_BUILD_DOCS=OFF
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

  # The Windows deployment tool needs the network module.
  -DFEATURE_windeployqt=OFF

  -DFEATURE_system_pcre2=OFF
  -DFEATURE_system_harfbuzz=OFF
  -DFEATURE_system_freetype=OFF
  -DFEATURE_system_png=OFF
  -DFEATURE_system_jpeg=OFF
  -DFEATURE_system_doubleconversion=OFF
  -DFEATURE_system_libb2=OFF
)

# Qt takes a toolchain file that names a system to mean cross compiling, which
# needs a build of Qt for the host to provide its tools. A build that the host
# can run therefore takes the same toolchain without the name of its system.
function(qt_native_toolchain result toolchain)
  cmake_path(GET toolchain FILENAME name)

  set(path "${CMAKE_BINARY_DIR}/_qt/native-${name}")

  file(CONFIGURE
    OUTPUT "${path}"
    CONTENT "include([==[@toolchain@]==])\n\nunset(CMAKE_SYSTEM_NAME)\nunset(CMAKE_SYSTEM_PROCESSOR)\n"
    @ONLY
  )

  set(${result} "${path}" PARENT_SCOPE)
endfunction()

qt_native_toolchain(qt_host_toolchain "${CMAKE_HOST_TOOLCHAIN_FILE}")

# The build of Qt for the host only provides the tools that a cross build of Qt
# runs, which don't need its platform plugins.
set(qt_host_args
  ${qt_common_args}
  "-DCMAKE_TOOLCHAIN_FILE=${qt_host_toolchain}"
)

set(qt_args ${qt_common_args})

# Qt for Android builds its Java classes against the Android SDK, and lets
# Gradle download what that build needs only when asked to.
if(ANDROID)
  list(APPEND qt_args "-DANDROID_SDK_ROOT=${ANDROID_HOME}" -DQT_ALLOW_DOWNLOAD=ON)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL CMAKE_HOST_SYSTEM_NAME AND CMAKE_SYSTEM_PROCESSOR STREQUAL CMAKE_HOST_SYSTEM_PROCESSOR)
  qt_native_toolchain(qt_toolchain "${CMAKE_TOOLCHAIN_FILE}")

  list(APPEND qt_args "-DCMAKE_TOOLCHAIN_FILE=${qt_toolchain}")

  set(qt_cross OFF)
else()
  set(qt_cross ON)
endif()
