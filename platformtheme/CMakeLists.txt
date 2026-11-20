# The `big` Qt platform theme, one plugin per Qt in its platformthemes directory.
add_library(bigplatformtheme${QT_MAJOR_VERSION} MODULE
    kdeglobals.cpp
    platformtheme.cpp
    portalfiledialog.cpp
    platformthemeplugin.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/quickcontrolsconfiguration.cpp
)
# The :/qtquickcontrols2.conf files the theme may register, built by Qt's rcc.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/quickcontrolsconfiguration.cpp
    COMMAND ${CMAKE_COMMAND}
        -DRCC=$<TARGET_FILE:Qt${QT_MAJOR_VERSION}::rcc>
        -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/quickcontrolsconfiguration.cpp
        -P ${CMAKE_CURRENT_SOURCE_DIR}/quickcontrolsconfiguration.cmake
    DEPENDS quickcontrolsconfiguration.cmake Qt${QT_MAJOR_VERSION}::rcc
    VERBATIM
)
set_target_properties(bigplatformtheme${QT_MAJOR_VERSION} PROPERTIES OUTPUT_NAME big-platform-theme${QT_MAJOR_VERSION})

# GuiPrivate has the theme classes Qt keeps private: QPlatformTheme and its
# plugin interface, and the generic Unix theme this one builds on.
target_link_libraries(bigplatformtheme${QT_MAJOR_VERSION} PRIVATE
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::GuiPrivate
    Qt${QT_MAJOR_VERSION}::DBus
    # QApplication::setStyle, when the desktop's widget style changes.
    Qt${QT_MAJOR_VERSION}::Widgets
    KF${QT_MAJOR_VERSION}::ConfigCore
    KF${QT_MAJOR_VERSION}::IconThemes
)
if(QT_MAJOR_VERSION STREQUAL "5")
    # Qt 5 ships the generic Unix theme as a static library, and KColorScheme
    # inside KConfigWidgets.
    target_link_libraries(bigplatformtheme5 PRIVATE Qt5::ThemeSupport Qt5::ThemeSupportPrivate KF5::ConfigWidgets)
else()
    target_link_libraries(bigplatformtheme6 PRIVATE KF6::ColorScheme)
endif()

install(TARGETS bigplatformtheme${QT_MAJOR_VERSION} DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/platformthemes/)
