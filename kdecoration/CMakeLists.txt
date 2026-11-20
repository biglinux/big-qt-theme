include_directories(${CMAKE_SOURCE_DIR}/libbreezecommon)
include_directories(${CMAKE_BINARY_DIR}/libbreezecommon6)

add_library(bigqtthemedecoration MODULE
    breezebutton.cpp
    breezedecoration.cpp
    breezeframe.cpp
    breezesettingsprovider.cpp
)

set_target_properties(bigqtthemedecoration PROPERTIES
    OUTPUT_NAME org.biglinux.big-decoration
)

target_link_libraries(bigqtthemedecoration
    PRIVATE
        bigqtthemecommon6
        KF6::ConfigGui
        KF6::CoreAddons
        KDecoration3::KDecoration
)

install(TARGETS bigqtthemedecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Test)
    add_executable(decoration-frame-test ${CMAKE_SOURCE_DIR}/tests/decoration/frametest.cpp breezeframe.cpp)
    target_include_directories(decoration-frame-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(decoration-frame-test PRIVATE bigqtthemecommon6 Qt6::Test)
    add_test(NAME decoration-frame COMMAND decoration-frame-test)
endif()
