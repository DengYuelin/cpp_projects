# Modern C++ for reviewing AI-generated code

*Reviewed 25 December 2026 · Windows MinGW-w64 GCC 16.2 and Ubuntu WSL GCC 13.3*

**Start with ownership, lifetime and failure paths.** An assistant can write a loop in seconds. A reviewer still has to decide whether the loop changes the right object, whether the data survives until the last read, and what the caller sees when a task fails.

I let the assistant draft boilerplate, list overloads and suggest tests. I choose the expected result, trace ownership across the change and decide whether the evidence justifies merging it. If I cannot explain why a test should pass without reading the implementation, I need a clearer requirement.

For new practice, use **C++17 for everyday reading, C++20 for views and constraints, and selected C++23 library features**. Give C++11 ownership and concurrency rules priority over new syntax. [What can wait](#what-can-wait) lists older idioms to recognize and advanced topics to defer.

## Pick a time budget

| Time available | What to do | Stop when you can… |
| --- | --- | --- |
| 15 minutes | [Copies and borrowed data](#copies-and-borrowed-data) and [the capture exercise](#work-that-runs-later) | Point to the owner of every value used by a queued task |
| 30 minutes | Also do [completion and failure](#completion-and-failure) and [the numerical review](#a-type-change-in-the-workload) | Explain how correct-looking tests can miss a wrong result |
| 60 minutes | Add [views and ranges](#views-and-ranges), [the parser](#errors-as-values) and [the review routine](#a-review-routine) | Produce one failing input, explain the cause and verify a fix |

Use the examples in this repository. Predict the outcome before opening an answer. Some proposed edits are deliberately unsafe. Review those on paper.

## Copies and borrowed data

Open [the vector example](../refresher/vector/main.cpp). It stores five copies in `sub_vec` and five references to the original integers in `ref_sub_vec`.

**Review this edit.** An assistant replaces the loop that clears `sub_vec` with the first loop below. Which lines change the original vector?

```cpp
for (auto value : sub_vec) value = 0;
for (auto& value : sub_vec) value = 0;
for (auto ref : ref_sub_vec) ref.get() = 0;
```

<details>
<summary>Answer and a follow-up question</summary>

Only the third line changes `int_vec`. The first assigns to temporary copies of integers. The second writes to the independent vector. The third copies a wrapper that still points to the original integer.

Now imagine a `push_back()` on `int_vec` before that third loop. If the vector reallocates, every wrapper points into expired storage. Rebuild the wrappers after growth or keep indices and look up the elements when needed. Indices also need rechecking after erases or reordering. [Vector invalidation rules](https://eel.is/c++draft/vector.capacity)

</details>

**Learn RAII first.** RAII stands for *Resource Acquisition Is Initialization*. An object takes responsibility for a resource. Its destructor releases the resource when the object goes out of scope, even during exception unwinding.

In [the pool](../libs/thread_pool/threadpool.h), find the braces around the queue lock. Moving `task()` inside those braces would hold the lock throughout arbitrary user code. Other workers would have to wait, and a task trying to enqueue more work could deadlock.

Prefer a value such as `std::vector` for owned data. Use `std::unique_ptr` for exclusive ownership when you need a separately allocated object. Ask who genuinely shares lifetime before accepting `std::shared_ptr`. Sharing ownership does **not** synchronize access to the object. [C++ Core Guidelines on resources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-resource)

## Work that runs later

Read the C++14 capture in [the classic pool demo](../refresher/thread_pool/main.cpp).

```cpp
pool.enqueue([i, stra = std::move(stra), &strb] {
  function1(i, stra, strb[i]);
});
```

**Review this edit.** The suggested replacement is `[&]` to avoid copying data. Would you accept it?

<details>
<summary>Trace the lifetime of each name</summary>

Reject it. The loop changes `i` while a worker could read it. Each iteration's `stra` is destroyed at the end of the iteration. A queued task may start much later.

The original copies the index. `std::move` makes the string eligible to be moved from, and the capture constructs a string owned by the lambda. Do not assume the source string is empty afterward. The task borrows `strb`. Each task writes a distinct element, the main thread waits before reading, and the array is declared before the pool so the workers are joined before the array is destroyed.

In [the comparison](../refresher/bs_thread_pool/main.cpp), the parameter `std::string strb[]` is a pointer parameter. Capturing it by value copies the pointer. The caller still owns the array. [Lambda captures](https://eel.is/c++draft/expr.prim.lambda.capture) · [Moved-from standard library objects](https://eel.is/c++draft/lib.types.movedfrom)

</details>

## Completion and failure

Trace [the pool test](../refresher/thread_pool/threadpool_test.cpp) and [the comparison's runPool function](../refresher/bs_thread_pool/main.cpp). Decide whether each proposed simplification preserves behavior.

| Suggested edit | What goes wrong | Evidence to look for |
| --- | --- | --- |
| Poll `queueEmpty()` instead of calling `wait()` | The last task can still be writing after it leaves the queue. | The test uses a promise to hold the worker at that exact point. |
| Keep `wait()` and delete the `get()` loop | A task can finish by throwing. The pool is idle, but the error goes unobserved. | The throwing task's future rethrows on `get()`. The same worker can still return 42 on the next job. |
| Call `get()` immediately after every submission | Results can still be correct while work becomes serial. | Count how many tasks can be outstanding when the next submission starts. |

**Push back on a timing fix.** If an extra sleep makes a test pass, ask which operation guarantees the write is visible before the read. A delay supplies no such guarantee. A worker that calls `wait()` on its own pool is also waiting for itself. [Data races](https://eel.is/c++draft/intro.races) · [Futures](https://eel.is/c++draft/futures.unique.future)

## A type change in the workload

[The shared calculation](../refresher/thread_pool/workload.h) starts with `auto f = 1000000000 + taskid` and repeats `f /= 1.00001` until `f <= 1`. From the repository root, ask GCC to point out conversions without building an executable.

```sh
g++ -std=c++14 -pthread -Ilibs/thread_pool -Wall -Wextra -Wpedantic -Wconversion -Wshadow -fsyntax-only refresher/thread_pool/main.cpp
```

**Review this fix.** An assistant changes the initial literal to `1000000000.0` to silence the warning. Would the benchmark detect a change in the work?

<details>
<summary>Measured result on Windows and WSL</summary>

For task 0, I measured **978,764** iterations with the original integer and **2,072,337** with the double on both compilers. The integer assignment truncates the fractional part after each division. With a double, that fraction carries into the next iteration. [Floating to integer conversions](https://eel.is/c++draft/conv.fpint)

The comparison uses the same function for the serial reference and both pools. All three can agree even if the intended workload changed. If preserving the original workload matters, check the count for a known input separately. If the goal is a floating-point decay model, choose that explicitly and establish a new baseline. A cast that only hides the warning still needs a justification.

</details>

## Views and ranges

An assistant suggests returning `std::string_view` from a function that previously returned a string. Read this C++17 function without running it.

```cpp
std::string_view prefix(const std::string& name) {
  return name.substr(0, 3);
}
```

**Find the owner.** `std::string::substr()` constructs a temporary string here. The returned view dangles even if the caller's `name` is alive. Keep the return type `std::string` if the result must own its characters. If the caller can guarantee a stable backing string, take a `std::string_view` and use that view's `substr()`. A view of a temporary input still expires with that input. [String views](https://eel.is/c++draft/string.view)

C++20 `std::span` carries a pointer and a length for a contiguous sequence. It borrows the elements. A range algorithm can express the whole operation without manually pairing iterators.

```cpp
#include <algorithm>
#include <cassert>
#include <optional>
#include <span>

std::optional<int> peak(std::span<const int> samples) {
  if (samples.empty()) return std::nullopt;
  return *std::ranges::max_element(samples);
}

int main() {
  int data[] = {-7, -2, -9};
  assert(peak(data) == -2);
  assert(!peak({}));
}
```

**Why include an all-negative case?** A faulty maximum initialized to zero would pass many positive examples. The empty test checks a different promise. No samples means no result, and a measured zero is still a valid result. The function returns an integer by value so it survives the input. With a lazy range such as `views::filter`, also check when the predicate runs and which data it borrows. [Spans](https://eel.is/c++draft/views.span) · [Range adaptors](https://eel.is/c++draft/range.adaptors)

## Errors as values

Suppose [terminal_args](../refresher/terminal_args/main.cpp) grows a worker-count option. For this exercise, accept whole decimal counts from 1 through 64, with no trailing characters. This limit belongs to the exercise. The pool itself has no 64-worker limit.

Use C++17 `std::optional<T>` when absence explains the result. Use C++23 `std::expected<T, E>` when the caller must distinguish reasons for failure. Here the caller can explain whether the input has invalid syntax or falls outside the allowed range.

```cpp
#include <cassert>
#include <charconv>
#include <expected>
#include <string_view>
#include <system_error>

enum class Error { syntax, out_of_range };

std::expected<int, Error> workers(std::string_view s) {
  if (s.empty()) return std::unexpected(Error::syntax);
  int n = 0;
  const char* end = s.data() + s.size();
  auto [next, ec] = std::from_chars(s.data(), end, n);
  if (ec == std::errc::invalid_argument || next != end)
    return std::unexpected(Error::syntax);
  if (ec == std::errc::result_out_of_range || n < 1 || n > 64)
    return std::unexpected(Error::out_of_range);
  return n;
}

int main() {
  assert(workers("6") == 6);
  assert(workers("64") == 64);
  assert(workers("6ms") == std::unexpected(Error::syntax));
  assert(workers("") == std::unexpected(Error::syntax));
  assert(workers("-1") == std::unexpected(Error::out_of_range));
  assert(workers("0") == std::unexpected(Error::out_of_range));
  assert(workers("65") == std::unexpected(Error::out_of_range));
  assert(workers("9999999999999999999") == std::unexpected(Error::out_of_range));
}
```

**Try removing `next != end`.** Which assertion catches the regression? `std::from_chars` can parse the `6` in `"6ms"` successfully and stop at the `m`. The returned pointer tells you how much input was consumed. [Parsing contract](https://eel.is/c++draft/charconv.from.chars) · [Expected values](https://eel.is/c++draft/expected)

### Run both exercises

From the project root, run `cmake -E make_directory build` if needed. Save the two complete examples as `build/peak.cpp` and `build/workers.cpp`. Compile them with assertions enabled.

```sh
g++ -std=c++20 -g -Wall -Wextra -Wconversion build/peak.cpp -o build/peak
g++ -std=c++23 -g -Wall -Wextra -Wconversion build/workers.cpp -o build/workers
```

Run `./build/peak.exe` and `./build/workers.exe` in PowerShell, or `./build/peak` and `./build/workers` in WSL. Both should exit successfully without printing anything. These are standalone exercises. The repository's CMake targets keep their existing standards.

## What can wait

| Priority | Features and techniques | My decision for this repository |
| --- | --- | --- |
| Learn well | C++11–17 value and reference semantics, RAII, moves, locks, lambdas, futures, iterators, algorithms | These explain most of the bugs above. Learn to trace a small example by hand. |
| Read fluently | C++17 structured bindings, `optional`, `string_view`, `if constexpr` | Explain the parser's `auto [next, ec]` and the benchmark's [compile-time branch](../refresher/bs_thread_pool/main.cpp). Which submission call exists for each pool? |
| Practice next | C++20 `span`, ranges and concepts. C++23 `expected` | Trace borrowed data and errors through the two exercises. Read a `requires` clause to see which template arguments qualify. |
| Learn when managing workers | C++20 `jthread` and stop tokens | A joinable [jthread](https://eel.is/c++draft/thread.jthread.class) requests stop and joins on destruction. If the worker ignores the request or stays blocked, shutdown can still hang. |
| Recognize in older code | `std::bind`, raw owning pointers, hand-written cleanup, `std::enable_if` | For new code I usually prefer explicit lambda captures, RAII and, with C++20, constraints. A borrowed pointer, an ordinary loop or a managed `std::thread` can still be the clearest choice. |
| Defer until relevant | Writing coroutine machinery, building modules, advanced template tricks, lock-free algorithms, C++26 reflection | Study these when a real dependency uses them. For unfamiliar atomic or coroutine code, get a specialist review before approving it. |

**Skip for new code.** C++17 removed `std::auto_ptr` and `std::random_shuffle` from the standard. Use `std::unique_ptr` and `std::shuffle` with an explicit random engine. A compiler may still accept legacy names for compatibility. [Removal proposal](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4190.htm) · [GCC library status](https://gcc.gnu.org/onlinedocs/libstdc++/manual/status.html)

**Check the actual build target.** A language feature and a library header have separate support requirements. Check [GCC language support](https://gcc.gnu.org/projects/cxx-status.html) and [libstdc++ support](https://gcc.gnu.org/onlinedocs/libstdc++/manual/status.html) for both platforms. For example, GCC lists reflection for GCC 16 with an extra flag. The GCC 13 WSL build cannot share that code unchanged. Revisit this list when either toolchain changes.

## A review routine

1. **Write down the contract.** What should happen on an empty input, at the boundary, on failure and during shutdown? Pick an expected answer independently of the proposed implementation.
2. **Trace one value.** Find its type, owner, last valid use and every writer. Check whether a copy, move, reallocation or delayed callback changes the answer.
3. **Ask for a counterexample.** Have the assistant show the smallest input or thread schedule that would expose a mistake. Predict the outcome yourself, then check the test fails on a broken version and passes on the fix.
4. **Investigate the first disagreement.** Build with `-g -O0` and inspect the first wrong value in a debugger. For a crash use `bt` in [GDB](https://www.sourceware.org/gdb/current/onlinedocs/gdb.html/Backtrace.html). For a hang, pause execution and try `thread apply all bt` to see what each worker is waiting for.
5. **Verify the target platforms.** Run the [project tests](../refresher/thread_pool/readme.md#check-correctness) on each. Even basic types can differ. In these two environments `unsigned long` had 32 value bits on Windows and 64 in WSL. Check sizes and units before trusting a binary file or sensor packet.

For memory errors and undefined behavior, run this extra check in WSL from the repository root with `build/` present.

```sh
g++ -std=c++14 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Ilibs/thread_pool refresher/thread_pool/threadpool_test.cpp -o build/pool-check
./build/pool-check
```

For suspected races, use a separate build with `-fsanitize=thread` in place of `-fsanitize=address,undefined`. Sanitizers can only report problems they detect on the paths exercised. [GCC instrumentation options](https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html)

### A useful prompt for the next diff

> Explain which behavior changes and which must stay identical. Trace the lifetime of each borrowed value across callbacks. Give me one input or execution order that could break the change, the expected result and a small test. Separate what you ran from what you inferred. Wait for me to review the evidence before changing the code.
