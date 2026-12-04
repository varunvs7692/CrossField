cmake_minimum_required(VERSION 3.22.1)

project("game")

add_library(game SHARED
        jni_bridge.cpp
        LauKataKatiGameLogic.cpp
        BotPlayer.cpp)

target_link_libraries(game
        android
        log)
