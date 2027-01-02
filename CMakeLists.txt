cmake_minimum_required(VERSION 3.20)
project(dxball_recomp C)

set(CMAKE_C_STANDARD 11)

# SDL3: Windows'ta projedeki derlenmiş kopya (ucuncu/sdl3), Mac/Linux'ta sistemdeki (ör. brew install sdl3)
if(WIN32)
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/ucuncu/sdl3")
endif()
find_package(SDL3 REQUIRED CONFIG)

add_library(plat STATIC
    src/plat/surface.c
    src/plat/plat_sdl.c
    src/plat/audio.c
    src/plat/music.c
    src/plat/tsf_uygulama.c)
target_include_directories(plat PUBLIC src/plat)
target_include_directories(plat PRIVATE ucuncu/tinysoundfont)
target_link_libraries(plat PUBLIC SDL3::SDL3)
if(WIN32)
    target_link_libraries(plat PUBLIC winmm)
elseif(APPLE)
    # Müzik: sistemin General MIDI sentezleyicisi (Apple DLS Synth)
    target_link_libraries(plat PUBLIC "-framework AudioToolbox" "-framework CoreAudio" "-framework CoreFoundation")
endif()
if(MSVC)
    target_compile_definitions(plat PUBLIC _CRT_SECURE_NO_WARNINGS)
    target_compile_options(plat PRIVATE /W3 /utf-8)
else()
    target_compile_options(plat PRIVATE -Wall -fno-strict-aliasing)
endif()

add_executable(gosterici araclar/gosterici/gosterici.c)
target_link_libraries(gosterici PRIVATE plat)
if(MSVC)
    target_compile_options(gosterici PRIVATE /utf-8)
endif()

# Oyunun kendisi: çevrilmiş kod (src/oyun) + platform katmanı
file(GLOB OYUN_KAYNAK CONFIGURE_DEPENDS src/oyun/*.c)
if(WIN32)
    # simge + sürüm bilgisi; konsol penceresi açılmasın (main() korunur)
    add_executable(dxball ${OYUN_KAYNAK} src/dxball.rc src/dxball.manifest)
    if(MSVC)
        target_link_options(dxball PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    endif()
else()
    add_executable(dxball ${OYUN_KAYNAK})
    if(UNIX AND NOT APPLE)
        # Linux paketinde libSDL3.so.0 programın yanında durur
        set_target_properties(dxball PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
    endif()
endif()
target_include_directories(dxball PRIVATE src/oyun)
target_link_libraries(dxball PRIVATE plat)
if(MSVC)
    target_compile_options(dxball PRIVATE /utf-8 /W3)
else()
    target_compile_options(dxball PRIVATE -fno-strict-aliasing -Wall)
    target_link_libraries(dxball PRIVATE m)
endif()

if(WIN32)
    # SDL3.dll'i programların yanına kopyala
    foreach(h gosterici dxball)
        add_custom_command(TARGET ${h} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${h}>)
    endforeach()
endif()
