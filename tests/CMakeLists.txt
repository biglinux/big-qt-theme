# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

find_package(Python3 COMPONENTS Interpreter REQUIRED)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import PyQt6"
    RESULT_VARIABLE PYQT6_IMPORT_RESULT
    OUTPUT_QUIET
    ERROR_QUIET
)

if(NOT PYQT6_IMPORT_RESULT EQUAL 0)
    message(STATUS "PyQt6 is unavailable; skipping Klassy Qt widget contract tests")
    return()
endif()

set(KLASSY_TEST_PLUGIN_ROOT "${CMAKE_CURRENT_BINARY_DIR}/plugins")
set(KLASSY_TEST_STYLE_DIR "${KLASSY_TEST_PLUGIN_ROOT}/styles")

add_custom_target(klassy-test-plugin ALL
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${KLASSY_TEST_STYLE_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:klassy6>"
        "${KLASSY_TEST_STYLE_DIR}/$<TARGET_FILE_NAME:klassy6>"
    DEPENDS klassy6
    VERBATIM
)

function(add_klassy_style_contract_test name mode script)
    add_test(
        NAME "${name}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/run_style_contract_test.py"
            --mode "${mode}"
            --plugin-root "${KLASSY_TEST_PLUGIN_ROOT}"
            --library-root "$<TARGET_FILE_DIR:klassycommon6>"
            --script "${CMAKE_CURRENT_SOURCE_DIR}/visual/${script}"
            ${ARGN}
    )
    set_tests_properties("${name}" PROPERTIES TIMEOUT 60)
endfunction()

add_klassy_style_contract_test(klassy-style-traditional traditional test_qt_adwaita_surfaces.py)
add_klassy_style_contract_test(klassy-style-adwaita adwaita test_qt_adwaita_surfaces.py)
add_klassy_style_contract_test(klassy-style-adwaita-compact adwaita-compact test_qt_adwaita_surfaces.py)
add_klassy_style_contract_test(klassy-style-sidebar-current adwaita test_qt_adwaita_surfaces.py --sidebar-current-tint 20)
add_klassy_style_contract_test(klassy-buttons-traditional traditional test_qt_adwaita_buttons.py)
add_klassy_style_contract_test(klassy-buttons-adwaita adwaita test_qt_adwaita_buttons.py)
add_klassy_style_contract_test(klassy-buttons-adwaita-elevated adwaita-elevated test_qt_adwaita_buttons.py)
add_klassy_style_contract_test(klassy-depth-adwaita adwaita test_qt_adwaita_depth.py)
add_klassy_style_contract_test(klassy-depth-adwaita-elevated adwaita-elevated test_qt_adwaita_depth.py)
add_klassy_style_contract_test(klassy-frames-traditional traditional test_qt_adwaita_frames.py)
add_klassy_style_contract_test(klassy-frames-adwaita adwaita test_qt_adwaita_frames.py)
add_klassy_style_contract_test(klassy-frames-adwaita-compact adwaita-compact test_qt_adwaita_frames.py)
add_klassy_style_contract_test(klassy-menu-geometry-adwaita adwaita test_qt_menu_geometry.py)
add_klassy_style_contract_test(klassy-navigation-traditional traditional test_qt_adwaita_navigation.py)
add_klassy_style_contract_test(klassy-navigation-adwaita adwaita test_qt_adwaita_navigation.py)
add_klassy_style_contract_test(klassy-navigation-adwaita-compact adwaita-compact test_qt_adwaita_navigation.py)
add_klassy_style_contract_test(klassy-navigation-adwaita-elevated adwaita-elevated test_qt_adwaita_navigation.py)
add_klassy_style_contract_test(klassy-paint-smoke-adwaita adwaita test_qt_widget_paint_smoke.py)
add_klassy_style_contract_test(klassy-window-opacity-adwaita adwaita test_qt_window_opacity.py)
add_klassy_style_contract_test(klassy-window-opacity-translucent adwaita-translucent test_qt_window_opacity.py)
add_klassy_style_contract_test(klassy-paint-smoke-adwaita-elevated adwaita-elevated test_qt_widget_paint_smoke.py)
add_klassy_style_contract_test(klassy-paint-smoke-traditional traditional test_qt_widget_paint_smoke.py)
add_klassy_style_contract_test(klassy-lifecycle-traditional traditional test_qt_adwaita_lifecycle.py)
add_klassy_style_contract_test(klassy-lifecycle-adwaita adwaita test_qt_adwaita_lifecycle.py)
