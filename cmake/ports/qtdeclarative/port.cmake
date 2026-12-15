include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

if(qt_cross)
  include("${CMAKE_CURRENT_LIST_DIR}/../qt-host.cmake")
endif()

find_port(qtbase)
find_port(qtshadertools)

set(qt_roots "${qtbase_PREFIX}" "${qtshadertools_PREFIX}")

declare_port(
  "github:qt/qtdeclarative@${qt_version}"
  qtdeclarative
  IMMEDIATE
  # Its only submodule is a test suite with paths too long for Windows.
  SUBMODULES OFF
  ARGS
    ${qt_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_PREFIX}"
    "-DQT_ADDITIONAL_PACKAGES_PREFIX_PATH=${qtshadertools_PREFIX}"

    # A target platform can limit the search for packages to its own roots.
    "-DCMAKE_FIND_ROOT_PATH=${qt_roots}"
)
