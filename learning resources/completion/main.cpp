#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
#include "threadpool.h"

int main() {
  std::promise<void> started;
  auto running = started.get_future();
  ThreadPool pool(1);

  // The worker signals when it starts. Main decides when it may finish.
  std::promise<void> release;
  auto task = pool.enqueue([&started, gate = release.get_future()] {
    started.set_value();
    gate.wait();
  });

  running.get();
  const bool empty = pool.queueEmpty();
  // A zero timeout checks readiness immediately, without sleeping.
  const auto poll = std::chrono::milliseconds(0);
  const bool ready = task.wait_for(poll) == std::future_status::ready;

  // Open the gate before waiting or returning. The pool joins on destruction.
  release.set_value();
  pool.wait();
  const bool finished = task.wait_for(poll) == std::future_status::ready;
  task.get();

  std::cout << std::boolalpha
            << "While blocked    queueEmpty() = " << empty
            << ", task ready = " << ready << '\n'
            << "After wait()     task ready = " << finished << '\n';
  if (!empty || ready || !finished) {
    std::cerr << "Unexpected task completion state\n";
    return 1;
  }

  // wait() covers the batch. get() reports the outcome of one task.
  auto failed = pool.enqueue([] { throw std::runtime_error("task failed"); });
  pool.wait();
  std::cout << "Throwing task    wait() returned normally\n";
  try {
    failed.get();
    std::cerr << "Expected get() to rethrow the task exception\n";
    return 1;
  } catch (const std::runtime_error& error) {
    std::cout << "                 get() rethrew \"" << error.what() << "\"\n";
  }

  // The same worker can still run another task after the exception.
  auto next = pool.enqueue([] { return 42; });
  const int answer = next.get();
  std::cout << "Next task        get() returned " << answer << '\n';
  return answer == 42 ? 0 : 1;
}
