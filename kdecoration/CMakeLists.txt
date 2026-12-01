include_directories(${CMAKE_SOURCE_DIR}/libbreezecommon)
include_directories(${CMAKE_BINARY_DIR}/libbreezecommon6)

set(bigqtthemedecoration_SRCS
    breezebutton.cpp
    breezedecoration.cpp
    breezeframe.cpp
    breezesettingsprovider.cpp
)
set(bigqtthemedecoration_LIBS
    bigqtthemecommon6
    KF6::ConfigGui
    KF6::CoreAddons
    Qt6::DBus
    KDecoration3::KDecoration
)

add_library(bigqtthemedecoration MODULE ${bigqtthemedecoration_SRCS})

set_target_properties(bigqtthemedecoration PROPERTIES
    OUTPUT_NAME org.biglinux.big-decoration
)

target_link_libraries(bigqtthemedecoration PRIVATE ${bigqtthemedecoration_LIBS})

install(TARGETS bigqtthemedecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Test)
    add_executable(decoration-frame-test ${CMAKE_SOURCE_DIR}/tests/decoration/frametest.cpp breezeframe.cpp)
    target_include_directories(decoration-frame-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(decoration-frame-test PRIVATE bigqtthemecommon6 Qt6::Test)
    add_test(NAME decoration-frame COMMAND decoration-frame-test)

    add_executable(decoration-test ${CMAKE_SOURCE_DIR}/tests/decoration/decorationtest.cpp ${bigqtthemedecoration_SRCS})
    target_include_directories(decoration-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(decoration-test PRIVATE ${bigqtthemedecoration_LIBS} KDecoration3::KDecoration3Private Qt6::Test)
    target_compile_definitions(decoration-test PRIVATE DECORATION_PLUGIN="$<TARGET_FILE:bigqtthemedecoration>")
    add_dependencies(decoration-test bigqtthemedecoration)
    # A D-Bus address escapes every byte outside [-_/.*0-9A-Za-z] as %XX, as
    # tests/run_style_contract_test.py does; that also keeps & and < out of the XML.
    string(HEX "${CMAKE_CURRENT_BINARY_DIR}" BUS_DIRECTORY_HEX)
    string(REGEX MATCHALL ".." BUS_DIRECTORY_BYTES "${BUS_DIRECTORY_HEX}")
    set(BUS_DIRECTORY "")
    foreach(byte IN LISTS BUS_DIRECTORY_BYTES)
        math(EXPR code "0x${byte}")
        string(ASCII ${code} character)
        if(code LESS 128 AND character MATCHES "^[-_/.*0-9A-Za-z]$")
            string(APPEND BUS_DIRECTORY "${character}")
        else()
            string(TOUPPER "${byte}" byte)
            string(APPEND BUS_DIRECTORY "%${byte}")
        endif()
    endforeach()
    set(DECORATION_TEST_BUS ${CMAKE_CURRENT_BINARY_DIR}/decoration-test-bus.conf)
    configure_file(${CMAKE_SOURCE_DIR}/tests/private-session-bus.conf.in ${DECORATION_TEST_BUS} @ONLY)
    find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
    add_test(NAME decoration COMMAND ${DBUS_RUN_SESSION} --config-file=${DECORATION_TEST_BUS} -- $<TARGET_FILE:decoration-test>)
    set_tests_properties(decoration PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()
