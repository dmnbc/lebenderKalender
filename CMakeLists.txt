cmake_minimum_required(VERSION 3.21)

project(LebenderKalender VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
find_package(MariaDBConnector REQUIRED)

include(CTest)

function(lk_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(lk_core
    src/core/lifecycle.cpp
    src/core/lifecycle.h
    src/core/timekeeping.cpp
    src/core/timekeeping.h
    src/core/types.cpp
    src/core/types.h
    src/ics/ics_export.cpp
    src/ics/ics_export.h
    src/logging/log_export.cpp
    src/logging/log_export.h
    src/monitor/delay.cpp
    src/monitor/delay.h
    src/planning/candidates.cpp
    src/planning/candidates.h
    src/planning/engine.cpp
    src/planning/engine.h
    src/planning/schedule.cpp
    src/planning/schedule.h
)
target_include_directories(lk_core PUBLIC src)
target_link_libraries(lk_core PUBLIC Qt6::Core)
lk_enable_warnings(lk_core)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/db/schema.sql" SCHEMA_SQL)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(src/storage/schema_sql.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/schema_sql.h" @ONLY)

add_library(lk_storage
    src/storage/calendar_store.cpp
    src/storage/calendar_store.h
    src/storage/config.cpp
    src/storage/config.h
    src/storage/database.cpp
    src/storage/database.h
    src/storage/log_store.cpp
    src/storage/log_store.h
    src/storage/mapper.cpp
    src/storage/mapper.h
    src/storage/monitor_service.cpp
    src/storage/monitor_service.h
    src/storage/project_store.cpp
    src/storage/project_store.h
    src/storage/storage.cpp
    src/storage/storage.h
    src/storage/time_store.cpp
    src/storage/time_store.h
    "${CMAKE_CURRENT_BINARY_DIR}/generated/schema_sql.h"
)
target_include_directories(lk_storage PUBLIC src PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(lk_storage PUBLIC lk_core Qt6::Core MariaDBConnector::Client)
lk_enable_warnings(lk_storage)

add_library(lk_ui
    src/ui/calendar_view_widget.cpp
    src/ui/calendar_view_widget.h
    src/ui/dialogs.cpp
    src/ui/dialogs.h
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
)
target_include_directories(lk_ui PUBLIC src)
target_link_libraries(lk_ui PUBLIC lk_storage Qt6::Widgets)
lk_enable_warnings(lk_ui)

add_executable(lebender-kalender
    src/main.cpp
)
target_compile_definitions(lebender-kalender PRIVATE PROJECT_VERSION="${PROJECT_VERSION}")
target_link_libraries(lebender-kalender PRIVATE lk_ui)
lk_enable_warnings(lebender-kalender)

if(BUILD_TESTING)
    add_executable(test_smoke tests/test_smoke/tst_smoke.cpp)
    target_link_libraries(test_smoke PRIVATE lk_ui Qt6::Test MariaDBConnector::Client)
    lk_enable_warnings(test_smoke)
    add_test(NAME smoke COMMAND test_smoke)
    set_tests_properties(smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_dialogs tests/test_ui/tst_dialogs.cpp)
    target_link_libraries(test_dialogs PRIVATE lk_ui Qt6::Test)
    lk_enable_warnings(test_dialogs)
    add_test(NAME ui_dialogs COMMAND test_dialogs)
    set_tests_properties(ui_dialogs PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_mainwindow tests/test_ui/tst_mainwindow.cpp)
    target_link_libraries(test_mainwindow PRIVATE lk_ui Qt6::Test)
    lk_enable_warnings(test_mainwindow)
    add_test(NAME ui_mainwindow COMMAND test_mainwindow)
    set_tests_properties(ui_mainwindow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_candidates tests/test_planning/tst_candidates.cpp)
    target_link_libraries(test_candidates PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_candidates)
    add_test(NAME planning_candidates COMMAND test_candidates)

    add_executable(test_planning tests/test_planning/tst_engine.cpp)
    target_link_libraries(test_planning PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_planning)
    add_test(NAME planning_engine COMMAND test_planning)

    add_executable(test_schedule tests/test_planning/tst_schedule.cpp)
    target_link_libraries(test_schedule PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_schedule)
    add_test(NAME planning_schedule COMMAND test_schedule)

    add_executable(test_timekeeping tests/test_planning/tst_timekeeping.cpp)
    target_link_libraries(test_timekeeping PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_timekeeping)
    add_test(NAME timekeeping_core COMMAND test_timekeeping)

    add_executable(test_lifecycle tests/test_planning/tst_lifecycle.cpp)
    target_link_libraries(test_lifecycle PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_lifecycle)
    add_test(NAME core_lifecycle COMMAND test_lifecycle)

    add_executable(test_ics tests/test_ics/tst_ics.cpp)
    target_link_libraries(test_ics PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_ics)
    add_test(NAME ics_export COMMAND test_ics)

    add_executable(test_delay tests/test_monitor/tst_delay.cpp)
    target_link_libraries(test_delay PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_delay)
    add_test(NAME monitor_delay COMMAND test_delay)

    add_executable(test_log_export tests/test_logging/tst_log_export.cpp)
    target_link_libraries(test_log_export PRIVATE lk_core Qt6::Test)
    lk_enable_warnings(test_log_export)
    add_test(NAME logging_export COMMAND test_log_export)

    add_executable(test_config tests/test_storage/tst_config.cpp)
    target_link_libraries(test_config PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_config)
    add_test(NAME storage_config COMMAND test_config)

    add_executable(test_storage tests/test_storage/tst_storage.cpp)
    target_link_libraries(test_storage PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_storage)
    add_test(NAME storage_mariadb COMMAND test_storage)

    add_executable(test_time_store tests/test_storage/tst_time_store.cpp)
    target_link_libraries(test_time_store PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_time_store)
    add_test(NAME storage_timekeeping COMMAND test_time_store)

    add_executable(test_calendar_store tests/test_storage/tst_calendar_store.cpp)
    target_link_libraries(test_calendar_store PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_calendar_store)
    add_test(NAME storage_calendar COMMAND test_calendar_store)

    add_executable(test_project_store tests/test_storage/tst_project_store.cpp)
    target_link_libraries(test_project_store PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_project_store)
    add_test(NAME storage_projects COMMAND test_project_store)

    add_executable(test_monitor_service tests/test_storage/tst_monitor_service.cpp)
    target_link_libraries(test_monitor_service PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_monitor_service)
    add_test(NAME storage_monitor COMMAND test_monitor_service)

    add_executable(test_log_store tests/test_storage/tst_log_store.cpp)
    target_link_libraries(test_log_store PRIVATE lk_storage Qt6::Test)
    lk_enable_warnings(test_log_store)
    add_test(NAME storage_logging COMMAND test_log_store)

    add_test(NAME packaging_config
        COMMAND "${CMAKE_COMMAND}" "-DREPO_ROOT:PATH=${CMAKE_CURRENT_SOURCE_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/packaging/test_packaging.cmake")

    add_test(NAME cmake_connector
        COMMAND "${CMAKE_COMMAND}"
                "-DREPO_ROOT:PATH=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DTEST_BINARY_DIR:PATH=${CMAKE_CURRENT_BINARY_DIR}/connector-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cmake/test_find_mariadb_connector.cmake")
endif()

set(WINDEPLOYQT_EXECUTABLE "" CACHE FILEPATH "Pfad zu windeployqt.exe")
set(QTIFW_BINARYCREATOR_EXECUTABLE "" CACHE FILEPATH "Pfad zu binarycreator.exe")
set(MARIADB_RUNTIME_DLL "${MariaDBConnector_RUNTIME_DLL}" CACHE FILEPATH "Pfad zur MariaDB-Connector/C-DLL")

if(WIN32)
    find_program(POWERSHELL_EXECUTABLE NAMES pwsh powershell)
    if(POWERSHELL_EXECUTABLE)
        add_custom_target(windows-installer
            COMMAND "${POWERSHELL_EXECUTABLE}" -NoProfile -File
                    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/build-installer.ps1"
                    -BuildDir "${CMAKE_BINARY_DIR}"
                    -Windeployqt "${WINDEPLOYQT_EXECUTABLE}"
                    -Binarycreator "${QTIFW_BINARYCREATOR_EXECUTABLE}"
                    -MariaDbDll "${MARIADB_RUNTIME_DLL}"
                    -Configuration "$<CONFIG>"
            USES_TERMINAL
            VERBATIM
            COMMENT "Erstellt den Windows-Installer mit Qt Installer Framework"
        )
    endif()
endif()

if(WIN32 AND MariaDBConnector_RUNTIME_DLL)
    get_property(lk_build_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(lk_target IN LISTS lk_build_targets)
        get_target_property(lk_target_type "${lk_target}" TYPE)
        if(lk_target_type STREQUAL "EXECUTABLE")
            add_custom_command(TARGET "${lk_target}" POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${MariaDBConnector_RUNTIME_DLL}" "$<TARGET_FILE_DIR:${lk_target}>"
                VERBATIM
            )
        endif()
    endforeach()
endif()

install(TARGETS lebender-kalender RUNTIME DESTINATION bin)
install(FILES config/beispiel.ini DESTINATION share/lebender-kalender)
install(FILES db/schema.sql DESTINATION share/lebender-kalender)
