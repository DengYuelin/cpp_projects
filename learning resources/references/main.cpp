#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>

void print(const std::vector<int>& values) {
  for (int value : values) std::cout << " " << value;
  std::cout << std::endl;
}

int main() {
  std::vector<int> readings{12, 8, 15};
  auto copy = readings;

  // Predict which container changes after each loop.
  std::cout << "Changed loop variables ";
  for (auto value : copy) {
    value = 0;
    std::cout << " " << value;
  }
  std::cout << std::endl;
  std::cout << "Copy after auto        ";
  print(copy);
  if (copy != readings) return 1;

  for (auto& value : copy) value = 0;
  std::cout << "Copy after auto&       ";
  print(copy);
  std::cout << "Original               ";
  print(readings);
  if (copy != std::vector<int>{0, 0, 0} || readings[0] != 12) return 1;

  // A copied reference_wrapper still points to the original integer.
  {
    std::vector<std::reference_wrapper<int>> refs{readings[0], readings[1]};
    for (auto ref : refs) ref.get() = -1;
  }
  std::cout << "Original after get()   ";
  print(readings);

  // Growth can invalidate old references and iterators. Search after growth.
  readings.push_back(20);
  auto it = std::find(readings.begin(), readings.end(), 15);
  if (it == readings.end()) return 1;
  std::cout << "Found " << *it << " after adding a reading" << std::endl;
  return readings == std::vector<int>{-1, -1, 15, 20} ? 0 : 1;
}
