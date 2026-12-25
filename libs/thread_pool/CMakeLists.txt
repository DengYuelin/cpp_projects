# This library only contains headers. Both examples use the same pool.
add_library(threadpool INTERFACE)
target_include_directories(threadpool INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(threadpool INTERFACE cxx_std_14)
target_link_libraries(threadpool INTERFACE Threads::Threads)
