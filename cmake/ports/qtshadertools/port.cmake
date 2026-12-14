include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

if(qt_cross)
  include("${CMAKE_CURRENT_LIST_DIR}/../qt-host.cmake")
endif()

find_port(qtbase)

declare_port(
  "github:qt/qtshadertools@${qt_version}"
  qtshadertools
  IMMEDIATE
  ARGS
    ${qt_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_PREFIX}"

    # A target platform can limit the search for packages to its own roots.
    "-DCMAKE_FIND_ROOT_PATH=${qtbase_PREFIX}"
)
