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

# Bare links its own C++ library in place of the one of the platform, which Qt
# is built against and so is linked as well.
if(APPLE)
  set(qt_cxx_library c++)
elseif(ANDROID)
  set(qt_cxx_library c++_shared)
elseif(LINUX)
  set(qt_cxx_library stdc++)
else()
  set(qt_cxx_library)
endif()

# On iOS, Qt starts UIKit before it calls main(), from an entry point of its own.
if(IOS)
  set(qt_entry_point Qt6::EntryPointPrivate)
else()
  set(qt_entry_point)
endif()

# Where bare-build puts the libraries of an app, relative to its executable.
if(IOS)
  set(rpath Frameworks)
elseif(APPLE)
  set(rpath ../Frameworks)
elseif(LINUX)
  set(rpath ../lib)
else()
  set(rpath)
endif()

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
    ${qt_cxx_library}
    ${qt_entry_point}
  EXPORTS
    ${qt_exports}
  RPATH ${rpath}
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
