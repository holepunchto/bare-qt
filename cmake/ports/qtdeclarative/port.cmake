include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

find_port(qtbase)
find_port(qtshadertools)

declare_port(
  "github:qt/qtdeclarative@${qt_version}"
  qtdeclarative
  IMMEDIATE
  DEPENDS ${qtbase} ${qtshadertools}
  ARGS
    ${qt_args}

    "-DCMAKE_PREFIX_PATH=${qtbase_PREFIX}"
    "-DQT_ADDITIONAL_PACKAGES_PREFIX_PATH=${qtshadertools_PREFIX}"
)
