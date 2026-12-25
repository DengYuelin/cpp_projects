#include <chrono>
#include <functional>
#include <future>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include "threadpool.h"
#include "workload.h"

int main() {
  // main thread number
  std::cout << "main thread ID:" << std::this_thread::get_id() << std::endl;
  std::cout << "number of cores/threads:" << std::thread::hardware_concurrency()
            << std::endl;
  std::cout << "---------------------starting thread pool-------------------"
            << std::endl;
  // Declare the output first so it outlives the workers.
  std::string strb[CYCLE];
  ThreadPool pool(THREAD_NUM);

  std::cout << "-----------------first multi thread section----------------"
            << std::endl;
  auto t1 = std::chrono::steady_clock::now();

  for (int i = 0; i < CYCLE; ++i) {
    // prepare data
    std::string stra = taskInput(i);

    // std::bind owns the input string and writes to just one output element.
    std::packaged_task<void()> ta(
        std::bind(function1, i, std::move(stra), std::ref(strb[i])));
    pool.enqueue(std::move(ta));
  }
  // An empty queue can still have running tasks. Wait for the writes to finish.
  pool.wait();
  auto t2 = std::chrono::steady_clock::now();
  double time_diff_sec = std::chrono::duration<double>(t2 - t1).count();
  std::cout << "Total Time multi thread: " << time_diff_sec << "s" << std::endl;

  // verify the result
  for (int i = 0; i < CYCLE; ++i) {
    std::cout << "from main: " << strb[i] << std::endl;
  }

  std::cout << "-----------------single thread section----------------"
            << std::endl;

  t1 = std::chrono::steady_clock::now();
  for (int i = 0; i < CYCLE; ++i) {
    // prepare data
    std::string stra = "Constant Data to main: " + std::to_string(i);

    function1(i, stra, strb[i]);
  }
  t2 = std::chrono::steady_clock::now();
  time_diff_sec = std::chrono::duration<double>(t2 - t1).count();
  std::cout << "Total Time single thread: " << time_diff_sec << "s"
            << std::endl;
  // verify the result
  for (int i = 0; i < CYCLE; ++i) {
    std::cout << "from main: " << strb[i] << std::endl;
  }

  std::cout << "-----------------second multi thread section----------------"
            << std::endl;
  t1 = std::chrono::steady_clock::now();
  for (int i = 0; i < CYCLE; ++i) {
    // C++14 move capture gives each lambda its own input and index.
    std::string stra = taskInput(i);
    pool.enqueue(
        [i, stra = std::move(stra), &strb] { function1(i, stra, strb[i]); });
  }
  pool.wait();
  t2 = std::chrono::steady_clock::now();
  time_diff_sec = std::chrono::duration<double>(t2 - t1).count();
  std::cout << "Total Time multi thread: " << time_diff_sec << "s" << std::endl;

  // verify the result
  for (int i = 0; i < CYCLE; ++i) {
    std::cout << "from main: " << strb[i] << std::endl;
  }
  return 0;
}
