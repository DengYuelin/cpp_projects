#include "threadpool_lambda.h"
#include "threadpool.h"
#include <atomic>
#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
#include <utility>

int main() {
  try {
    ThreadPool empty(0);
    std::cerr << "A pool with no workers was created" << std::endl;
    return 1;
  } catch (const std::invalid_argument&) {
  }

  // Hold the only worker after it has taken the last task off the queue.
  std::promise<void> started, release;
  auto running = started.get_future();
  auto gate = release.get_future();
  ThreadPool pool(1);
  pool.enqueue([&] {
    started.set_value();
    gate.wait();
  });
  running.wait();
  bool empty = pool.queueEmpty();
  auto waiter = std::async(std::launch::async, [&] { pool.wait(); });
  auto status = waiter.wait_for(std::chrono::milliseconds(50));
  release.set_value();
  waiter.get();
  if (!empty || status != std::future_status::timeout) {
    std::cerr << "An empty queue can still have a running task" << std::endl;
    return 1;
  }

  // The future reports the exception. The worker can run the next task.
  auto result = pool.enqueue([] { throw std::runtime_error("task failed"); });
  try {
    result.get();
    std::cerr << "The task exception was lost" << std::endl;
    return 1;
  } catch (const std::runtime_error&) {
  }

  auto answer = pool.enqueue([] { return 42; });
  if (answer.get() != 42) {
    std::cerr << "Wrong lambda result" << std::endl;
    return 1;
  }

  std::atomic<int> count{0};
  ThreadPool::Task task([&] { ++count; });
  auto done = task.get_future();
  pool.enqueue(std::move(task));
  pool.wait();
  done.get();

  // Leaving scope must finish all queued tasks even without an explicit wait().
  {
    ThreadPool workers(4);
    for (int i = 0; i < 100; ++i) workers.enqueue([&] { ++count; });
  }
  if (count != 101) {
    std::cerr << "Tasks were lost or repeated" << std::endl;
    return 1;
  }
  return 0;
}
