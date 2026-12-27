foreach(required_variable IN ITEMS REPO_ROOT TEST_BINARY_DIR)
    if(NOT DEFINED ${required_variable})
        message(FATAL_ERROR "Fehlende Testvariable: ${required_variable}")
    endif()
endforeach()

set(probe_dir "${TEST_BINARY_DIR}/connector-probe")
file(REMOVE_RECURSE "${probe_dir}")
file(MAKE_DIRECTORY
    "${probe_dir}/root/include"
    "${probe_dir}/root/lib"
    "${probe_dir}/root/bin"
    "${probe_dir}/project"
)
file(WRITE "${probe_dir}/root/include/mysql.h" "")

if(WIN32)
    set(library_filename "libmariadb.lib")
else()
    set(library_filename "libmariadb.a")
endif()
file(WRITE "${probe_dir}/root/lib/${library_filename}" "")
file(WRITE "${probe_dir}/root/bin/libmariadb.dll" "")

file(WRITE "${probe_dir}/project/CMakeLists.txt" [=[cmake_minimum_required(VERSION 3.21)
project(ConnectorProbe NONE)
set(CMAKE_DISABLE_FIND_PACKAGE_PkgConfig TRUE)
list(APPEND CMAKE_MODULE_PATH "${REPO_ROOT}/cmake")
find_package(MariaDBConnector REQUIRED)
get_target_property(connector_location MariaDBConnector::Client IMPORTED_LOCATION)
get_target_property(connector_includes MariaDBConnector::Client INTERFACE_INCLUDE_DIRECTORIES)
if(NOT connector_location)
    message(FATAL_ERROR "Connector-Bibliothek fehlt im importierten Target")
endif()
if(NOT connector_includes)
    message(FATAL_ERROR "Connector-Include-Pfad fehlt im importierten Target")
endif()
if(NOT MariaDBConnector_RUNTIME_DLL)
    message(FATAL_ERROR "Connector-DLL wurde nicht gefunden")
endif()
]=])

execute_process(
    COMMAND "${CMAKE_COMMAND}"
        -S "${probe_dir}/project"
        -B "${probe_dir}/build"
        "-DREPO_ROOT:PATH=${REPO_ROOT}"
        "-DMariaDBConnector_ROOT:PATH=${probe_dir}/root"
    RESULT_VARIABLE probe_result
    OUTPUT_VARIABLE probe_output
    ERROR_VARIABLE probe_error
)
if(NOT probe_result EQUAL 0)
    message(FATAL_ERROR "Connector-Probe fehlgeschlagen:\n${probe_output}\n${probe_error}")
endif()
message(STATUS "MariaDB-Connector-CMake-Test erfolgreich")
