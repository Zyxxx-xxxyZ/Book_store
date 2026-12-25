#include "core/book.h"

#include <algorithm>
#include <vector>

#include "common/parser.h"
#include "common/types.h"
BookManager::BookManager()
    : books("books.dat"),
      isbn_index("idx_isbn_head.dat", "idx_isbn_data.dat"),
      name_index("idx_name_head.dat", "idx_name_data.dat"),
      author_index("idx_author_head.dat", "idx_author_data.dat"),
      keyword_index("idx_keyword_head.dat", "idx_keyword_data.dat") {}

bool BookManager::show(const ShowQuery& query, std::ostream& out) {
  if (query.type == ShowQuery::Type::kAll) {
    bool found = false;
    isbn_index.traverseAll([&](const FixedString<20>&, int book_id) {
      Book cur = {};
      books.read(book_id, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
      found = true;
    });
    if (!found) out << "\n";
    return true;
  }

  std::vector<int> ids;
  if (query.type == ShowQuery::Type::kIsbn) {
    ids = isbn_index.find(query.value);
  } else if (query.type == ShowQuery::Type::kName) {
    ids = name_index.find(query.value);
  } else if (query.type == ShowQuery::Type::kAuthor) {
    ids = author_index.find(query.value);
  } else if (query.type == ShowQuery::Type::kKeyword) {
    ids = keyword_index.find(query.value);
  }

  if (ids.empty()) {
    out << "\n";
    return true;
  }
  std::vector<Book> list;
  for (int id : ids) {
    Book tmp = {};
    books.read(id, tmp);
    list.push_back(tmp);
  }
  std::sort(list.begin(), list.end(), [](const Book& a, const Book& b) { return a.isbn < b.isbn; });
  for (const Book& cur : list) {
    out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
  }
  return true;
}

bool BookManager::select(const std::string& isbn, int& out_book_id) {
  auto cur = isbn_index.find(isbn);
  if (cur.empty()) {
    Book nxt = {isbn, {}, {}, {}, 0, 0};
    out_book_id = books.append(nxt);
    isbn_index.insert(isbn, out_book_id);
  } else
    out_book_id = cur[0];
  return true;
}

bool BookManager::modify(int book_id, const ModifyParams& params, std::string& out_isbn) {
  if (book_id == -1) return false;
  Book cur = {};
  books.read(book_id, cur);
  if (params.isbn.has_value()) {
    if (cur.isbn == FixedString<20>(*(params.isbn))) return false;
    auto res = isbn_index.find(*(params.isbn));
    if (!res.empty()) return false;
    isbn_index.erase(cur.isbn, book_id);
    cur.isbn = *(params.isbn);
    isbn_index.insert(cur.isbn, book_id);
  }
  if (params.name.has_value()) {
    if (!cur.name.empty()) name_index.erase(cur.name, book_id);
    cur.name = *(params.name);
    name_index.insert(cur.name, book_id);
  }
  if (params.author.has_value()) {
    if (!cur.author.empty()) author_index.erase(cur.author, book_id);
    cur.author = *(params.author);
    author_index.insert(cur.author, book_id);
  }
  if (params.keyword.has_value()) {
    std::vector<std::string> kws;
    if (!cur.keyword.empty()) {
      CommandParser::splitKeywords(cur.keyword.str(), kws);
      for (const std::string& kw : kws) keyword_index.erase(kw, book_id);
    }
    cur.keyword = *(params.keyword);
    CommandParser::splitKeywords(*(params.keyword), kws);
    for (const std::string& kw : kws) keyword_index.insert(kw, book_id);
  }
  if (params.price_cents.has_value()) cur.price_cents = *(params.price_cents);
  books.write(book_id, cur);
  out_isbn = cur.isbn.str();
  return true;
}

bool BookManager::buy(const std::string& isbn, int quantity, Cents128& out_total_cents) {
  if (quantity <= 0) return false;
  auto cur = isbn_index.find(isbn);
  if (cur.empty()) return false;
  Book res = {};
  books.read(cur[0], res);
  if (res.quantity < quantity) return false;
  out_total_cents = static_cast<Cents128>(quantity) * res.price_cents;
  res.quantity -= quantity;
  books.write(cur[0], res);
  return true;
}

bool BookManager::importBook(int book_id, int quantity, int64_t total_cost_cents, std::string& out_isbn) {
  if (book_id == -1 || quantity <= 0 || total_cost_cents <= 0) return false;
  Book cur = {};
  books.read(book_id, cur);
  cur.quantity += quantity;
  books.write(book_id, cur);
  out_isbn = cur.isbn.str();
  return true;
}
