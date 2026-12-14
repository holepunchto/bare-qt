include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

find_port(qtbase-host)

declare_port(
  "github:qt/qtshadertools@${qt_version}"
  qtshadertools_host
  IMMEDIATE
  HOST
  ARGS
    ${qt_host_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_host_PREFIX}"
)
