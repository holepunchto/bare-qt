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
function(qt_toolchain result kind toolchain)
  cmake_path(GET toolchain FILENAME name)

  set(path "${CMAKE_BINARY_DIR}/_qt/${kind}-${name}")

  if(kind STREQUAL "host" OR NOT qt_cross)
    set(native ON)
  else()
    set(native OFF)
  endif()

  # Qt for the target is built against the C++ library of Bare, which the
  # runtime links already.
  if(kind STREQUAL "host")
    set(cxx_flags)
    set(cxx_link_flags)
  else()
    find_package(c++ REQUIRED CONFIG)

    get_target_property(cxx_include c++::headers INTERFACE_INCLUDE_DIRECTORIES)
    get_target_property(cxx_library c++::static IMPORTED_LOCATION)

    set(cxx_flags "-nostdinc++ \"-I${cxx_include}\"")
    set(cxx_link_flags "\"${cxx_library}\"")

    # An MSVC target is linked by the linker itself, which takes no C++ library
    # of its own.
    if(NOT WIN32)
      string(APPEND cxx_link_flags " -nostdlib++")
    endif()
  endif()

  configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/qt-toolchain.cmake.in" "${path}" @ONLY)

  set(${result} "${path}" PARENT_SCOPE)
endfunction()

if(CMAKE_SYSTEM_NAME STREQUAL CMAKE_HOST_SYSTEM_NAME AND CMAKE_SYSTEM_PROCESSOR STREQUAL CMAKE_HOST_SYSTEM_PROCESSOR)
  set(qt_cross OFF)
else()
  set(qt_cross ON)
endif()

qt_toolchain(qt_host_toolchain host "${CMAKE_HOST_TOOLCHAIN_FILE}")
qt_toolchain(qt_toolchain target "${CMAKE_TOOLCHAIN_FILE}")

# The build of Qt for the host only provides the tools that a cross build of Qt
# runs, which don't need its platform plugins.
set(qt_host_args
  ${qt_common_args}
  "-DCMAKE_TOOLCHAIN_FILE=${qt_host_toolchain}"
)

set(qt_args
  ${qt_common_args}

  # The runtime exports Qt for the addon to resolve, and a static build would
  # otherwise hide every symbol of it.
  -DFEATURE_reduce_exports=OFF

  "-DCMAKE_TOOLCHAIN_FILE=${qt_toolchain}"
)
