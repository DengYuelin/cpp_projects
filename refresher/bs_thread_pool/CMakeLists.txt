add_executable(bs_thread_pool main.cpp)
target_compile_features(bs_thread_pool PRIVATE cxx_std_17)
target_link_libraries(bs_thread_pool PRIVATE threadpool)

# Use the same workload.h as the original thread_pool example.
target_include_directories(bs_thread_pool PRIVATE
  "${PROJECT_SOURCE_DIR}/libs/bs_thread_pool"
  "${PROJECT_SOURCE_DIR}/refresher/thread_pool")

if(BUILD_TESTING)
  add_test(NAME bs_thread_pool_example COMMAND bs_thread_pool)
  set_tests_properties(bs_thread_pool_example PROPERTIES TIMEOUT 60)
endif()
