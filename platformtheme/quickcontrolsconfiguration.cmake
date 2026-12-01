# Writes OUTPUT, a C++ source defining Big::desktopQuickControlsConfiguration
# and Big::breezeQuickControlsConfiguration: each a resource in rcc's binary
# format holding one :/qtquickcontrols2.conf that names org.kde.desktop or
# org.kde.breeze, for platformtheme.cpp to hand to QResource::registerResource.
# rcc's C++ output would register itself as the plugin loads, in every program.
# Run as `cmake -DRCC=<rcc> -DOUTPUT=<file.cpp> -P quickcontrolsconfiguration.cmake`.

get_filename_component(work "${OUTPUT}" DIRECTORY)
set(work "${work}/quickcontrols")
set(source "namespace Big\n{\n")
foreach(style desktop breeze)
    file(MAKE_DIRECTORY "${work}/${style}")
    file(WRITE "${work}/${style}/qtquickcontrols2.conf" "[Controls]\nStyle=org.kde.${style}\n")
    file(WRITE "${work}/${style}/configuration.qrc"
        "<RCC><qresource prefix=\"/\"><file>qtquickcontrols2.conf</file></qresource></RCC>\n")
    execute_process(
        COMMAND "${RCC}" --binary --no-compress
            -o "${work}/${style}/configuration.rcc" "${work}/${style}/configuration.qrc"
        RESULT_VARIABLE result
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "rcc failed on ${work}/${style}/configuration.qrc: ${result}")
    endif()
    file(READ "${work}/${style}/configuration.rcc" bytes HEX)
    string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
    string(APPEND source "extern const unsigned char ${style}QuickControlsConfiguration[] = {${bytes}};\n")
endforeach()
string(APPEND source "}\n")
file(WRITE "${OUTPUT}" "${source}")
