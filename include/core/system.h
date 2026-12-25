#pragma once
#include <iostream>
#include <string>

#include "common/types.h"
#include "core/account.h"
#include "core/book.h"
#include "core/log.h"

class BookstoreSystem {
 public:
  void run(std::istream& in, std::ostream& out);

 private:
  AccountManager account_mgr;
  BookManager book_mgr;
  LogManager log_mgr;
  bool dispatch(const std::string& line, std::ostream& out, bool& should_exit);
};