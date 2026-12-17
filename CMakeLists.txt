
cmake_minimum_required(VERSION 3.20)

project(MyGit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OPENSSL_ROOT_DIR "C:/msys64/ucrt64")
set(OPENSSL_INCLUDE_DIR "C:/msys64/ucrt64/include")

find_package(OpenSSL REQUIRED)

add_executable(MyGit
    test/hasher_test.cpp
    src/algorithms/Hasher.cpp
)

target_include_directories(MyGit PRIVATE
    src/algorithms
)

target_link_libraries(MyGit PRIVATE
    OpenSSL::Crypto
)
