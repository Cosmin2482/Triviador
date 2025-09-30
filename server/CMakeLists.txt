cmake_minimum_required(VERSION 3.16)
project(triviador_server CXX)
set(CMAKE_CXX_STANDARD 20)
find_package(Boost REQUIRED COMPONENTS system)
# nlohmann/json via package manager (e.g., vcpkg) or system install
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(triviador_server
  main.cpp
  Lobby.cpp
  GameSession.cpp
  QuestionRepository.cpp
)
target_include_directories(triviador_server PRIVATE ../shared)
target_link_libraries(triviador_server PRIVATE Boost::system nlohmann_json::nlohmann_json)
