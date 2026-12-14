include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../qt.cmake")

declare_port(
  "github:qt/qtbase@${qt_version}"
  qtbase_host
  IMMEDIATE
  HOST
  ARGS
    ${qt_host_args}
    ${qtbase_features}

    -DFEATURE_pkg_config=OFF
)
