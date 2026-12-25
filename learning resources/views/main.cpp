#include <algorithm>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// substr() on a string_view returns another view of the same characters.
std::string_view prefix(std::string_view name) {
  return name.substr(0, 3);
}

std::optional<int> peak(std::span<const int> samples) {
  if (samples.empty()) return std::nullopt;
  return *std::ranges::max_element(samples);
}

int main() {
  std::string name = "imu_left";
  auto view = prefix(name);
  std::string copy(view);

  // Change one character in place. The string still owns the same storage.
  name[0] = 'I';
  std::cout << "Copied prefix    " << copy << std::endl;
  std::cout << "Borrowed prefix  " << view << std::endl;
  if (copy != "imu" || view != "Imu") return 1;

  int data[] = {-7, -2, -9};
  std::span<const int> samples(data);
  auto before = peak(samples);
  data[1] = 0;
  auto after = peak(samples);
  auto empty = peak({});

  // The span follows the array. Each optional owns a separate result.
  if (!before || !after || empty) return 1;
  std::cout << "All negative     " << *before << std::endl;
  std::cout << "With zero        " << *after << std::endl;
  std::cout << "Empty range      no peak" << std::endl;
  return *before == -2 && *after == 0 ? 0 : 1;
}
