find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_MARIADB QUIET libmariadb)
endif()

set(MariaDBConnector_ROOT "" CACHE PATH "MariaDB-Connector/C-Installationsverzeichnis")

find_path(MariaDBConnector_INCLUDE_DIR
    NAMES mysql.h
    HINTS
        ${PC_MARIADB_INCLUDE_DIRS}
        ${MariaDBConnector_ROOT}
        $ENV{MariaDBConnector_ROOT}
        $ENV{MARIADB_ROOT}
        $ENV{XAMPP_ROOT}
    PATHS
        "C:/Program Files/MariaDB/MariaDB Connector C"
        "C:/Program Files/MariaDB/MariaDB Connector C 64-bit"
        "C:/xampp/mysql"
    PATH_SUFFIXES
        include
        include/mariadb
        mariadb/include
)

find_library(MariaDBConnector_LIBRARY
    NAMES mariadb libmariadb mariadbclient libmariadbclient libmariadb.dll
    HINTS
        ${PC_MARIADB_LIBRARY_DIRS}
        ${MariaDBConnector_ROOT}
        $ENV{MariaDBConnector_ROOT}
        $ENV{MARIADB_ROOT}
        $ENV{XAMPP_ROOT}
    PATHS
        "C:/Program Files/MariaDB/MariaDB Connector C"
        "C:/Program Files/MariaDB/MariaDB Connector C 64-bit"
        "C:/xampp/mysql"
    PATH_SUFFIXES
        lib
        lib64
        lib/mariadb
        bin
)

find_file(MariaDBConnector_RUNTIME_DLL
    NAMES libmariadb.dll mariadb.dll libmariadbclient.dll
    HINTS
        ${MariaDBConnector_ROOT}
        $ENV{MariaDBConnector_ROOT}
        $ENV{MARIADB_ROOT}
        $ENV{XAMPP_ROOT}
    PATHS
        "C:/Program Files/MariaDB/MariaDB Connector C"
        "C:/Program Files/MariaDB/MariaDB Connector C 64-bit"
        "C:/xampp/mysql"
    PATH_SUFFIXES
        bin
        lib
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(MariaDBConnector
    REQUIRED_VARS MariaDBConnector_LIBRARY MariaDBConnector_INCLUDE_DIR
    FAIL_MESSAGE "MariaDB Connector/C wurde nicht gefunden. Setzen Sie MariaDBConnector_ROOT oder die Cache-Variablen MariaDBConnector_INCLUDE_DIR und MariaDBConnector_LIBRARY auf die Pfade Ihres Connector/C-SDK. XAMPP allein enthält nicht zwingend die Entwicklungsdateien."
)

if(MariaDBConnector_FOUND AND NOT TARGET MariaDBConnector::Client)
    add_library(MariaDBConnector::Client UNKNOWN IMPORTED)
    set_target_properties(MariaDBConnector::Client PROPERTIES
        IMPORTED_LOCATION "${MariaDBConnector_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${MariaDBConnector_INCLUDE_DIR}"
    )
endif()
