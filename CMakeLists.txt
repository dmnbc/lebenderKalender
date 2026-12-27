cmake_minimum_required(VERSION 3.21)

project(LebenderKalender VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MARIADB REQUIRED IMPORTED_TARGET libmariadb)

include(CTest)

function(lk_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_executable(lebender-kalender
    src/main.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
)
target_include_directories(lebender-kalender PRIVATE src)
target_compile_definitions(lebender-kalender PRIVATE PROJECT_VERSION="${PROJECT_VERSION}")
target_link_libraries(lebender-kalender PRIVATE Qt6::Widgets PkgConfig::MARIADB)
lk_enable_warnings(lebender-kalender)

if(BUILD_TESTING)
    add_executable(test_smoke tests/test_smoke/tst_smoke.cpp src/ui/mainwindow.cpp src/ui/mainwindow.h)
    target_include_directories(test_smoke PRIVATE src)
    target_link_libraries(test_smoke PRIVATE Qt6::Widgets Qt6::Test PkgConfig::MARIADB)
    lk_enable_warnings(test_smoke)
    add_test(NAME smoke COMMAND test_smoke)
    set_tests_properties(smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

install(TARGETS lebender-kalender RUNTIME DESTINATION bin)
