cmake_minimum_required(VERSION 3.16)

project(ShoppingList VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(CTest)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Sql)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    shoppinglistmodel.cpp
    shoppinglistmodel.h
    dataimporter.cpp
    dataimporter.h
    logger.cpp
    logger.h
)

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_executable(ShoppingList
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(ShoppingList
        ${PROJECT_SOURCES}
    )
endif()

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_resources(ShoppingList "app_files"
        PREFIX "/"
        FILES
            assets/about.txt
    )
else()
    target_sources(ShoppingList PRIVATE resources.qrc)
endif()

target_link_libraries(ShoppingList PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(ShoppingList)
    if(Qt6_VERSION VERSION_GREATER_EQUAL 6.3)
        qt_generate_deploy_app_script(
            TARGET ShoppingList
            OUTPUT_SCRIPT deploy_script
            NO_UNSUPPORTED_PLATFORM_ERROR
        )
        install(SCRIPT ${deploy_script})
    endif()
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

set(CPACK_PACKAGE_NAME "ShoppingList")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Qt Shopping List application")
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()
include(CPack)

include(GNUInstallDirs)
install(TARGETS ShoppingList
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
