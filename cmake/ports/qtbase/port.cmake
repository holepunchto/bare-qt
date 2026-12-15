include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

if(qt_cross)
  include("${CMAKE_CURRENT_LIST_DIR}/../qt-host.cmake")
endif()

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
  # Qt links the builtins of clang-cl by a name that the LLVM of the toolchain
  # doesn't use, and the toolchain already links them.
  PATCHES
    clang-builtins.patch
  ARGS
    ${qt_args}
    ${qtbase_features}

    -DFEATURE_pkg_config=${qtbase_pkg_config}
)
