#include <charconv>
#include <expected>
#include <iostream>
#include <string_view>
#include <system_error>

enum class Error { syntax, out_of_range };

// Accept a whole decimal worker count in the range 1 through 64.
std::expected<int, Error> workers(std::string_view s) {
  if (s.empty()) return std::unexpected(Error::syntax);
  int n = 0;
  const char* end = s.data() + s.size();
  auto [next, ec] = std::from_chars(s.data(), end, n);

  // Parsing "6ms" successfully reads 6, but next still points to the 'm'.
  if (ec == std::errc::invalid_argument || next != end)
    return std::unexpected(Error::syntax);
  if (ec == std::errc::result_out_of_range || n < 1 || n > 64)
    return std::unexpected(Error::out_of_range);
  return n;
}

bool check(std::string_view input, std::expected<int, Error> expected) {
  auto result = workers(input);
  std::cout << '"' << input << "\" -> ";
  if (result)
    std::cout << *result << " workers";
  else if (result.error() == Error::syntax)
    std::cout << "invalid syntax";
  else
    std::cout << "out of range";

  if (result != expected) std::cout << "  FAILED";
  std::cout << std::endl;
  return result == expected;
}

int main() {
  const auto syntax = std::unexpected(Error::syntax);
  const auto range = std::unexpected(Error::out_of_range);

  // Run every case, even after a failure. These checks stay on in Release.
  bool ok = check("6", 6);
  ok &= check("1", 1);
  ok &= check("64", 64);
  ok &= check("6ms", syntax);
  ok &= check("", syntax);
  ok &= check("-1", range);
  ok &= check("0", range);
  ok &= check("65", range);
  ok &= check("9999999999999999999", range);
  return ok ? 0 : 1;
}
