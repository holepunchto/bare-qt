find_port(qtbase-host)
find_port(qtshadertools-host)
find_port(qtdeclarative-host)

set(qt_host_prefixes "${qtshadertools_host_PREFIX}" "${qtdeclarative_host_PREFIX}")

# Kept as one argument when qt_args is expanded.
string(REPLACE ";" "\;" qt_host_prefixes "${qt_host_prefixes}")

list(APPEND qt_args
  "-DQT_HOST_PATH=${qtbase_host_PREFIX}"
  "-DQT_ADDITIONAL_HOST_PACKAGES_PREFIX_PATH=${qt_host_prefixes}"
)
