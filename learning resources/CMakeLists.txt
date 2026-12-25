# Build all lessons together, or use a single target such as learn_ownership.
add_custom_target(learning_examples)
function(add_lesson name)
  add_executable(learn_${name} ${name}/main.cpp)
  add_dependencies(learning_examples learn_${name})
  if(BUILD_TESTING)
    add_test(NAME learn_${name} COMMAND learn_${name})
    set_tests_properties(learn_${name} PROPERTIES LABELS learning TIMEOUT 10)
  endif()
endfunction()

add_lesson(references)
add_lesson(conversions)
add_lesson(synchronization)
target_link_libraries(learn_synchronization PRIVATE Threads::Threads)

if(TARGET threadpool)
  set(CMAKE_CXX_STANDARD 14)
  add_lesson(ownership)
  add_lesson(captures)
  add_lesson(completion)
  target_link_libraries(learn_completion PRIVATE threadpool)
endif()

# A compiler may accept the language mode before its library has the headers.
include(CheckCXXSourceCompiles)
if("cxx_std_20" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
  set(CMAKE_CXX_STANDARD 20)
  check_cxx_source_compiles("
    #include <algorithm>
    #include <span>
    int main() { std::span<const int> s; std::ranges::max_element(s); }
  " HAVE_SPAN_AND_RANGES)
endif()
if(HAVE_SPAN_AND_RANGES)
  add_lesson(views)
else()
  message(STATUS "Skipping learn_views. Requires C++20 span and ranges.")
endif()

if("cxx_std_23" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
  set(CMAKE_CXX_STANDARD 23)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  # Older CMake versions (including 3.18 on Windows) do not know C++23.
  unset(CMAKE_CXX_STANDARD)
  set(CMAKE_REQUIRED_FLAGS "-std=c++23")
endif()
check_cxx_source_compiles("
  #include <expected>
  int main() { std::expected<int, int> n(6); return *n; }
" HAVE_STD_EXPECTED)
if(HAVE_STD_EXPECTED)
  add_lesson(errors)
  if(NOT "cxx_std_23" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
    target_compile_options(learn_errors PRIVATE -std=c++23)
  endif()
else()
  message(STATUS "Skipping learn_errors. Requires C++23 std::expected.")
endif()
