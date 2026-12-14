set(qt_version 6.12.1)

set(qt_args
  -DBUILD_SHARED_LIBS=OFF
  -DQT_BUILD_EXAMPLES=OFF
  -DQT_BUILD_TESTS=OFF
  -DQT_BUILD_BENCHMARKS=OFF
  -DQT_GENERATE_SBOM=OFF
  -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew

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
else()
  message(FATAL_ERROR "Cross compiling Qt is not supported yet")
endif()
