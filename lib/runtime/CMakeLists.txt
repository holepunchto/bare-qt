# Every symbol of Qt is exported, as the addon resolves Qt from the runtime.
set(qt_exports
  _ZN?Q*
  _ZN??Q*
  _ZNK?Q*
  _ZNK??Q*
  _ZTV?Q*
  _ZTV??Q*
  _ZTI?Q*
  _ZTI??Q*
  _ZTS?Q*
  _ZTS??Q*
  _Z?q*
  _Z??q*
  _Zls*Q*
  _Zrs*Q*
)

list(TRANSFORM qt_libraries REPLACE "(.+)" "$<LINK_LIBRARY:WHOLE_ARCHIVE,\\1>" OUTPUT_VARIABLE qt_archives)

add_executable_target(
  bare_runtime
  SOURCES
    runtime.cc
  LINK
    $<LINK_LIBRARY:WHOLE_ARCHIVE,bare::static>
    bare::exports
    rlimit::static
    path::static
    ${qt_archives}
    c++
  EXPORTS
    ${qt_exports}
  RPATH ../Frameworks
  DESTINATION ${target}
  OUTPUT_DIRECTORY bin
  EXPORT OFF
)

set_target_properties(
  bare_runtime_executable
  PROPERTIES
  OUTPUT_NAME bare
)

# The QML import scanner reads every QML file in the directory of the target,
# which is why the runtime is declared in a directory of its own.
qt_import_qml_plugins(bare_runtime_executable)
