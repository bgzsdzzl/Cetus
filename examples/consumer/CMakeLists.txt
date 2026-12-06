cmake_minimum_required(VERSION 3.25)
project(cetus_consumer LANGUAGES C CXX)

find_package(cetus 3.0 REQUIRED CONFIG)

add_executable(cetus_consumer main.cpp)
target_link_libraries(cetus_consumer PRIVATE cetus::cetus)
