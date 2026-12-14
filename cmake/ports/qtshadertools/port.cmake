include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

find_port(qtbase)

declare_port(
  "github:qt/qtshadertools@${qt_version}"
  qtshadertools
  IMMEDIATE
  DEPENDS ${qtbase}
  ARGS
    ${qt_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_PREFIX}"
)
