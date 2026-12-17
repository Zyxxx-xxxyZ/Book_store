#pragma once
#include "common/types.h"
#include "storage/block_list.h"
#include "storage/record_file.h"
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
struct Account {
  FixedString<30> user_id;
  FixedString<30> username;
  FixedString<30> password;
  int privilege = 0;
  bool deleted = false;
};
struct Session{
  FixedString<30> user_id;
  int selected_book=-1;
  int privilege=0;
};
class AccountManager {
public:
  AccountManager();
  int currentPrivilege() const;
  std::string currentUser() const;
  int currentSelectedBook() const;
  void setSelectedBook(int book_id);
  bool su(const std::string &uid, const std::optional<std::string> &pwd);
  bool logout();
  bool reg(const std::string &uid, const std::string &pwd,
           const std::string &name);
  bool passwd(const std::string &uid, const std::optional<std::string> &old_pwd,
              const std::string &new_pwd);
  bool useradd(const std::string &uid, const std::string &pwd, int privilege,
               const std::string &name);
  bool remove(const std::string &uid);

private:
  RecordFile<Account> accounts;
  BlockList<FixedString<30>, int> user_index;
  std::vector<Session> login_stack;
  std::unordered_map<std::string, int> active_count;
};
