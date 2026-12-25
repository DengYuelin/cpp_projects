#include <iostream>
#include <limits>

// The assignment back to T is what changes the result on each iteration.
template <class T>
int steps(T value, double divisor) {
  int count = 0;
  while (value > 1) {
    value = static_cast<T>(value / divisor);
    ++count;
  }
  return count;
}

int main() {
  // First check a calculation small enough to trace without a computer.
  const int whole = steps(5, 2.0);        // 5 -> 2 -> 1
  const int fractional = steps(5.0, 2.0);  // 5 -> 2.5 -> 1.25 -> 0.625
  std::cout << "Starting at 5, dividing by 2" << std::endl;
  std::cout << "int steps       " << whole << std::endl;
  std::cout << "double steps    " << fractional << std::endl;
  if (whole != 2 || fractional != 3) return 1;

  // Same literals as task 0 in the thread pool example, with one type change.
  auto a = 1000000000;
  auto b = 1000000000.0;
  const int first = steps(a, 1.00001);
  const int second = steps(b, 1.00001);
  std::cout << "Thread pool workload" << std::endl;
  std::cout << "int steps       " << first << std::endl;
  std::cout << "double steps    " << second << std::endl;

  // Compare this line on Windows and Linux before choosing a file format.
  std::cout << "Value bits in unsigned long    "
            << std::numeric_limits<unsigned long>::digits << std::endl;
  return first < second ? 0 : 1;
}
