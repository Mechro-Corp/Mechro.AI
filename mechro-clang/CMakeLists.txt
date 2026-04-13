cmake_minimum_required(VERSION 3.20)
project(mechro_server)
set(CMAKE_CXX_STANDARD 17)

find_package(CURL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

# Adjust this path to where you cloned Crow
set(CROW_INCLUDE_DIR "C:/crow-src/include" CACHE PATH "Crow include directory")

include_directories(
    ${CROW_INCLUDE_DIR}
    ${CURL_INCLUDE_DIRS}
)

add_executable(mechro_server main.cpp)

target_compile_definitions(mechro_server PRIVATE CROW_ENABLE_SSL _WIN32_WINNT=0x0A00)

target_link_libraries(mechro_server
    CURL::libcurl
    OpenSSL::SSL
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    ws2_32
    mswsock
)

install(TARGETS mechro_server DESTINATION bin)
