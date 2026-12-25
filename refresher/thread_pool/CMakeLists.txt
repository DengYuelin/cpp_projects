add_executable(thread_pool main.cpp)
target_link_libraries(thread_pool PRIVATE threadpool)

if(BUILD_TESTING)
  add_executable(thread_pool_test threadpool_test.cpp)
  target_link_libraries(thread_pool_test PRIVATE threadpool)
  add_test(NAME thread_pool_test COMMAND thread_pool_test)
  set_tests_properties(thread_pool_test PROPERTIES TIMEOUT 15)
endif()
