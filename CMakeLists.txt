cmake_minimum_required(VERSION 3.16)
project(GuiGitGnucash VERSION 2.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)

qt_add_executable(GuiGitGnucash
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(GuiGitGnucash PRIVATE Qt6::Widgets)

install(TARGETS GuiGitGnucash
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES packaging/guigitgnucash.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

install(FILES packaging/guigitgnucash.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)

# Build a native Debian package with:
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build -j"$(nproc)"
#   cd build && cpack -G DEB
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "guigitgnucash")
set(CPACK_PACKAGE_VENDOR "definitly486")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "GnuCash encrypted Git backup manager")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_CONTACT "https://github.com/definitly486/GuiGitGnucash")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "definitly486")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6, gnupg, git")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
include(CPack)
