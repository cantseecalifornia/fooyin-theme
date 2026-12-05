cmake_minimum_required(VERSION 3.22)
project(fooyin-georgia VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTORCC ON)

find_package(Fooyin REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Qml Concurrent Network)

create_fooyin_plugin(
    georgia
    DEPENDS Fooyin::Gui Qt6::Qml Qt6::Concurrent Qt6::Network
    SOURCES
        resources/georgia.qrc
        src/artworkwidget.cpp
        src/artworkwidget.h
        src/biographywidget.cpp
        src/biographywidget.h
        src/colorengine.cpp
        src/colorengine.h
        src/colorscheme.cpp
        src/colorscheme.h
        src/detailswidget.cpp
        src/detailswidget.h
        src/explorerwidget.cpp
        src/explorerwidget.h
        src/georgiaplugin.cpp
        src/georgiaplugin.h
        src/georgiatheme.cpp
        src/georgiatheme.h
        src/librarywidget.cpp
        src/librarywidget.h
        src/lowerbarwidget.cpp
        src/lyricswidget.cpp
        src/lyricswidget.h
        src/lowerbarwidget.h
        src/mainpanelwidget.cpp
        src/mainpanelwidget.h
        src/playlistwidget.cpp
        src/playlistwidget.h
        src/topmenuwidget.cpp
        src/topmenuwidget.h
)

# Environment-driven hooks used for headless visual testing; never enabled in release builds
option(GEORGIA_DEV_HOOKS "Enable development test hooks" OFF)
if(GEORGIA_DEV_HOOKS)
    target_compile_definitions(georgia PRIVATE GEORGIA_DEV_HOOKS)
endif()

# .fyplugin bundle (installable from fooyin's plugin settings): cmake --build build --target package_plugin
if(COMMAND create_fooyin_plugin_bundle)
    create_fooyin_plugin_bundle(
        georgia
        NAME fooyin-georgia
        FILES LICENSE README.md
        LICENSE_FILES resources/GEORGIA-REBORN-LICENSE.md
    )
endif()

# Windows/MSVC build (no effect on the Linux job). The sources contain non-ASCII characters,
# so MSVC needs /utf-8; NOMINMAX avoids the min/max macro clash with <windows.h> and
# _USE_MATH_DEFINES provides M_PI.
if(MSVC)
    target_compile_options(georgia PRIVATE /utf-8)
endif()
if(WIN32)
    target_compile_definitions(georgia PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
endif()
