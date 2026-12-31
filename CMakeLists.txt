cmake_minimum_required(VERSION 3.20)
project(fizz-rush LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Prefer bundled SFML-3.0.2 inside third_party/ if present
set(LOCAL_SFML_DIR "${CMAKE_SOURCE_DIR}/third_party/SFML-3.0.2")
if(EXISTS "${LOCAL_SFML_DIR}/lib/cmake/SFML")
    set(SFML_DIR "${LOCAL_SFML_DIR}/lib/cmake/SFML")
endif()

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)

set(SOURCES
    src/main.cpp
    src/core/Game.cpp
    src/core/InputManager.cpp
    src/core/Logger.cpp
    src/core/Settings.cpp
    src/audio/AudioManager.cpp
    src/gameplay/Boss.cpp
    src/gameplay/CollisionSystem.cpp
    src/gameplay/Enemies.cpp
    src/gameplay/EnemySpawner.cpp
    src/gameplay/Player.cpp
    src/ui/DebugPanel.cpp
    src/ui/Menu.cpp
    src/ui/Screens.cpp
    src/ui/VideoPlayer.cpp
)

if(WIN32)
    enable_language(RC)
    if(MINGW)
        set_source_files_properties(src/resource.rc PROPERTIES
            COMPILE_FLAGS "--include-dir=${CMAKE_SOURCE_DIR}"
        )
    endif()
    list(APPEND SOURCES src/resource.rc)
endif()

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/third_party"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Audio
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE xinput)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE OFF
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    # Copy only the 4 required release SFML DLLs next to executable on Windows
    if(EXISTS "${LOCAL_SFML_DIR}/bin")
        foreach(SFML_DLL sfml-graphics-3.dll sfml-window-3.dll sfml-system-3.dll sfml-audio-3.dll)
            if(EXISTS "${LOCAL_SFML_DIR}/bin/${SFML_DLL}")
                add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${LOCAL_SFML_DIR}/bin/${SFML_DLL}"
                        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${SFML_DLL}"
                )
            endif()
        endforeach()
    endif()
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
