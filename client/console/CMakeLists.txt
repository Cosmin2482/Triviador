cmake_minimum_required(VERSION 3.16)
project(triviador_client CXX)
set(CMAKE_CXX_STANDARD 20)
find_package(Boost REQUIRED COMPONENTS system)

add_executable(triviador_client
  main.cpp
)
target_include_directories(triviador_client PRIVATE ../../shared)
target_link_libraries(triviador_client PRIVATE Boost::system)
