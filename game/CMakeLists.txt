cmake_minimum_required(VERSION 3.25)

add_executable(Game
        src/main.cpp
        src/DemoAudioConfig.h
        src/DemoAIOverlay.h
        src/DemoEnemies.h
        src/AudioDemoController.cpp
        src/AudioDemoController.h
        src/PlatformerMovement.h
        src/TweenDemoController.h
)

add_custom_command(TARGET Game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Game>/assets"
        COMMENT "Copying game/assets to $<TARGET_FILE_DIR:Game>/assets"
)

add_custom_command(TARGET Game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Game>/assets"
        COMMENT "Copying game/assets to $<TARGET_FILE_DIR:Game>/assets"
)

target_link_libraries(Game PRIVATE engine)
target_include_directories(Game PRIVATE ${PROJECT_SOURCE_DIR}/engine/src)

target_link_libraries(Game PRIVATE
        project_sanitizers
        project_warnings
)
