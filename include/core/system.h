#pragma once
#include "common/types.h"
#include<iostream>
#include "core/account.h"
#include "core/book.h"
#include "core/log.h"
#include<string>

class BookstoreSystem{
  public:
    void run(std::istream &in,std::ostream &out);
  private:
    AccountManager account_mgr;
    BookManager book_mgr;
    LogManager log_mgr;
    bool dispatch(const std::string &line,std::ostream &out,bool &should_exit);
};