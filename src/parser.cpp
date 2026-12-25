#include "common/parser.h"

#include <cstring>

namespace {

bool validCharacter(char ch) {
  unsigned char cur = static_cast<unsigned char>(ch);
  return cur >= 33 && cur <= 126;
}

bool checkPrefix(const std::string& token, const std::string& prefix) {
  if (prefix.length() > token.length()) return false;
  for (size_t i = 0; i < prefix.length(); ++i) {
    if (prefix[i] != token[i]) return false;
  }
  return true;
}

bool splitQuotes(std::string& cur) {
  if (cur.length() < 2) return false;
  if (cur.front() != '"' || cur.back() != '"') return false;
  cur = cur.substr(1, cur.length() - 2);
  return true;
}

}  // namespace

bool CommandParser::tokenize(const std::string& line, std::vector<std::string>& tokens) {
  tokens.clear();
  size_t len = line.length();
  if (len > 0 && line[len - 1] == '\r') --len;  // 处理 Windows 的 \r\n 行尾
  for (size_t i = 0; i < len; ++i) {
    if (line[i] == ' ') continue;
    std::string token;
    while (i < len && line[i] != ' ') {
      if (!validCharacter(line[i])) return false;
      token += line[i];
      ++i;
    }
    tokens.push_back(token);
  }
  return true;
}

bool CommandParser::parseShow(const std::vector<std::string>& tokens, ShowQuery& out) {
  if (tokens.empty() || tokens[0] != "show") return false;
  if (tokens.size() == 1) {
    out.type = ShowQuery::Type::kAll;
    out.value.clear();
    return true;
  }
  if (tokens.size() != 2) return false;

  const std::string& token = tokens[1];
  if (checkPrefix(token, "-ISBN=")) {
    std::string val = token.substr(std::strlen("-ISBN="));
    if (!isValidIsbn(val)) return false;
    out.type = ShowQuery::Type::kIsbn;
    out.value = val;
    return true;
  }
  if (checkPrefix(token, "-name=")) {
    std::string val = token.substr(std::strlen("-name="));
    if (!isValidBookText(val)) return false;
    splitQuotes(val);
    out.type = ShowQuery::Type::kName;
    out.value = val;
    return true;
  }
  if (checkPrefix(token, "-author=")) {
    std::string val = token.substr(std::strlen("-author="));
    if (!isValidBookText(val)) return false;
    splitQuotes(val);
    out.type = ShowQuery::Type::kAuthor;
    out.value = val;
    return true;
  }
  if (checkPrefix(token, "-keyword=")) {
    std::string val = token.substr(std::strlen("-keyword="));
    if (!isValidBookText(val)) return false;
    splitQuotes(val);
    if (val.find('|') != std::string::npos) return false;  // show -keyword 禁止多个关键词
    out.type = ShowQuery::Type::kKeyword;
    out.value = val;
    return true;
  }
  return false;
}

bool CommandParser::parseModify(const std::vector<std::string>& tokens, ModifyParams& out) {
  if (tokens.size() < 2 || tokens[0] != "modify") return false;
  out = ModifyParams{};
  for (size_t idx = 1; idx < tokens.size(); ++idx) {
    const std::string& token = tokens[idx];
    if (checkPrefix(token, "-ISBN=")) {
      if (out.isbn.has_value()) return false;
      std::string val = token.substr(std::strlen("-ISBN="));
      if (!isValidIsbn(val)) return false;
      out.isbn = val;
    } else if (checkPrefix(token, "-name=")) {
      if (out.name.has_value()) return false;
      std::string val = token.substr(std::strlen("-name="));
      if (!isValidBookText(val)) return false;
      splitQuotes(val);
      out.name = val;
    } else if (checkPrefix(token, "-author=")) {
      if (out.author.has_value()) return false;
      std::string val = token.substr(std::strlen("-author="));
      if (!isValidBookText(val)) return false;
      splitQuotes(val);
      out.author = val;
    } else if (checkPrefix(token, "-keyword=")) {
      if (out.keyword.has_value()) return false;
      std::string val = token.substr(std::strlen("-keyword="));
      if (!isValidBookText(val)) return false;
      splitQuotes(val);
      std::vector<std::string> kws;
      if (!splitKeywords(val, kws)) return false;
      out.keyword = val;
    } else if (checkPrefix(token, "-price=")) {
      if (out.price_cents.has_value()) return false;
      std::string val = token.substr(std::strlen("-price="));
      int64_t p = 0;
      if (!parsePrice(val, p)) return false;
      out.price_cents = p;
    } else {
      return false;
    }
  }
  return true;
}

bool CommandParser::parsePrice(const std::string& s, int64_t& out_val) {
  if (s.length() < 1 || s.length() > 13) return false;
  int pos = -1;
  for (size_t idx = 0; idx < s.length(); ++idx) {
    char ch = s[idx];
    if ((ch < '0' || ch > '9') && ch != '.') return false;
    if (ch == '.') {
      if (idx == 0) return false;
      if (pos != -1) return false;
      pos = idx;
    }
  }
  if (pos == -1) {
    int64_t res = 0;
    for (size_t idx = 0; idx < s.length(); ++idx) {
      res = res * 10 + s[idx] - '0';
    }
    out_val = res * 100;
    return true;
  }
  if ((size_t)(pos + 1) == s.length() || (size_t)(pos + 3) < s.length()) return false;
  int64_t res = 0;
  for (size_t idx = 0; idx < s.length(); ++idx) {
    if (s[idx] == '.') break;
    res = res * 10 + s[idx] - '0';
  }
  res *= 100;
  res += 10 * (s[pos + 1] - '0');
  if ((size_t)(pos + 2) < s.length()) res += s[pos + 2] - '0';
  out_val = res;
  return true;
}

bool CommandParser::parseInt(const std::string& s, int& out_val) {
  if (s.length() < 1 || s.length() > 10) return false;
  int64_t res = 0;
  for (char ch : s)
    if (ch < '0' || ch > '9') return false;
  for (char ch : s) res = res * 10 + ch - '0';
  if (res != (int)res) return false;
  out_val = res;
  return true;
}

bool CommandParser::isValidUserIdOrPwd(const std::string& s) {
  if (s.length() < 1 || s.length() > 30) return false;
  for (char ch : s) {
    if ((ch < '0' || ch > '9') && (ch < 'a' || ch > 'z') && (ch < 'A' || ch > 'Z') && ch != '_') return false;
  }
  return true;
}

bool CommandParser::isValidUsername(const std::string& s) {
  if (s.length() == 0 || s.length() > 30) return false;
  for (char ch : s) {
    if (!validCharacter(ch)) return false;
  }
  return true;
}

bool CommandParser::isValidIsbn(const std::string& s) {
  if (s.length() == 0 || s.length() > 20) return false;
  for (char ch : s) {
    if (!validCharacter(ch)) return false;
  }
  return true;
}

bool CommandParser::isValidBookText(const std::string& s) {
  std::string cur = s;
  if (!splitQuotes(cur)) return false;
  if (cur.length() == 0 || cur.length() > 60) return false;
  for (char ch : cur) {
    if (!validCharacter(ch) || ch == '"') return false;
  }
  return true;
}

bool CommandParser::splitKeywords(const std::string& raw, std::vector<std::string>& out) {
  std::string tmp = "";
  out.clear();
  for (char ch : raw) {
    if (ch == '|') {
      if (tmp.length() == 0) return false;
      out.push_back(tmp);
      tmp = "";
    } else
      tmp += ch;
  }
  if (tmp.length())
    out.push_back(tmp);
  else
    return false;
  if (out.size() == 0) return false;
  for (size_t cur = 0; cur < out.size(); ++cur) {
    for (size_t to = 0; to < out.size(); ++to) {
      if (to == cur) continue;
      if (out[cur] == out[to]) return false;
    }
  }
  return true;
}
