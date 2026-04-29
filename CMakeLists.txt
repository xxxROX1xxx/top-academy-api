cmake_minimum_required(VERSION 3.16)
project(top_academy_api LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find packages
find_package(CURL REQUIRED)

# nlohmann_json (header-only, will download if not found)
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

# Source files
add_executable(top_academy_api
    src/main.cpp
    src/api.cpp
    src/config.cpp
)

target_include_directories(top_academy_api PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CURL_INCLUDE_DIRS}
)

target_link_libraries(top_academy_api PRIVATE
    ${CURL_LIBRARIES}
    nlohmann_json::nlohmann_json
)
