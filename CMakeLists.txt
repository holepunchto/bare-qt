cmake_minimum_required(VERSION 4.0)

find_package(cmake-bare REQUIRED PATHS node_modules/cmake-bare)
find_package(cmake-fetch REQUIRED PATHS node_modules/cmake-fetch)
find_package(cmake-ports REQUIRED PATHS node_modules/cmake-ports)
find_package(cmake-prelude REQUIRED PATHS node_modules/cmake-prelude)

project(bare_qt C CXX)

fetch_package("github:holepunchto/bare@1.40.0")
fetch_package("github:holepunchto/libpath#a68d099")

find_port(qtbase)
find_port(qtdeclarative)

set(QT_ADDITIONAL_PACKAGES_PREFIX_PATH "${qtshadertools_PREFIX}" "${qtdeclarative_PREFIX}")

find_package(
  Qt6 6.12
  REQUIRED
  COMPONENTS Core Gui Qml Quick
  CONFIG
  PATHS "${qtbase_PREFIX}"
  NO_DEFAULT_PATH
)

set(qt_libraries Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)

bare_target(target)

add_bare_module(
  bare_qt
  NAME bare-qt-${target}
  SOURCES
    binding.cc
  LINK
    $<COMPILE_ONLY:Qt6::Quick>
)

add_subdirectory(lib/runtime)
