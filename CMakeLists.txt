cmake_minimum_required(VERSION 3.19)
project(hms LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(hms
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainscreen.cpp
    mainscreen.h
    mainscreen.ui
)

target_link_libraries(hms
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS hms
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET hms
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
