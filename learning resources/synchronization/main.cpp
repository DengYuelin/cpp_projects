#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>

int main() {
  std::mutex mutex;
  std::condition_variable changed;
  bool ready = false;
  int reading = 0;

  std::thread sensor([&] {
    // Publish the value and its ready flag together under one lock.
    {
      std::lock_guard<std::mutex> lock(mutex);
      reading = 42;
      ready = true;
    }
    changed.notify_one();
  });

  int received = 0;
  {
    std::unique_lock<std::mutex> lock(mutex);
    // If the sensor already finished, the predicate is true immediately.
    // Otherwise wait releases the mutex and reacquires it before returning.
    changed.wait(lock, [&] { return ready; });
    received = reading;
  }

  sensor.join();
  std::cout << "Received " << received << " after the ready flag was set"
            << std::endl;
  return received == 42 ? 0 : 1;
}
