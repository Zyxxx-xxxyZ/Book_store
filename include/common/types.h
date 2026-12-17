#pragma once

#include<string>
#include<optional>
#include<cstdint>

using Cents128=__int128;

template<int T>
struct FixedString{
  char data[T+1]{};
};

struct ShowQuery{
  enum class Type {kAll,kIsbn,kName,kAuthor,kKeyword};
  Type type = Type::kAll;
  std::string value; 
};

struct ModifyParams{
  std::optional<std::string> isbn;
  std::optional<std::string> name;
  std::optional<std::string> author;
  std::optional<std::string> keyword;
  std::optional<int64_t> price_cents;
};