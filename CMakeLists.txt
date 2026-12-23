cmake_minimum_required(VERSION 3.16)
project(BankingManagementSystem VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Everything except main() lives in a library so the tests can link against it.
add_library(bankcore
  src/money.cpp
  src/account.cpp
  src/validation.cpp
  src/bank.cpp
  src/storage.cpp
  src/demo.cpp
  src/cli.cpp
)
target_include_directories(bankcore PUBLIC include PRIVATE src)
if(MSVC)
  target_compile_options(bankcore PUBLIC /W4 /permissive-)
  # localtime() is fine here; we're single-threaded.
  target_compile_definitions(bankcore PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(bankcore PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(bank src/main.cpp)
target_link_libraries(bank PRIVATE bankcore)

include(CTest)
if(BUILD_TESTING)
  foreach(suite money customers accounts storage demo cli)
    add_executable(test_${suite} tests/test_${suite}.cpp)
    target_link_libraries(test_${suite} PRIVATE bankcore)
    add_test(NAME ${suite} COMMAND test_${suite})
  endforeach()
endif()
