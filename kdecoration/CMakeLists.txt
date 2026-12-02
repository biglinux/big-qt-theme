# The plugin and both decoration tests link these objects, compiled once.
add_library(bigqtthemedecoration-objects OBJECT
    breezebutton.cpp
    breezedecoration.cpp
    breezeframe.cpp
    breezesettingsprovider.cpp
)
set_target_properties(bigqtthemedecoration-objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(bigqtthemedecoration-objects PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(bigqtthemedecoration-objects
    PUBLIC
        bigqtthemecommon6
        KF6::ConfigGui
        KF6::CoreAddons
        KF6::WindowSystem
        KDecoration3::KDecoration
)

add_library(bigqtthemedecoration MODULE)

set_target_properties(bigqtthemedecoration PROPERTIES
    OUTPUT_NAME org.biglinux.big-decoration
)

target_link_libraries(bigqtthemedecoration PRIVATE bigqtthemedecoration-objects)

install(TARGETS bigqtthemedecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Test)
    add_executable(decoration-frame-test ${CMAKE_SOURCE_DIR}/tests/decoration/frametest.cpp)
    target_link_libraries(decoration-frame-test PRIVATE bigqtthemedecoration-objects Qt6::Test)
    add_test(NAME decoration-frame COMMAND decoration-frame-test)

    add_executable(decoration-test ${CMAKE_SOURCE_DIR}/tests/decoration/decorationtest.cpp)
    target_link_libraries(decoration-test PRIVATE bigqtthemedecoration-objects KDecoration3::KDecoration3Private Qt6::Test)
    target_compile_definitions(decoration-test PRIVATE DECORATION_PLUGIN="$<TARGET_FILE:bigqtthemedecoration>")
    add_dependencies(decoration-test bigqtthemedecoration offscreen-window-effects)
    # A socket path holds at most 107 bytes, which a deep build directory exceeds.
    set(BUS_DIRECTORY /tmp)
    set(DECORATION_TEST_BUS ${CMAKE_CURRENT_BINARY_DIR}/decoration-test-bus.conf)
    configure_file(${CMAKE_SOURCE_DIR}/tests/private-session-bus.conf.in ${DECORATION_TEST_BUS} @ONLY)
    find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
    add_test(NAME decoration COMMAND ${DBUS_RUN_SESSION} --config-file=${DECORATION_TEST_BUS} -- $<TARGET_FILE:decoration-test>)
    # The tests' window-effects plugin answers whether the compositor blurs.
    set_tests_properties(decoration PROPERTIES ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=$<TARGET_FILE_DIR:offscreen-window-effects>/../..")
endif()
