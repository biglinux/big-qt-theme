################# includes #################
include_directories(
  animations
)

include_directories(${CMAKE_SOURCE_DIR}/libbreezecommon)
include_directories(${CMAKE_BINARY_DIR}/libbreezecommon${QT_MAJOR_VERSION})

################# configuration #################
configure_file(config-breeze.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-breeze.h )

########### next target ###############
set(breeze_PART_SRCS
    animations/breezeanimation.cpp
    animations/breezeanimations.cpp
    animations/breezeanimationdata.cpp
    animations/breezebaseengine.cpp
    animations/breezebusyindicatordata.cpp
    animations/breezebusyindicatorengine.cpp
    animations/breezedialdata.cpp
    animations/breezedialengine.cpp
    animations/breezegenericdata.cpp
    animations/breezescrollbardata.cpp
    animations/breezescrollbarengine.cpp
    animations/breezespinboxengine.cpp
    animations/breezespinboxdata.cpp
    animations/breezestackedwidgetdata.cpp
    animations/breezestackedwidgetengine.cpp
    animations/breezetabbarengine.cpp
    animations/breezetabbardata.cpp
    animations/breezetransitiondata.cpp
    animations/breezetransitionwidget.cpp
    animations/breezewidgetstateengine.cpp
    animations/breezewidgetstatedata.cpp
    breezeaddeventfilter.cpp
    breezeblurregions.cpp
    breezeframeshadow.cpp
    breezerenderer.cpp
    breezemdiwindowshadow.cpp
    breezemnemonics.cpp
    breezepropertynames.cpp
    breezequickitems.cpp
    breezewindowshadows.cpp
    breezesplitterproxy.cpp
    breezestyle.cpp
    breezestyleplugin.cpp
    breezetileset.cpp
    breezewindowdrag.cpp
    breezetoolsarea.cpp
)

kconfig_add_kcfg_files(breeze_PART_SRCS breezestyleconfigdata.kcfgc)

add_library(bigqttheme${QT_MAJOR_VERSION} MODULE ${breeze_PART_SRCS})
set_target_properties(bigqttheme${QT_MAJOR_VERSION} PROPERTIES OUTPUT_NAME big-qt-theme${QT_MAJOR_VERSION})

ecm_qt_declare_logging_category(bigqttheme${QT_MAJOR_VERSION}
    HEADER
        breeze_logging.h
    IDENTIFIER
        BIG_QT_THEME
    CATEGORY_NAME
        big-qt-theme${QT_MAJOR_VERSION}
    DEFAULT_SEVERITY
        Warning
)

target_link_libraries(bigqttheme${QT_MAJOR_VERSION}
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
)

if(HAVE_QTDBUS)
    target_link_libraries(bigqttheme${QT_MAJOR_VERSION}
        Qt${QT_MAJOR_VERSION}::DBus
    )
endif()

# Only this plugin links Qt Quick: the style loads it on the first QML control
# it draws, so widget programs never map Qt Quick. Outside styles/, Qt never
# offers it as a style.
if( BREEZE_HAVE_QTQUICK )
    add_library(bigqtthemequick${QT_MAJOR_VERSION} MODULE breezequickitemsplugin.cpp)
    set_target_properties(bigqtthemequick${QT_MAJOR_VERSION} PROPERTIES OUTPUT_NAME big-qt-theme${QT_MAJOR_VERSION}-quick)
    target_link_libraries(bigqtthemequick${QT_MAJOR_VERSION} Qt${QT_MAJOR_VERSION}::Quick)
    install(TARGETS bigqtthemequick${QT_MAJOR_VERSION} DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/big-qt-theme/)
endif()

target_link_libraries(bigqttheme${QT_MAJOR_VERSION}
    KF${QT_MAJOR_VERSION}::ConfigCore
    KF${QT_MAJOR_VERSION}::ConfigGui
    KF${QT_MAJOR_VERSION}::GuiAddons
    KF${QT_MAJOR_VERSION}::IconThemes
    KF${QT_MAJOR_VERSION}::WindowSystem
)

if(QT_MAJOR_VERSION STREQUAL "5")
    target_link_libraries(bigqttheme5 KF5::ConfigWidgets)
else()
    target_link_libraries(bigqttheme6 KF6::ColorScheme)
endif()

target_link_libraries(bigqttheme${QT_MAJOR_VERSION} bigqtthemecommon${QT_MAJOR_VERSION})

if(KF${QT_MAJOR_VERSION}FrameworkIntegration_FOUND)
    target_link_libraries(bigqttheme${QT_MAJOR_VERSION} KF${QT_MAJOR_VERSION}::Style)
endif()

########### install files ###############
install(TARGETS bigqttheme${QT_MAJOR_VERSION} DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/styles/)
install(FILES big.themerc DESTINATION ${KDE_INSTALL_DATADIR}/kstyle/themes)
