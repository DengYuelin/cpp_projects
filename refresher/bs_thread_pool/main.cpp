#include <algorithm>
#include <chrono>
#include <functional>
#include <future>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "threadpool.h"
#include "workload.h"
// BS::thread_pool v5.1.0 by Barak Shoshany,
// https://github.com/bshoshany/thread-pool
#include "BS_thread_pool.hpp"

constexpr int RUNS = 10;
using Clock = std::chrono::steady_clock;

// C++17 selects the call for this pool at compile time.
template <class Pool, class Task>
std::future<void> submit(Pool& pool, Task task) {
  if constexpr (std::is_same_v<Pool, ThreadPool>)
    return pool.enqueue(std::move(task));
  else
    return pool.submit_task(std::move(task));
}

template <class Pool>
double runPool(Pool& pool, bool useBind, std::string strb[]) {
  std::future<void> result[CYCLE];
  auto t1 = Clock::now();
  for (int i = 0; i < CYCLE; ++i) {
    std::string stra = taskInput(i);
    if (useBind) {
      result[i] = submit(
          pool, std::bind(function1, i, std::move(stra), std::ref(strb[i])));
    } else {
      result[i] = submit(pool, [i, stra = std::move(stra), strb] {
        function1(i, stra, strb[i]);
      });
    }
  }
  // Wait for the whole batch before stopping the clock.
  pool.wait();
  auto t2 = Clock::now();

  // Check for task exceptions outside the timed section.
  for (auto& task : result) task.get();

  return std::chrono::duration<double, std::milli>(t2 - t1).count();
}

// Compare the input and step count. Worker IDs can change between runs.
bool checkResult(const std::string reference[], const std::string strb[]) {
  const std::string marker = "---this thread ID:";
  for (int i = 0; i < CYCLE; ++i) {
    auto pos = strb[i].find(marker);
    if (pos == std::string::npos || pos != reference[i].find(marker) ||
        strb[i].compare(0, pos, reference[i], 0, pos) != 0) {
      std::cerr << "Wrong output for task " << i << std::endl;
      return false;
    }
  }
  return true;
}

void printTime(const char* name, std::vector<double> times) {
  std::sort(times.begin(), times.end());
  auto n = times.size();
  double median = (times[(n - 1) / 2] + times[n / 2]) / 2;
  std::cout << std::left << std::setw(28) << name << std::right << std::setw(10)
            << median << std::setw(10) << times.front() << std::setw(10)
            << times.back() << std::endl;
}

int main() {
  // Create both pools once. The output buffers must outlive their workers.
  std::string reference[CYCLE], original[CYCLE], bs[CYCLE];
  ThreadPool pool(THREAD_NUM);
  BS::thread_pool bsPool(THREAD_NUM);

  std::vector<double> single, originalBind, originalLambda, bsBind, bsLambda;
  std::cout << CYCLE << " tasks, " << THREAD_NUM << " workers per pool, "
            << RUNS << " timed runs after one warm-up" << std::endl;

  for (int run = 0; run <= RUNS; ++run) {
    auto t1 = Clock::now();
    for (int i = 0; i < CYCLE; ++i) function1(i, taskInput(i), reference[i]);
    auto t2 = Clock::now();
    if (run > 0)
      single.push_back(
          std::chrono::duration<double, std::milli>(t2 - t1).count());

    for (bool useBind : {true, false}) {
      // Clear old results so a missed task cannot pass the next check.
      for (int i = 0; i < CYCLE; ++i) {
        original[i].clear();
        bs[i].clear();
      }

      // Alternate which pool runs first. Never time the pools concurrently.
      double originalTime, bsTime;
      if (run % 2 == 0) {
        originalTime = runPool(pool, useBind, original);
        bsTime = runPool(bsPool, useBind, bs);
      } else {
        bsTime = runPool(bsPool, useBind, bs);
        originalTime = runPool(pool, useBind, original);
      }

      if (!checkResult(reference, original) || !checkResult(reference, bs))
        return 1;

      // Run zero warms up the workers and is excluded from the summary.
      if (run > 0) {
        (useBind ? originalBind : originalLambda).push_back(originalTime);
        (useBind ? bsBind : bsLambda).push_back(bsTime);
      }
    }
  }

  std::cout << std::fixed << std::setprecision(2);
  std::cout << "Time per batch (ms)             Median       Min       Max"
            << std::endl;
  printTime("Single thread", single);
  printTime("ThreadPool (std::bind)", originalBind);
  printTime("BS::thread_pool (std::bind)", bsBind);
  printTime("ThreadPool (lambda)", originalLambda);
  printTime("BS::thread_pool (lambda)", bsLambda);
  return 0;
}
