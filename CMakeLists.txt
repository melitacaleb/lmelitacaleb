cmake_minimum_required(VERSION 3.16)
project(motorist_system_cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- Header-only dependencies, pulled at configure time ---
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_Declare(
    inja
    GIT_REPOSITORY https://github.com/pantor/inja.git
    GIT_TAG v3.4.0
)
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(INJA_USE_EMBEDDED_JSON OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(httplib json inja)

# --- System dependencies (installed via apt in the Docker build stage) ---
find_package(PostgreSQL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

# libpqxx has no standard CMake config on all distros, so locate manually
find_library(PQXX_LIB pqxx REQUIRED)
find_path(PQXX_INCLUDE_DIR pqxx/pqxx PATH_SUFFIXES "" REQUIRED)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(motorist_server ${APP_SOURCES})

target_include_directories(motorist_server PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${PostgreSQL_INCLUDE_DIRS}
)

target_link_libraries(motorist_server PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
    $<IF:$<TARGET_EXISTS:pantor::inja>,pantor::inja,inja>
    ${PQXX_LIB}
    ${PostgreSQL_LIBRARIES}
    OpenSSL::Crypto
    Threads::Threads
)

# Make the views/ and public/ directories available next to the binary
add_custom_command(TARGET motorist_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/views $<TARGET_FILE_DIR:motorist_server>/views
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/public $<TARGET_FILE_DIR:motorist_server>/public
)
