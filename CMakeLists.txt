cmake_minimum_required(VERSION 3.19)
project(KasirDigital_Kel_1 LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql PrintSupport)

qt_standard_project_setup()

qt_add_executable(KasirDigital_Kel_1
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(KasirDigital_Kel_1
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
        Qt::PrintSupport
)

include(GNUInstallDirs)

install(TARGETS KasirDigital_Kel_1
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET KasirDigital_Kel_1
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})