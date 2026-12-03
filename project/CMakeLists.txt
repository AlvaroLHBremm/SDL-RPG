cmake_minimum_required(VERSION 3.21)

project(MyGame
    VERSION 0.1
    DESCRIPTION "My SDL3 game"
    LANGUAGES CXX
)

list(PREPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


find_package( SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared )
find_package( SDL3_image REQUIRED CONFIG )
find_package( SDL3_ttf REQUIRED CONFIG )


add_executable( ${PROJECT_NAME}
    mainHeader.h
    tag_log.h
    main.cpp
    GameEngine.h
    GameEngine.cpp
    character.h
    character.cpp
    GraphicUserInterface.h
    GraphicUserInterface.cpp
    TileMap.h
    TileMap.cpp
)

target_link_libraries( ${PROJECT_NAME} PRIVATE
    SDL3::SDL3-shared
    SDL3_image::SDL3_image-shared
    SDL3_ttf::SDL3_ttf-shared
)

if(WIN32)
    add_custom_command(
        TARGET ${PROJECT_NAME}
        POST_BUILD

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3_image::SDL3_image-shared>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>

        VERBATIM
    )

endif()