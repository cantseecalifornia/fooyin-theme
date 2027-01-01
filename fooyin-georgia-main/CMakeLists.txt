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
        src/backdropwidget.cpp
        src/backdropwidget.h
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
        src/glassstyle.h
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
        src/upnextwidget.cpp
        src/upnextwidget.h
)

# Environment-driven hooks used for headless visual testing; never enabled in release builds
option(GEORGIA_DEV_HOOKS "Enable development test hooks" OFF)
if(GEORGIA_DEV_HOOKS)
    target_compile_definitions(georgia PRIVATE GEORGIA_DEV_HOOKS)
endif()

# The colour engine runs inside a QJSEngine, so the plugin links Qt6::Qml. fooyin's own Windows
# build does not ship Qt6Qml.dll (its CI installs only qtbase/qtsvg/qttools), so the plugin must
# carry it: otherwise loading fails with "The specified module could not be found". fooyin
# registers every plugin's directory for DLL lookup (SetDefaultDllDirectories in main.cpp, then
# AddDllDirectory per plugin dir in PluginManager), so a DLL bundled beside the plugin is found.
# On Linux the Qml runtime is a system package, which install.sh already handles.
set(georgia_bundle_runtime_files "")
if(WIN32)
    # RUNTIME_FILES takes concrete paths, so resolve Qt6Qml.dll's location at configure time
    # (a generator expression is not usable in add_custom_target DEPENDS).
    foreach(qml_property IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION IMPORTED_LOCATION_NOCONFIG)
        if(NOT georgia_bundle_runtime_files)
            get_target_property(qml_location Qt6::Qml ${qml_property})
            if(qml_location AND EXISTS "${qml_location}")
                set(georgia_bundle_runtime_files "${qml_location}")
            endif()
        endif()
    endforeach()

    # Fallback: Qt6Qml.dll always sits beside Qt6Core.dll in the Qt installation.
    if(NOT georgia_bundle_runtime_files)
        foreach(core_property IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION IMPORTED_LOCATION_NOCONFIG)
            if(NOT georgia_bundle_runtime_files)
                get_target_property(core_location Qt6::Core ${core_property})
                if(core_location AND EXISTS "${core_location}")
                    get_filename_component(qt_bin_dir "${core_location}" DIRECTORY)
                    if(EXISTS "${qt_bin_dir}/Qt6Qml.dll")
                        set(georgia_bundle_runtime_files "${qt_bin_dir}/Qt6Qml.dll")
                    endif()
                endif()
            endif()
        endforeach()
    endif()

    if(NOT georgia_bundle_runtime_files)
        message(FATAL_ERROR "Qt6Qml.dll not found; the Windows plugin bundle cannot load without it")
    endif()

    message(STATUS "Bundling Qt Qml runtime: ${georgia_bundle_runtime_files}")
endif()

# .fyplugin bundle (installable from fooyin's plugin settings): cmake --build build --target package_plugin
if(COMMAND create_fooyin_plugin_bundle)
    create_fooyin_plugin_bundle(
        georgia
        NAME fooyin-georgia
        RUNTIME_FILES ${georgia_bundle_runtime_files}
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
    target_link_libraries(georgia PRIVATE dwmapi)
endif()
