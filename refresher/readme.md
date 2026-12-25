# C++ refresher

Start with the [build instructions](../readme.md#build-from-the-repository-root). Run all commands from the repository root, even when you only want to rebuild one example.

## Try the examples

### Pass arguments to a program

[terminal_args](terminal_args/main.cpp) prints the arguments twice. The first loop reads `argv` by index. The second uses a range-based loop over a vector of strings.

```powershell
./build/mingw/refresher/terminal_args/terminal_args.exe alpha "two words"
```

```sh
./build/linux/refresher/terminal_args/terminal_args alpha "two words"
```

Expect three entries in each pass. The first entry is the program name. Remove the quotes and predict what happens to `argc`.

### Compare a copy with a reference

[vector_test](vector/main.cpp) takes the first five elements of `int_vec`. The end index is excluded. Setting the copied integers in `sub_vec` to zero leaves the original vector unchanged. Assigning through `ref_sub_vec[i].get()` changes the original.

Try changing `item.get() = 0` to `item.get() = -1`. Which of the last two lines changes? Avoid growing `int_vec` while the wrappers are in use. Reallocation would invalidate their references.

### Follow a task through the queue

Read the [classic pool](thread_pool/main.cpp) first. Find where the input string is moved into the task, where the worker writes its output and where the main thread waits. Then use the [comparison](bs_thread_pool/main.cpp) to run the same tasks with BS::thread_pool. The [walkthrough](thread_pool/readme.md) explains the C++14 and C++17 features and the timing table.

## Optional libraries

CMake checks these when you configure. A missing dependency skips just its example. After adding headers, rerun the configure command for your platform.

### Eigen

The [matrix example](eigen/main.cpp) uses the headers in the repository's Eigen submodule. To populate it after a normal clone, run this once.

```sh
git submodule update --init -- libs/eigen
```

If the submodule is empty, CMake looks for an installed Eigen3 package instead. For a nonstandard location, append `-DEigen3_DIR="path/to/the/directory/containing/Eigen3Config.cmake"` to the configure command. Build the target named `myeigen`.

Watch what happens when the matrix changes from 2 by 2 to 2 by 3. [Eigen's resizing guide](https://libeigen.gitlab.io/eigen/docs-nightly/group__TutorialMatrixClass.html#TutorialMatrixResize) explains why the program explicitly initializes the new entries. At the end, multiplying the matrix by its inverse should give the identity matrix up to rounding.

### Progress bar

The [terminal example](progress_bar/main.cpp) uses the headers from [indicators](https://github.com/p-ranav/indicators). If CMake cannot locate them, append `-DINDICATORS_INCLUDE_DIR="path/to/indicators/include"` to the configure command. That directory must contain `indicators/progress_bar.hpp` and `indicators/cursor_control.hpp`.

Build the `progress_bar` target and run it in a terminal. Change the 100 ms sleep interval to see how it affects the estimated time remaining.
