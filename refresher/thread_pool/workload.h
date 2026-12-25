#ifndef MULTITHREAD_WORKLOAD_H
#define MULTITHREAD_WORKLOAD_H

#include <sstream>
#include <string>
#include <thread>

// Keep the two examples on the same workload when changing either number.
constexpr int CYCLE = 50;
constexpr int THREAD_NUM = 6;

inline std::string taskInput(int taskid) {
  return "Constant Data to thread: " + std::to_string(taskid);
}

// taskid and stra are inputs. Each task writes to its own strb.
inline void function1(int taskid, const std::string& stra, std::string& strb) {
  // Use the result of the loop so an optimized build still has work to do.
  auto f = 1000000000 + taskid;
  int steps = 0;
  while (f > 1) {
    f /= 1.00001;
    ++steps;
  }

  // Save one line per task. Printing from main keeps the lines in order.
  std::ostringstream output;
  output << stra << " and this is string b modified, steps:" << steps
         << "---this thread ID:" << std::this_thread::get_id();
  strb = output.str();
}

#endif  // MULTITHREAD_WORKLOAD_H
