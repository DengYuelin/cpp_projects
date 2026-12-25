# C++ Projects

I use this repository to revisit C++ one small program at a time. Each example has its own `main.cpp` and CMake target. Start with [Hello World](refresher/hello_world/main.cpp), or go straight to the [thread pool comparison](refresher/thread_pool/readme.md).

**Short on time?** Try [Modern C++ for reviewing AI-generated code](learning%20resources/readme.md). The 15-, 30- and 60-minute routes use these examples to practice spotting lifetime bugs, lost errors and changes in numerical behavior.

For new material, [run the eight learning exercises](learning%20resources/readme.md#run-the-lessons) in `learning resources/`. Build them together with the `learning_examples` target. The `refresher/` directory holds the earlier examples.

## Find an example

| Source | CMake target | What to look for |
| --- | --- | --- |
| [Hello World](refresher/hello_world/main.cpp) | `hello_world` | Build and run a first program |
| [Terminal arguments](refresher/terminal_args/main.cpp) | `terminal_args` | Convert `argv` to strings and iterate over them |
| [Vectors](refresher/vector/main.cpp) | `vector_test` | Compare copied elements with references to the original vector |
| [Eigen](refresher/eigen/main.cpp) | `myeigen` | Resize matrices, work with blocks and check an inverse |
| [Progress bar](refresher/progress_bar/main.cpp) | `progress_bar` | Update a terminal display while a thread waits |
| [Classic thread pool](refresher/thread_pool/main.cpp) | `thread_pool` | Follow a task from a queue to a worker and compare `std::bind` with a lambda |
| [BS::thread_pool](refresher/bs_thread_pool/main.cpp) | `bs_thread_pool` | Run the same calculation on two pools and check every result |

The original examples use C++11 features such as range-based loops and `std::reference_wrapper`. The classic pool example uses C++14 move capture. The comparison uses C++17 `if constexpr` to select the submission call. CMake enables each thread pool example when the compiler supports its standard.

## Build from the repository root

Use CMake 3.15 or newer. The commands below use separate build directories so Windows and WSL can share one checkout. Both thread pool implementations are in [libs/](libs/) and build offline.

### Windows with MinGW-w64 and PowerShell

Use a MinGW-w64 compiler with C++ thread support and `mingw32-make` on `PATH`. Run `where.exe g++` to check which compiler Windows finds first.

```powershell
cmake -S . -B build/mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build/mingw --parallel
./build/mingw/refresher/hello_world/hello_world.exe
./build/mingw/refresher/bs_thread_pool/bs_thread_pool.exe
```

### Ubuntu or WSL

The commands use GCC, CMake and Ninja. On Ubuntu the packages are `g++`, `cmake` and `ninja-build`.

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
./build/linux/refresher/hello_world/hello_world
./build/linux/refresher/bs_thread_pool/bs_thread_pool
```

To rebuild just one example, use its target name, for example `cmake --build build/linux --target vector_test`. The executable lives under the **folder name**, so this one runs as `./build/linux/refresher/vector/vector_test`.

## Where to go next

- Try the [refresher exercises](refresher/readme.md) and learn how to enable Eigen and indicators. CMake skips those two examples when their headers are unavailable.
- Follow the [thread pool walkthrough](refresher/thread_pool/readme.md) to see how the queue works, why an empty queue can still have a running task, and how to compare timings on both platforms.
