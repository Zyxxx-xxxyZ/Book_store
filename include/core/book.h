#pragma once
#include "common/types.h"
#include "storage/block_list.h"
#include "storage/record_file.h"
#include <cstdint>
#include <iostream>
#include <string>
struct Book {
  FixedString<20> isbn;
  FixedString<60> author;
  FixedString<60> name;
  FixedString<60> keyword;
  int64_t price_cents = 0;
  int quantity = 0;
};

class BookManager {
public:
  BookManager();
  bool show(const ShowQuery &query, std::ostream &out);
  bool select(const std::string &isbn, int &out_book_id);
  bool modify(int book_id, const ModifyParams &params,std::string& out_isbn);
  bool buy(const std::string &isbn, int quantity, Cents128 &out_total_cents);
  bool importBook(int book_id, int quantity, int64_t total_cost_cents,
                  std::string &out_isbn);

private:
  RecordFile<Book> books;
  BlockList<FixedString<20>, int> isbn_index;
  BlockList<FixedString<60>, int> name_index;
  BlockList<FixedString<60>, int> author_index;
  BlockList<FixedString<60>, int> keyword_index;
};