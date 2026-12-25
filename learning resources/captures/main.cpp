#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  int threshold = 10;
  auto snapshot = [threshold] { return threshold; };
  auto borrowed = [&threshold] { return threshold; };
  threshold = 20;

  // Both calls are safe because threshold is still alive.
  std::cout << "Captured by value      " << snapshot() << std::endl;
  std::cout << "Captured by reference  " << borrowed() << std::endl;
  if (snapshot() != 10 || borrowed() != 20) return 1;

  std::vector<std::string> output(3);
  std::vector<std::function<void()>> tasks;
  for (std::size_t i = 0; i < output.size(); ++i) {
    std::string input = "scan " + std::to_string(i);

    // Each task saves its own index and owns its input. Only output is borrowed.
    tasks.emplace_back([i, input = std::move(input), &output] {
      output[i] = input + " processed";
    });
  }

  // Run later, in reverse order. The loop variables no longer exist here.
  for (auto it = tasks.rbegin(); it != tasks.rend(); ++it) (*it)();
  for (const auto& line : output) std::cout << line << std::endl;

  return output == std::vector<std::string>{"scan 0 processed",
                                            "scan 1 processed",
                                            "scan 2 processed"} ? 0 : 1;
}
