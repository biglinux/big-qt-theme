cmake_minimum_required(VERSION 3.16)
project(big-qt-theme)
set(PROJECT_VERSION "1.0.0")
set(PROJECT_VERSION_MAJOR 1)

set(KF5_MIN_VERSION "5.102.0")
set(KF6_MIN_VERSION "6.22.0")
set(KDE_COMPILERSETTINGS_LEVEL "5.82")
set(QT5_MIN_VERSION "5.15.2")
set(QT_MIN_VERSION "6.10.0")

include(GenerateExportHeader)
include(FeatureSummary)

find_package(ECM ${KF5_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# We need this because we can't include KDECMakeSettings here, because that
# would need KDEInstallDirs, which we can only include in the qt{5,6} builds
# to get the correct installation dirs for each Qt version.
option(BUILD_TESTING "Build the testing tree." ON)
# The tests are registered below; ECM's own would add an AppStream test for
# metadata this project does not ship.
set(KDE_SKIP_TEST_SETTINGS ON)
if(BUILD_TESTING)
    enable_testing()
endif()

include(ECMQtDeclareLoggingCategory)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(KDEClangFormat)

option(BUILD_QT5 "Build Qt5 style" ON)
option(BUILD_QT6 "Build with Qt6" ON)
option(BUILD_WITH_QTQUICK "Build with Qt Quick features enabled" ON)

set(QT_NO_CREATE_VERSIONLESS_TARGETS ON)
set(QT_NO_CREATE_VERSIONLESS_FUNCTIONS ON)

function(build_Qt5)
    set(QT_MAJOR_VERSION 5)
    include(KDEInstallDirs5)
    include(KDECMakeSettings)

    find_package(Qt5 ${QT5_MIN_VERSION} REQUIRED CONFIG COMPONENTS Widgets)

    if(UNIX AND NOT APPLE AND NOT ANDROID)
        find_package(Qt5 ${QT5_MIN_VERSION} CONFIG REQUIRED DBus)
        set(HAVE_QTDBUS ${Qt5DBus_FOUND})

        find_package(KF5FrameworkIntegration ${KF5_MIN_VERSION} CONFIG )
        set_package_properties(KF${QT_MAJOR_VERSION}FrameworkIntegration PROPERTIES
            DESCRIPTION "KF${QT_MAJOR_VERSION} Framework Integration"
            URL "https://projects.kde.org/projects/frameworks/frameworkintegration"
            TYPE OPTIONAL
            PURPOSE "Required to use KStyle convenience functionalities in style")
    endif()

    find_package(KF5 ${KF5_MIN_VERSION} REQUIRED COMPONENTS
        Config
        ConfigWidgets
        GuiAddons
        IconThemes
        WindowSystem)

    if(BUILD_WITH_QTQUICK)
        find_package(Qt5 ${QT5_MIN_VERSION} REQUIRED COMPONENTS Quick)
    endif()

    set(BREEZE_HAVE_KSTYLE ${KF5FrameworkIntegration_FOUND})
    set(BREEZE_HAVE_QTQUICK ${Qt5Quick_FOUND})

    add_subdirectory(kstyle kstyle5)
    add_subdirectory(libbreezecommon libbreezecommon5)

    # ECM before 6 caches its Qt query tool; the other Qt build must find its own.
    unset(QUERY_EXECUTABLE CACHE)
endfunction()
if(BUILD_QT5)
    build_Qt5()
endif()

function(build_Qt6)
    set(QT_MAJOR_VERSION 6)
    include(KDEInstallDirs6)
    include(KDECMakeSettings)

    if(UNIX AND NOT APPLE AND NOT ANDROID)
        find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED DBus)
        set(HAVE_QTDBUS ${Qt6DBus_FOUND})

        option(WITH_DECORATIONS "Build the window decoration for KWin" ON)

        find_package(KF6FrameworkIntegration ${KF6_MIN_VERSION} CONFIG )
        set_package_properties(KF${QT_MAJOR_VERSION}FrameworkIntegration PROPERTIES
            DESCRIPTION "KF6 Framework Integration"
            URL "https://projects.kde.org/projects/frameworks/frameworkintegration"
            TYPE OPTIONAL
            PURPOSE "Required to use KStyle convenience functionalities in style")

    else()
        set(WITH_DECORATIONS OFF)
    endif()

    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Widgets Core)

    find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS
        CoreAddons
        ColorScheme
        Config
        GuiAddons
        IconThemes
        WindowSystem)

    if(BUILD_WITH_QTQUICK)
        find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Quick)
    endif()

    set(BREEZE_HAVE_KSTYLE ${KF6FrameworkIntegration_FOUND})
    set(BREEZE_HAVE_QTQUICK ${Qt6Quick_FOUND})

    # Reaches only the Qt 6 directories added below; the Qt 5 ones came first.
    # Held at QT_MIN_VERSION: a later version would push the code to
    # replacements the oldest supported Qt lacks.
    add_compile_definitions(QT_DISABLE_DEPRECATED_UP_TO=0x060A00)

    add_subdirectory(kstyle kstyle6)
    add_subdirectory(libbreezecommon libbreezecommon6)

    if(BUILD_TESTING)
        add_subdirectory(tests tests6)
    endif()

    if(WITH_DECORATIONS)
        find_package(KDecoration3 REQUIRED)

        add_subdirectory(kdecoration)
    endif()

    # ECM before 6 caches its Qt query tool; the other Qt build must find its own.
    unset(QUERY_EXECUTABLE CACHE)
endfunction()
if(BUILD_QT6)
    build_Qt6()
endif()

# a clang-format target for the sources, not the build trees
file(GLOB_RECURSE ALL_CLANG_FORMAT_SOURCE_FILES kstyle/*.cpp kstyle/*.h libbreezecommon/*.cpp libbreezecommon/*.h kdecoration/*.cpp kdecoration/*.h)
kde_clang_format(${ALL_CLANG_FORMAT_SOURCE_FILES})

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
