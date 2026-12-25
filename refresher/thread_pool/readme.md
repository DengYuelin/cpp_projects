# Thread pools

Both examples call the same [function1](workload.h). Each task runs a division loop and saves a string with the task number, step count and worker ID. Start with six workers and 50 tasks. Change `THREAD_NUM` and `CYCLE` in one place to repeat the experiment.

## Run the examples

After [configuring CMake](../../readme.md#build-from-the-repository-root), run these commands from the repository root.

### Windows with MinGW-w64

```powershell
cmake --build build/mingw --target thread_pool bs_thread_pool
./build/mingw/refresher/thread_pool/thread_pool.exe
./build/mingw/refresher/bs_thread_pool/bs_thread_pool.exe
```

### Ubuntu or WSL

```sh
cmake --build build/linux --target thread_pool bs_thread_pool
./build/linux/refresher/thread_pool/thread_pool
./build/linux/refresher/bs_thread_pool/bs_thread_pool
```

## Follow one task

The [classic example](main.cpp) runs a batch using `std::bind` and `std::packaged_task`, runs the calculation on the main thread, then reuses the workers with a C++14 lambda. Compare these two ways to pass the same data.

```cpp
std::packaged_task<void()> ta(
    std::bind(function1, i, std::move(stra), std::ref(strb[i])));
pool.enqueue(std::move(ta));
```

```cpp
pool.enqueue([i, stra = std::move(stra), &strb] {
  function1(i, stra, strb[i]);
});
```

Each task owns its input string. Copying `i` gives the task its own index even if the loop has already advanced. Each worker writes to a different output element. The output array is declared before the pool so it stays alive until the pool joins its threads.

Open [threadpool.h](../../libs/thread_pool/threadpool.h) and follow the call to `enqueue()`.

1. The submitting thread adds the task to a FIFO queue, increments `mUnfinished` and wakes one worker.
2. The worker takes the task while holding the mutex. It releases the mutex before running the task so other workers can take work.
3. The last worker to finish brings `mUnfinished` back to zero and wakes callers of `wait()`.

An empty queue can still have a running task. Use `pool.wait()` from the main thread before reading the batch. Calling it from a worker in the same pool would make that worker wait for itself. Use a future's `get()` when you need the return value or want to catch an exception from one task.

## Compare the libraries

The [C++17 comparison](../bs_thread_pool/main.cpp) builds both implementations into one executable. In `submit()`, `if constexpr` selects the correct call at compile time. Only the branch for the current pool type is compiled.

| Operation | Local pool | BS::thread_pool |
| --- | --- | --- |
| Start six workers | `ThreadPool pool(6)` | `BS::thread_pool pool(6)` |
| Submit one callable | `pool.enqueue(fn)` | `pool.submit_task(fn)` |
| Wait for a batch and keep the workers | `pool.wait()` | `pool.wait()` |

Both pools get one job per input. The comparison leaves out `detach_loop()` because that can group several inputs into one job. The [BS::thread_pool v5.1.0 header](../../libs/bs_thread_pool/BS_thread_pool.hpp) and its [MIT license](../../libs/bs_thread_pool/LICENSE.txt) come from [Barak Shoshany's project](https://github.com/bshoshany/thread-pool/tree/v5.1.0).

Use a Release build and run Windows and WSL separately. The program warms up once, then measures ten batches per row, alternating which pool goes first. Time includes input preparation, queueing, computation and string formatting. Worker creation, validation and printing are outside the timer.

Compare the median times in milliseconds for the two `std::bind` rows, then the two lambda rows. Divide the single-thread median by a pool's median for its speedup. If the difference is smaller than the run-to-run spread, repeat the experiment before picking a winner.

Try one worker first, then six. What changes if you make the loop shorter while increasing the task count? Smaller jobs make queue and synchronization costs easier to see.

## Check correctness

Build all targets first. With the default `BUILD_TESTING=ON`, run CTest inside the build directory.

```powershell
cmake --build build/mingw
Push-Location build/mingw
ctest --output-on-failure
Pop-Location
```

```sh
cmake --build build/linux
(cd build/linux && ctest --output-on-failure)
```

The [pool test](threadpool_test.cpp) holds a worker after it has emptied the queue and checks that `wait()` still blocks. It also checks futures, reuse and shutdown. The comparison checks each result against the single-thread calculation, allowing different worker IDs. No test requires one library to be faster.
