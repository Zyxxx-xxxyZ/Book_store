#include "core/account.h"

AccountManager::AccountManager() : accounts("accounts.dat"), user_index("idx_user_head.dat", "idx_user_data.dat") {
  if (accounts.size() == 0) {
    Account root = {"root", "root", "sjtu", 7, false};
    user_index.insert("root", 0);
    accounts.append(root);
  }
}

int AccountManager::currentPrivilege() const {
  if (login_stack.size() == 0) {
    return 0;
  }
  return login_stack.rbegin()->privilege;
}

std::string AccountManager::currentUser() const {
  if (login_stack.size() == 0) {
    return "";
  }
  return login_stack.rbegin()->user_id.str();
}

int AccountManager::currentSelectedBook() const {
  if (login_stack.size() == 0) {
    return -1;
  }
  return login_stack.rbegin()->selected_book;
}

void AccountManager::setSelectedBook(int book_id) {
  if (!login_stack.empty()) {
    login_stack.rbegin()->selected_book = book_id;
  }
}

bool AccountManager::su(const std::string& uid, const std::optional<std::string>& pwd) {
  auto res = user_index.find(uid);
  if (res.empty()) return false;
  Account cur = {};
  accounts.read(res[0], cur);
  if (pwd.has_value()) {
    if (static_cast<FixedString<30> >(*pwd) != cur.password) return false;
  } else if (AccountManager::currentPrivilege() <= cur.privilege)
    return false;
  login_stack.push_back({uid, -1, cur.privilege});
  ++active_count[uid];
  return true;
}

bool AccountManager::logout() {
  if (login_stack.empty()) return false;
  auto cur = *login_stack.rbegin();
  --active_count[cur.user_id.str()];
  login_stack.pop_back();
  return true;
}

bool AccountManager::reg(const std::string& uid, const std::string& pwd, const std::string& name) {
  auto res = user_index.find(uid);
  if (!res.empty()) return false;
  Account cur = {uid, name, pwd, 1, false};
  user_index.insert(uid, accounts.size());
  accounts.append(cur);
  return true;
}

bool AccountManager::passwd(const std::string& uid, const std::optional<std::string>& old_pwd, const std::string& new_pwd) {
  auto res = user_index.find(uid);
  if (res.empty()) return false;
  Account cur = {};
  accounts.read(res[0], cur);
  if (old_pwd.has_value()) {
    if (static_cast<FixedString<30> >(*old_pwd) != cur.password) return false;
  } else if (currentPrivilege() < 7)
    return false;
  cur.password = new_pwd;
  accounts.write(res[0], cur);
  return true;
}

bool AccountManager::useradd(const std::string& uid, const std::string& pwd, int privilege, const std::string& name) {
  if (privilege != 1 && privilege != 3 && privilege != 7) return false;
  auto res = user_index.find(uid);
  if (!res.empty()) return false;
  Account cur = {};
  auto tmp = user_index.find(login_stack.rbegin()->user_id);
  if (tmp.empty()) return false;
  accounts.read(tmp[0], cur);
  if (privilege >= cur.privilege) return false;
  cur = {uid, name, pwd, privilege, false};
  user_index.insert(uid, accounts.size());
  accounts.append(cur);
  return true;
}

bool AccountManager::remove(const std::string& uid) {
  auto tmp = active_count.find(uid);
  if (tmp != active_count.end() && tmp->second > 0) return false;
  auto res = user_index.find(uid);
  if (res.empty()) return false;
  user_index.erase(uid, res[0]);
  Account cur = {};
  accounts.read(res[0], cur);
  cur.deleted = true;
  accounts.write(res[0], cur);
  return true;
}
