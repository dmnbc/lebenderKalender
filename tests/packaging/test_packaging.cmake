foreach(relative_path
    packaging/qtifw/config/config.xml
    packaging/qtifw/packages/org.lebenderkalender.app/meta/package.xml
    packaging/qtifw/packages/org.lebenderkalender.app/meta/installscript.qs
    packaging/windows/build-installer.ps1
)
    if(NOT EXISTS "${REPO_ROOT}/${relative_path}")
        message(FATAL_ERROR "Paketdatei fehlt: ${relative_path}")
    endif()
endforeach()

file(READ "${REPO_ROOT}/packaging/qtifw/config/config.xml" CONFIG_XML)
file(READ "${REPO_ROOT}/packaging/qtifw/packages/org.lebenderkalender.app/meta/package.xml" PACKAGE_XML)
file(READ "${REPO_ROOT}/packaging/qtifw/packages/org.lebenderkalender.app/meta/installscript.qs" INSTALL_SCRIPT)
file(READ "${REPO_ROOT}/packaging/windows/build-installer.ps1" BUILD_SCRIPT)

foreach(required_text IN ITEMS "LebenderKalender" "@ApplicationsDir@/LebenderKalender")
    string(FIND "${CONFIG_XML}" "${required_text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Installer-Konfiguration ohne ${required_text}")
    endif()
endforeach()

string(FIND "${PACKAGE_XML}" "installscript.qs" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Installscript ist nicht registriert")
endif()
string(FIND "${INSTALL_SCRIPT}" "CreateShortcut" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Startmenü-Verknüpfung fehlt")
endif()

foreach(required_text IN ITEMS "windeployqt" "binarycreator" "MariaDbDll" "cmake --install")
    string(FIND "${BUILD_SCRIPT}" "${required_text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Build-Skript ohne ${required_text}")
    endif()
endforeach()
