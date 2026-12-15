include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

find_port(qtbase-host)
find_port(qtshadertools-host)

declare_port(
  "github:qt/qtdeclarative@${qt_version}"
  qtdeclarative_host
  IMMEDIATE
  HOST
  # Its only submodule is a test suite with paths too long for Windows.
  SUBMODULES OFF
  ARGS
    ${qt_host_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_host_PREFIX}"
    "-DQT_ADDITIONAL_PACKAGES_PREFIX_PATH=${qtshadertools_host_PREFIX}"
)
