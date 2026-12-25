#include "core/system.h"

#include <optional>
#include <vector>

#include "common/parser.h"

void BookstoreSystem::run(std::istream& in, std::ostream& out) {
  std::string line;
  bool should_exit = false;
  while (!should_exit && std::getline(in, line)) {
    if (!dispatch(line, out, should_exit)) {
      out << "Invalid\n";
    }
  }
}

bool BookstoreSystem::dispatch(const std::string& line, std::ostream& out, bool& should_exit) {
  std::vector<std::string> tokens;
  if (!CommandParser::tokenize(line, tokens)) return false;
  if (tokens.empty()) return true;
  const std::string& cmd = tokens[0];
  int priv = account_mgr.currentPrivilege();
  std::string cur_user = account_mgr.currentUser();
  if (cmd == "quit" || cmd == "exit") {
    if (tokens.size() != 1) return false;
    should_exit = true;
    return true;
  }
  if (cmd == "su") {
    if (tokens.size() != 2 && tokens.size() != 3) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[1])) return false;
    std::optional<std::string> pwd = {};
    if (tokens.size() == 3) {
      if (!CommandParser::isValidUserIdOrPwd(tokens[2])) return false;
      pwd = tokens[2];
    }
    if (!account_mgr.su(tokens[1], pwd)) return false;
    log_mgr.recordLog(tokens[1], account_mgr.currentPrivilege(), "su", "login " + tokens[1]);
    return true;
  }
  if (cmd == "logout") {
    if (tokens.size() != 1 || priv < 1) return false;
    if (!account_mgr.logout()) return false;
    log_mgr.recordLog(cur_user, priv, "logout", "logout " + cur_user);
    return true;
  }
  if (cmd == "register") {
    if (tokens.size() != 4) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[1])) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[2])) return false;
    if (!CommandParser::isValidUsername(tokens[3])) return false;
    if (!account_mgr.reg(tokens[1], tokens[2], tokens[3])) return false;
    log_mgr.recordLog(cur_user, priv, "register", "uid=" + tokens[1]);
    return true;
  }
  if (cmd == "passwd") {
    if ((tokens.size() != 3 && tokens.size() != 4) || priv < 1) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[1])) return false;
    if (tokens.size() == 3) {
      if (!CommandParser::isValidUserIdOrPwd(tokens[2])) return false;
      if (!account_mgr.passwd(tokens[1], std::nullopt, tokens[2])) return false;
    } else {
      if (!CommandParser::isValidUserIdOrPwd(tokens[2])) return false;
      if (!CommandParser::isValidUserIdOrPwd(tokens[3])) return false;
      if (!account_mgr.passwd(tokens[1], tokens[2], tokens[3])) return false;
    }
    log_mgr.recordLog(cur_user, priv, "passwd", "uid=" + tokens[1]);
    return true;
  }
  if (cmd == "useradd") {
    if (tokens.size() != 5 || priv < 3) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[1])) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[2])) return false;
    int target_priv = 0;
    if (tokens[3].length() != 1 || !CommandParser::parseInt(tokens[3], target_priv)) return false;
    if (!CommandParser::isValidUsername(tokens[4])) return false;
    if (!account_mgr.useradd(tokens[1], tokens[2], target_priv, tokens[4])) return false;
    log_mgr.recordLog(cur_user, priv, "useradd", "uid=" + tokens[1] + " priv=" + tokens[3]);
    return true;
  }
  if (cmd == "delete") {
    if (tokens.size() != 2 || priv < 7) return false;
    if (!CommandParser::isValidUserIdOrPwd(tokens[1])) return false;
    if (!account_mgr.remove(tokens[1])) return false;
    log_mgr.recordLog(cur_user, priv, "delete", "uid=" + tokens[1]);
    return true;
  }
  if (cmd == "show") {
    if (tokens.size() >= 2 && tokens[1] == "finance") {
      if (priv < 7 || tokens.size() > 3) return false;
      std::optional<int> count = std::nullopt;
      if (tokens.size() == 3) {
        int c = 0;
        if (!CommandParser::parseInt(tokens[2], c)) return false;
        count = c;
      }
      return log_mgr.showFinance(count, out);
    }
    if (priv < 1) return false;
    ShowQuery query;
    if (!CommandParser::parseShow(tokens, query)) return false;
    return book_mgr.show(query, out);
  }
  if (cmd == "buy") {
    if (tokens.size() != 3 || priv < 1) return false;
    if (!CommandParser::isValidIsbn(tokens[1])) return false;
    int qty = 0;
    if (!CommandParser::parseInt(tokens[2], qty) || qty <= 0) return false;
    Cents128 total_cents = 0;
    if (!book_mgr.buy(tokens[1], qty, total_cents)) return false;
    out << formatCents(total_cents) << '\n';
    log_mgr.recordFinance(true, total_cents, tokens[1], qty, cur_user);
    log_mgr.recordLog(cur_user, priv, "buy", "isbn=" + tokens[1] + " qty=" + tokens[2] + " total=" + formatCents(total_cents));
    return true;
  }
  if (cmd == "select") {
    if (tokens.size() != 2 || priv < 3) return false;
    if (!CommandParser::isValidIsbn(tokens[1])) return false;
    int book_id = -1;
    if (!book_mgr.select(tokens[1], book_id)) return false;
    account_mgr.setSelectedBook(book_id);
    log_mgr.recordLog(cur_user, priv, "select", "isbn=" + tokens[1]);
    return true;
  }
  if (cmd == "modify") {
    if (priv < 3) return false;
    int book_id = account_mgr.currentSelectedBook();
    if (book_id == -1) return false;
    ModifyParams params;
    if (!CommandParser::parseModify(tokens, params)) return false;
    std::string isbn;
    if (!book_mgr.modify(book_id, params, isbn)) return false;
    log_mgr.recordLog(cur_user, priv, "modify", "isbn=" + isbn);
    return true;
  }
  if (cmd == "import") {
    if (tokens.size() != 3 || priv < 3) return false;
    int book_id = account_mgr.currentSelectedBook();
    if (book_id == -1) return false;
    int qty = 0;
    if (!CommandParser::parseInt(tokens[1], qty) || qty <= 0) return false;
    int64_t total_cost = 0;
    if (!CommandParser::parsePrice(tokens[2], total_cost) || total_cost <= 0) return false;
    std::string isbn;
    if (!book_mgr.importBook(book_id, qty, total_cost, isbn)) return false;
    log_mgr.recordFinance(false, total_cost, isbn, qty, cur_user);
    log_mgr.recordLog(cur_user, priv, "import", "isbn=" + isbn + " qty=" + tokens[1] + " cost=" + formatCents(total_cost));
    return true;
  }
  if (cmd == "report") {
    if (tokens.size() != 2 || priv < 7) return false;
    if (tokens[1] == "finance") {
      log_mgr.reportFinance(out);
      return true;
    }
    if (tokens[1] == "employee") {
      log_mgr.reportEmployee(out);
      return true;
    }
    return false;
  }
  if (cmd == "log") {
    if (tokens.size() != 1 || priv < 7) return false;
    log_mgr.showLog(out);
    return true;
  }
  return false;
}
