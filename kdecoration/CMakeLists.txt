include_directories(${CMAKE_SOURCE_DIR}/libbreezecommon)
include_directories(${CMAKE_BINARY_DIR}/libbreezecommon6)

add_library(klassydecoration MODULE
    breezebutton.cpp
    breezedecoration.cpp
    breezesettingsprovider.cpp
)

set_target_properties(klassydecoration PROPERTIES
    OUTPUT_NAME org.kde.klassy
)

target_link_libraries(klassydecoration
    PRIVATE
        klassycommon6
        Qt6::DBus
        KF6::ConfigGui
        KF6::CoreAddons
        KF6::IconThemes
        KDecoration3::KDecoration
)

install(TARGETS klassydecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})
