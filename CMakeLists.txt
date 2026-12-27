cmake_minimum_required(VERSION 3.16)

project(hcvl-framework VERSION 0.0.5 LANGUAGES CXX)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install path prefix" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(QT_MAJOR_VERSION 6)
set(REQUIRED_QT_VERSION 6.9)
set(REQUIRED_KF6_VERSION 6.13.0)
set(REQUIRED_MAUIKIT_VERSION 4.0.5)

# === 1. COMPILER FLAGS (x86-64-v3) ===
# Only apply x86-64 optimizations if we are actually compiling for x86_64.
if((CMAKE_CXX_COMPILER_ID MATCHES "GNU") OR (CMAKE_CXX_COMPILER_ID MATCHES "Clang"))
    if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
        add_compile_options(-march=x86-64-v3)
    endif()
endif()

find_package(ECM ${REQUIRED_KF6_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECompilerSettings)
include(ECMFindQmlModule)

set(QT_NO_PRIVATE_MODULE_WARNING ON CACHE BOOL
    "MauiKit uses Qt's private WaylandClient API" FORCE)

find_package(Qt6 ${REQUIRED_QT_VERSION} REQUIRED COMPONENTS Core DBus Gui Qml Quick QuickControls2)
find_package(KF6 ${REQUIRED_KF6_VERSION} REQUIRED COMPONENTS CoreAddons I18n WindowSystem)
find_package(LibArchive REQUIRED)
find_package(MauiKit4 ${REQUIRED_MAUIKIT_VERSION} REQUIRED)

ecm_find_qmlmodule(org.mauikit.controls 1.0)

add_executable(hcvl
    src/main.cpp
    src/androidapk.cpp
    src/androidapk.h
    src/waydroidinitializer.cpp
    src/waydroidinitializer.h
    src/policybackend.cpp
    src/policybackend.h
    resources.qrc
)

set_target_properties(hcvl PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

target_link_libraries(hcvl PRIVATE
    Qt6::Core
    Qt6::DBus
    LibArchive::LibArchive
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    KF6::CoreAddons
    KF6::I18n
    MauiKit4
)

install(TARGETS hcvl ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

if(NOT TARGET uninstall)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
        IMMEDIATE
        @ONLY)

    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake")
endif()

target_precompile_headers(hcvl PRIVATE
    <QFile>
    <QFileInfo>
    <QTextStream>
)

# Generated translation catalogs.
include("${CMAKE_CURRENT_SOURCE_DIR}/translations/Translations.cmake" OPTIONAL)
