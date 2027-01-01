cmake_minimum_required(VERSION 3.20)
project(SOLARIA_ENGINELESS LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(solaria_core engine/core/game_world.cpp)
target_include_directories(solaria_core PUBLIC engine/core)

if(WIN32)
  add_executable(SOLARIA WIN32 platform/windows/main.cpp)
  target_link_libraries(SOLARIA PRIVATE solaria_core user32 gdi32)
endif()
