include_directories(${CMAKE_SOURCE_DIR}/libbreezecommon)
include_directories(${CMAKE_BINARY_DIR}/libbreezecommon6)

add_library(bigqtthemedecoration MODULE
    breezebutton.cpp
    breezedecoration.cpp
    breezesettingsprovider.cpp
)

set_target_properties(bigqtthemedecoration PROPERTIES
    OUTPUT_NAME org.biglinux.big-decoration
)

target_link_libraries(bigqtthemedecoration
    PRIVATE
        bigqtthemecommon6
        Qt6::DBus
        KF6::ConfigGui
        KF6::CoreAddons
        KF6::IconThemes
        KDecoration3::KDecoration
)

install(TARGETS bigqtthemedecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})
