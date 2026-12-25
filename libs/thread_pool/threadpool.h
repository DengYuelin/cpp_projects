//
// Created by yuelin on 11/14/19.
//

#ifndef MULTITHREAD_THREADPOOL_H
#define MULTITHREAD_THREADPOOL_H

#include <condition_variable>
#include <cstddef>
#include <future>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

class ThreadPool {
 public:
  using Task = std::packaged_task<void()>;

  explicit ThreadPool(std::size_t numThreads) {
    if (numThreads == 0)
      throw std::invalid_argument("ThreadPool needs at least one thread");

    try {
      start(numThreads);
    } catch (...) {
      // If a thread could not start, join the ones already created.
      stop();
      throw;
    }
  }

  ~ThreadPool() {
    stop();
  }

  void enqueue(Task task) {
    if (!task.valid())
      throw std::invalid_argument("Cannot enqueue an empty packaged task");

    {
      std::lock_guard<std::mutex> lock{mEventMutex};
      mTasks.emplace(std::move(task));
      ++mUnfinished;
    }
    mEventVar.notify_one();
  }

  // The future carries the lambda's return value or exception to the caller.
  template <class T>
  auto enqueue(T task) -> std::future<decltype(task())> {
    std::packaged_task<decltype(task())()> wrapper(std::move(task));
    auto result = wrapper.get_future();
    // The wrapper stores the result, so the queue only needs void tasks.
    enqueue(Task(std::move(wrapper)));
    return result;
  }

  // A worker may have taken the last task and still be working on it.
  bool queueEmpty() {
    std::lock_guard<std::mutex> lock{mEventMutex};
    return mTasks.empty();
  }

  // Wait for queued and running tasks. Keep the workers for the next batch.
  void wait() {
    std::unique_lock<std::mutex> lock{mEventMutex};
    mIdleVar.wait(lock, [this] { return mUnfinished == 0; });
  }

 private:
  std::vector<std::thread> mThreads;

  std::condition_variable mEventVar;
  std::condition_variable mIdleVar;

  std::mutex mEventMutex;
  bool mStopping = false;
  std::size_t mUnfinished = 0;  // queued + running, protected by mEventMutex

  std::queue<Task> mTasks;

  void start(std::size_t numThreads) {
    for (std::size_t i = 0; i < numThreads; ++i) {
      mThreads.emplace_back([this] {
        while (true) {
          Task task;

          {
            std::unique_lock<std::mutex> lock{mEventMutex};

            mEventVar.wait(lock,
                           [this] { return mStopping || !mTasks.empty(); });

            // Finish all queued tasks before the worker exits.
            if (mStopping && mTasks.empty()) break;

            task = std::move(mTasks.front());
            mTasks.pop();
          }

          // Release the queue lock so other threads can take tasks in parallel.
          task();

          {
            std::lock_guard<std::mutex> lock{mEventMutex};
            --mUnfinished;
            if (mUnfinished == 0) mIdleVar.notify_all();
          }
        }
      });
    }
  }

  void stop() noexcept {
    {
      std::lock_guard<std::mutex> lock{mEventMutex};
      mStopping = true;
    }

    mEventVar.notify_all();

    for (auto& thread : mThreads) {
      thread.join();
    }
  }
};

#endif  // MULTITHREAD_THREADPOOL_H
