cmake_minimum_required(VERSION 3.10)
project(mygit)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


file(GLOB_RECURSE SOURCES
    "src/core/*.cpp"
    "src/storage/*.cpp"
    "src/service/*.cpp"
    "src/view/*.cpp"
    "src/algorithms/*.cpp"
    "src/datastructures/*.cpp"
    "src/main.cpp"
)

add_executable(mygit ${SOURCES}
        src/datastructures/MyTrie.h)


target_include_directories(mygit PRIVATE src)

# OpenSSL
find_package(OpenSSL REQUIRED)
target_link_libraries(mygit PRIVATE OpenSSL::SSL OpenSSL::Crypto)

find_package(CURL REQUIRED)
target_link_libraries(mygit PRIVATE CURL::libcurl)