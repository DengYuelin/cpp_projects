#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

struct Scan {
  explicit Scan(int& count) : cleanupCount(count) {}

  std::vector<int> distances{12, 8, -1, 15};
  int& cleanupCount;

  ~Scan() {
    ++cleanupCount;
    std::cout << "Scan destroyed" << std::endl;
  }
};

// Borrow the scan for this call. The caller still owns it.
void checkDistances(const Scan& scan) {
  for (int distance : scan.distances) {
    if (distance < 0) {
      throw std::runtime_error("negative distance");
    }
  }
}

int main() {
  // The counter must outlive the scan so we can check it after cleanup.
  int cleanupCount = 0;
  auto sensor = std::make_unique<Scan>(cleanupCount);
  std::cout << "Sensor owns the scan" << std::endl;

  try {
    // Moving a unique_ptr transfers ownership and leaves the source empty.
    auto processor = std::move(sensor);
    std::cout << "Processor owns the scan" << std::endl;
    checkDistances(*processor);
  } catch (const std::runtime_error& error) {
    // Unwinding destroyed processor and its scan before this handler ran.
    std::cout << "Caught " << error.what() << std::endl;
    if (!sensor && cleanupCount == 1) {
      std::cout << "Verified one cleanup" << std::endl;
      return 0;
    }
    std::cerr << "Ownership or cleanup check failed" << std::endl;
    return 1;
  }

  std::cerr << "Expected the negative distance to be rejected" << std::endl;
  return 1;
}
