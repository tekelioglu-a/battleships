# The install tree contains only release application files, never the SDK,
# regression binaries, benchmark, or temporary CMake files.
include(GNUInstallDirs)
install(TARGETS battleships RUNTIME DESTINATION bin)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/packaging/third-party/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/battleships/third-party")
install(FILES "${PROJECT_SOURCE_DIR}/packaging/install-notice.txt"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/battleships")

set(CPACK_PACKAGE_NAME "Battleships")
set(CPACK_PACKAGE_VENDOR "Karen Buyukasikoglu")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Naval Battle / Amiral Batti - a single-player naval strategy game")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/packaging/install-notice.txt")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Naval Battle")

if(WIN32)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR CMAKE_SYSTEM_PROCESSOR MATCHES "[Aa][Rr][Mm]")
        message(FATAL_ERROR "The Windows installer configuration targets x64.")
    endif()
    # Qt's deployment API invokes windeployqt when CMake installs the game.
    # It copies the matching Qt DLLs, plugins, multimedia and compiler runtime.
    if(NOT COMMAND qt_generate_deploy_app_script)
        message(FATAL_ERROR "Windows distribution needs Qt 6.3 or newer (Qt 6.8.3 recommended).")
    endif()
    qt_generate_deploy_app_script(
        TARGET battleships OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT "${deploy_script}")
    set(CPACK_GENERATOR WIX)
    # Keep this identifier unchanged across versions: MSI uses it for upgrades.
    set(CPACK_WIX_UPGRADE_GUID "8641874D-5632-4A12-B7BD-F2C1718CE083")
    set(CPACK_PACKAGE_EXECUTABLES "battleships;Naval Battle")
    set(CPACK_WIX_PROGRAM_MENU_FOLDER "Naval Battle")
    set(CPACK_PACKAGE_FILE_NAME "Battleships-${PROJECT_VERSION}-Windows-x64")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/battleships.desktop"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/battleships.png"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps")
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_DEBIAN_PACKAGE_NAME "battleships")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Karen Büyükaşıkoğlu")
    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(BATTLESHIPS_DEB_REVISION "1" CACHE STRING "Distribution-specific Debian package revision")
    set(CPACK_DEBIAN_PACKAGE_RELEASE "${BATTLESHIPS_DEB_REVISION}")
    # dpkg-shlibdeps discovers the shared libraries linked to the executable.
    # Platform plugins are loaded dynamically, so declare them explicitly.
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland")
else()
    message(FATAL_ERROR "Distribution is implemented for Windows and Debian-family Linux.")
endif()
include(CPack)
