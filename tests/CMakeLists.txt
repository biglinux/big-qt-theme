# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(TEST_PLUGIN_ROOT "${CMAKE_CURRENT_BINARY_DIR}/plugins")

# The offscreen platform has no compositor; this plugin stands in for one
# that blurs, or does not while BIG_QT_THEME_TEST_NO_BLUR is set, for the
# style tests and the decoration test.
add_library(offscreen-window-effects MODULE offscreen_window_effects.cpp)
target_link_libraries(offscreen-window-effects PRIVATE Qt6::Gui KF6::WindowSystem)
set_target_properties(offscreen-window-effects PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${TEST_PLUGIN_ROOT}/kf6/kwindowsystem"
)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import PyQt6"
    RESULT_VARIABLE PYQT6_IMPORT_RESULT
    OUTPUT_QUIET
    ERROR_QUIET
)

# Without PyQt6 the build still configures, and ctest reports the missing
# suites as one failing test rather than passing without them.
if(NOT PYQT6_IMPORT_RESULT EQUAL 0)
    message(WARNING "PyQt6 is unavailable; the Qt widget contract tests cannot run")
    add_test(NAME style-contracts-need-pyqt6 COMMAND "${CMAKE_COMMAND}" -E false)
    return()
endif()

set(TEST_STYLE_DIR "${TEST_PLUGIN_ROOT}/styles")

add_custom_target(style-test-plugin ALL
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${TEST_STYLE_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:bigqttheme6>"
        "${TEST_STYLE_DIR}/$<TARGET_FILE_NAME:bigqttheme6>"
    DEPENDS bigqttheme6
    VERBATIM
)
add_dependencies(style-test-plugin offscreen-window-effects)

function(add_style_contract_test name mode script)
    add_test(
        NAME "${name}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/run_style_contract_test.py"
            --mode "${mode}"
            --plugin-root "${TEST_PLUGIN_ROOT}"
            --library-root "$<TARGET_FILE_DIR:bigqtthemecommon6>"
            --script "${CMAKE_CURRENT_SOURCE_DIR}/visual/${script}"
            ${ARGN}
    )
    set_tests_properties("${name}" PROPERTIES TIMEOUT 60)
endfunction()

add_style_contract_test(style-adwaita adwaita test_qt_adwaita_surfaces.py)
add_style_contract_test(style-adwaita-compact adwaita-compact test_qt_adwaita_surfaces.py)
add_style_contract_test(style-sidebar-current adwaita test_qt_adwaita_surfaces.py --sidebar-current-tint 20)
add_style_contract_test(buttons-adwaita adwaita test_qt_adwaita_buttons.py)
add_style_contract_test(buttons-adwaita-elevated adwaita-elevated test_qt_adwaita_buttons.py)
add_style_contract_test(buttons-tonal adwaita test_qt_button_looks.py --buttons tonal)
add_style_contract_test(buttons-moulded adwaita-elevated test_qt_button_looks.py --buttons moulded)
add_style_contract_test(depth-adwaita adwaita test_qt_adwaita_depth.py)
add_style_contract_test(depth-adwaita-elevated adwaita-elevated test_qt_adwaita_depth.py)
add_style_contract_test(frames-adwaita adwaita test_qt_adwaita_frames.py)
add_style_contract_test(frames-adwaita-compact adwaita-compact test_qt_adwaita_frames.py)
add_style_contract_test(tools-area-title-bar adwaita test_qt_tools_area_title_bar.py --platform-theme big)
add_style_contract_test(menu-geometry-adwaita adwaita test_qt_menu_geometry.py)
add_style_contract_test(navigation-adwaita adwaita test_qt_adwaita_navigation.py)
add_style_contract_test(focus-adwaita adwaita test_qt_adwaita_focus.py)
add_style_contract_test(navigation-adwaita-compact adwaita-compact test_qt_adwaita_navigation.py)
add_style_contract_test(navigation-adwaita-elevated adwaita-elevated test_qt_adwaita_navigation.py)
add_style_contract_test(paint-smoke-adwaita adwaita test_qt_widget_paint_smoke.py)
add_style_contract_test(window-opacity-adwaita adwaita test_qt_window_opacity.py)
add_style_contract_test(window-opacity-translucent adwaita-translucent test_qt_window_opacity.py)
add_style_contract_test(window-opacity-no-blur adwaita-translucent test_qt_window_opacity.py --no-blur)
add_style_contract_test(paint-smoke-adwaita-elevated adwaita-elevated test_qt_widget_paint_smoke.py)
add_style_contract_test(lifecycle-adwaita adwaita test_qt_adwaita_lifecycle.py)
add_style_contract_test(layout-integrated adwaita test_qt_layout.py)
add_style_contract_test(layout-floating adwaita test_qt_layout.py --layout floating)
add_style_contract_test(session-isolation adwaita test_qt_session_isolation.py)
add_style_contract_test(contrast-adwaita adwaita test_qt_adwaita_contrast.py)
add_style_contract_test(contrast-high adwaita-high-contrast test_qt_adwaita_contrast.py)
add_style_contract_test(style-keys-adwaita adwaita test_qt_style_keys.py)
add_style_contract_test(motion-adwaita adwaita test_qt_motion.py)
add_style_contract_test(motion-portal-theme adwaita test_qt_motion.py --platform-theme xdgdesktopportal)
add_style_contract_test(animation-speed-adwaita adwaita test_qt_animation_speed.py)
add_style_contract_test(animation-speed-zero adwaita test_qt_animation_speed.py --animation-duration-factor 0)
add_style_contract_test(quick-isolation adwaita test_qt_quick_isolation.py)

# The platform theme, under the plugin root the style is in.
add_custom_target(platform-theme-test-plugin ALL
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${TEST_PLUGIN_ROOT}/platformthemes"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:bigplatformtheme6>"
        "${TEST_PLUGIN_ROOT}/platformthemes/$<TARGET_FILE_NAME:bigplatformtheme6>"
    DEPENDS bigplatformtheme6
    VERBATIM
)

# Reports the theme Qt chose; Qt keeps the accessor to it private.
find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Test)
add_executable(platform-theme-probe platform_theme_probe.cpp)
target_link_libraries(platform-theme-probe PRIVATE Qt6::Widgets Qt6::GuiPrivate Qt6::Test)
set_target_properties(platform-theme-probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_PLUGIN_ROOT}")

add_style_contract_test(platform-theme-look adwaita test_platform_theme_look.py --platform-theme big)
add_style_contract_test(platform-theme-reload adwaita test_platform_theme_reload.py --platform-theme big)
add_style_contract_test(platform-theme-file-dialog adwaita test_platform_theme_file_dialog.py --platform-theme big)
add_style_contract_test(platform-theme-quick-style adwaita test_platform_theme_quick_style.py --platform-theme big)

# Qt names themes after the desktop only on Wayland and X11, hence a compositor.
find_program(WESTON_EXECUTABLE weston)
if(WESTON_EXECUTABLE)
    add_style_contract_test(platform-theme-selection adwaita test_platform_theme_selection.py --platform-theme big)
else()
    message(WARNING "weston is unavailable; the platform theme selection test cannot run")
    add_test(NAME platform-theme-selection-needs-weston COMMAND "${CMAKE_COMMAND}" -E false)
endif()

# The style finds its Qt Quick helper in big-qt-theme/ beside its own styles/
# directory, else under a Qt plugin path.
if(TARGET bigqtthemequick6)
    set(TEST_QUICK_HELPER_DIR "${TEST_PLUGIN_ROOT}/big-qt-theme")
    add_custom_target(style-test-quick-helper ALL
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${TEST_QUICK_HELPER_DIR}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:bigqtthemequick6>"
            "${TEST_QUICK_HELPER_DIR}/$<TARGET_FILE_NAME:bigqtthemequick6>"
        DEPENDS bigqtthemequick6
        VERBATIM
    )
    add_style_contract_test(quick-controls adwaita test_qt_quick_controls.py)
    add_style_contract_test(quick-without-helper adwaita test_qt_quick_without_helper.py)
    add_style_contract_test(quick-extension-layout adwaita test_qt_quick_extension_layout.py)
    add_style_contract_test(quick-selection-adwaita adwaita test_qt_quick_selection.py)
endif()

# The Qt 5 style and platform theme, under PyQt5 when it is installed.
if(TARGET bigqttheme5)
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" -c "import PyQt5.QtWidgets"
        RESULT_VARIABLE PYQT5_IMPORT_RESULT
        OUTPUT_QUIET
        ERROR_QUIET
    )
    if(PYQT5_IMPORT_RESULT EQUAL 0)
        set(TEST_QT5_PLUGIN_ROOT "${CMAKE_CURRENT_BINARY_DIR}/plugins5")
        add_custom_target(style-test-plugin5 ALL
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${TEST_QT5_PLUGIN_ROOT}/styles"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:bigqttheme5>"
                "${TEST_QT5_PLUGIN_ROOT}/styles/$<TARGET_FILE_NAME:bigqttheme5>"
            DEPENDS bigqttheme5
            VERBATIM
        )
        add_custom_target(platform-theme-test-plugin5 ALL
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${TEST_QT5_PLUGIN_ROOT}/platformthemes"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:bigplatformtheme5>"
                "${TEST_QT5_PLUGIN_ROOT}/platformthemes/$<TARGET_FILE_NAME:bigplatformtheme5>"
            DEPENDS bigplatformtheme5
            VERBATIM
        )
        function(add_qt5_contract_test name script)
            add_test(
                NAME "${name}"
                COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/run_style_contract_test.py"
                    --mode adwaita
                    --plugin-root "${TEST_QT5_PLUGIN_ROOT}"
                    --library-root "$<TARGET_FILE_DIR:bigqtthemecommon5>"
                    --script "${CMAKE_CURRENT_SOURCE_DIR}/visual/${script}"
                    ${ARGN}
            )
            set_tests_properties("${name}" PROPERTIES TIMEOUT 60)
        endfunction()
        add_qt5_contract_test(qt5-event-filter test_qt5_event_filter.py)
        add_qt5_contract_test(qt5-platform-theme test_qt5_platform_theme.py --platform-theme big)
    else()
        message(WARNING "PyQt5 is unavailable; the Qt 5 style and platform theme are built but not tested")
    endif()
endif()
