################# shared library #################
set(breezecommon_LIB_SRCS
    animationfactor.cpp
    breezeboxshadowrenderer.cpp
    portalappearance.cpp
    titlebaropacity.cpp
    windowbuttonglyph.cpp
)

kconfig_add_kcfg_files(breezecommon_LIB_SRCS breezesettings.kcfgc)

add_library(bigqtthemecommon${QT_MAJOR_VERSION} ${breezecommon_LIB_SRCS})

generate_export_header(bigqtthemecommon${QT_MAJOR_VERSION}
    BASE_NAME bigqtthemecommon
    EXPORT_FILE_NAME bigqtthemecommon_export.h)

target_include_directories(bigqtthemecommon${QT_MAJOR_VERSION}
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR})

target_link_libraries(bigqtthemecommon${QT_MAJOR_VERSION}
    PUBLIC
        Qt${QT_MAJOR_VERSION}::DBus
        Qt${QT_MAJOR_VERSION}::Gui
        KF${QT_MAJOR_VERSION}::ConfigGui)

set_target_properties(bigqtthemecommon${QT_MAJOR_VERSION} PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    OUTPUT_NAME big-qt-theme-common${QT_MAJOR_VERSION})

install(TARGETS bigqtthemecommon${QT_MAJOR_VERSION} ${KDE_INSTALL_TARGETS_DEFAULT_ARGS} LIBRARY NAMELINK_SKIP)
