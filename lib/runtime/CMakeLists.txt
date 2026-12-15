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

add_executable_target(
  bare_runtime
  SOURCES
    runtime.cc
    ../../binding.cc
  LINK
    $<LINK_LIBRARY:WHOLE_ARCHIVE,bare::static>
    bare::exports
    rlimit::static
    path::static
    ${qt_libraries}
    ${qt_cxx_library}
    ${qt_entry_point}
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

bare_module_target("${PROJECT_SOURCE_DIR}" module NAME name VERSION version HASH hash)

# The addon is linked into the runtime, where it registers itself before main()
# is called, which spares the runtime from exporting Qt to it.
target_compile_definitions(
  bare_runtime_executable
  PRIVATE
    BARE_MODULE_NAME="${name}@${version}"
    BARE_MODULE_REGISTER_CONSTRUCTOR
    BARE_MODULE_CONSTRUCTOR_VERSION=${hash}
)

# The QML import scanner reads every QML file in the directory of the target,
# which is why the runtime is declared in a directory of its own.
qt_import_qml_plugins(bare_runtime_executable)
