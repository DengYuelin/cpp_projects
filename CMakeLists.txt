cmake_minimum_required(VERSION 3.15.0)
project(cpp_projects LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)
find_package(Threads REQUIRED)

add_subdirectory(refresher/hello_world)
add_subdirectory(refresher/eigen)
add_subdirectory(refresher/progress_bar)
add_subdirectory(refresher/terminal_args)
add_subdirectory(refresher/vector)

# Keep the C++11 examples available on older compilers.
if("cxx_std_14" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
  add_subdirectory(libs/thread_pool)
  add_subdirectory(refresher/thread_pool)
endif()
if("cxx_std_17" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
  add_subdirectory(refresher/bs_thread_pool)
endif()

add_subdirectory("learning resources" learning)
