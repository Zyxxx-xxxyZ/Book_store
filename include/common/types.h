#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
using Cents128 = __int128;
inline std::string formatCents(Cents128 cents) {
  if (cents < 0) {
    std::string res = formatCents(-cents);
    return "-" + res;
  }
  Cents128 cur = cents / 100;
  std::string res = "";
  if (cur == 0)
    res = "0";
  else {
    while (cur > 0) {
      res = (char(cur % 10 + '0')) + res;
      cur /= 10;
    }
  }
  cents %= 100;
  res = res + "." + (char)(cents / 10 + '0') + (char)(cents % 10 + '0');
  return res;
}
template <int T>
struct FixedString {
  char data[T + 1]{};
  FixedString() = default;
  FixedString(const std::string& s) {
    std::size_t len = std::min<std::size_t>(s.size(), T);
    std::memcpy(data, s.data(), len);
    data[len] = '\0';
  }
  FixedString(const char* s) {
    std::size_t len = std::min<std::size_t>(strlen(s), T);
    std::memcpy(data, s, len);
    data[len] = '\0';
  }
  bool empty() const { return data[0] == '\0'; }
  std::string str() const { return std::string(data); }
  bool operator<(const FixedString& o) const { return std::strcmp(data, o.data) < 0; }
  bool operator==(const FixedString& o) const { return std::strcmp(data, o.data) == 0; }
  bool operator>(const FixedString& o) const { return std::strcmp(data, o.data) > 0; }
  bool operator!=(const FixedString& o) const { return std::strcmp(data, o.data) != 0; }
  bool operator<=(const FixedString& o) const { return std::strcmp(data, o.data) <= 0; }
  bool operator>=(const FixedString& o) const { return std::strcmp(data, o.data) >= 0; }
};

struct ShowQuery {
  enum class Type { kAll, kIsbn, kName, kAuthor, kKeyword };
  Type type = Type::kAll;
  std::string value;
};

struct ModifyParams {
  std::optional<std::string> isbn;
  std::optional<std::string> name;
  std::optional<std::string> author;
  std::optional<std::string> keyword;
  std::optional<int64_t> price_cents;
};