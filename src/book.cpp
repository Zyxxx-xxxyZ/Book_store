#include "core/book.h"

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
    isbn_index.traverseAll([&](const FixedString<20>& isbn, int book_id) {
      Book cur = {};
      books.read(book_id, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
      found = true;
    });
    if (!found) out << "\n";
  } else if (query.type == ShowQuery::Type::kIsbn) {
    auto cur = isbn_index.find(query.value);
    if (cur.size() == 0) {
      out << "\n";
      return true;
    }
    FixedString<20>* isbn = new FixedString<20>[cur.size()];
    for (size_t i = 0; i < cur.size(); ++i) {
      Book tmp = {};
      books.read(cur[i], tmp);
      isbn[i] = tmp.isbn;
    }
    sort(cur.begin(), cur.end(), [&](const int A, const int B) { return isbn[A] < isbn[B]; });
    for (int idx : cur) {
      Book cur = {};
      books.read(idx, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
    }
  } else if (query.type == ShowQuery::Type::kName) {
    auto cur = name_index.find(query.value);
    if (cur.size() == 0) {
      out << "\n";
      return true;
    }
    FixedString<20> *isbn = new FixedString<20>[cur.size()];
    for (size_t i = 0; i < cur.size(); ++i) {
      Book tmp = {};
      books.read(cur[i], tmp);
      isbn[i] = tmp.isbn;
    }
    sort(cur.begin(), cur.end(), [&](const int A, const int B) { return isbn[A] < isbn[B]; });
    for (int idx : cur) {
      Book cur = {};
      books.read(idx, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
    }
  } else if (query.type == ShowQuery::Type::kAuthor) {
    auto cur = author_index.find(query.value);
    if (cur.size() == 0) {
      out << "\n";
      return true;
    }
    FixedString<20> *isbn = new FixedString<20>[cur.size()];
    for (size_t i = 0; i < cur.size(); ++i) {
      Book tmp = {};
      books.read(cur[i], tmp);
      isbn[i] = tmp.isbn;
    }
    sort(cur.begin(), cur.end(), [&](const int A, const int B) { return isbn[A] < isbn[B]; });
    for (int idx : cur) {
      Book cur = {};
      books.read(idx, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
    }
  } else if (query.type == ShowQuery::Type::kKeyword) {
    auto cur = keyword_index.find(query.value);
    if (cur.size() == 0) {
      out << "\n";
      return true;
    }
    FixedString<20> *isbn = new FixedString<20>[cur.size()];
    for (size_t i = 0; i < cur.size(); ++i) {
      Book tmp = {};
      books.read(cur[i], tmp);
      isbn[i] = tmp.isbn;
    }
    sort(cur.begin(), cur.end(), [&](const int A, const int B) { return isbn[A] < isbn[B]; });
    for (int idx : cur) {
      Book cur = {};
      books.read(idx, cur);
      out << cur.isbn.str() << '\t' << cur.name.str() << '\t' << cur.author.str() << '\t' << cur.keyword.str() << '\t' << formatCents(cur.price_cents) << '\t' << cur.quantity << '\n';
    }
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
  if (cur.isbn == params.isbn) return false;
  if(!params.isbn.has_value()) return false;
  auto res = isbn_index.find(*(params.isbn));
  if (!res.empty()) return false;
  isbn_index.erase(cur.isbn, book_id);
  cur.isbn = *(params.isbn);
  if (params.name.has_value()) cur.name = *(params.name);
  if (params.keyword.has_value()) cur.keyword = *(params.keyword);
  if (params.author.has_value()) cur.author = *(params.author);
  if (params.price_cents.has_value()) cur.price_cents = *(params.price_cents);
  books.write(book_id, cur);
  out_isbn = (cur.isbn).str();
  return true;
}

bool BookManager::buy(const std::string& isbn, int quantity, Cents128& out_total_cents) {
  auto cur = isbn_index.find(isbn);
  if (cur.empty()) return false;
  Book res = {};
  books.read(cur[0], res);
  if (res.quantity < quantity) return false;
  out_total_cents += static_cast<Cents128>(quantity) * res.price_cents;
  res.quantity -= quantity;
  books.write(cur[0], res);
  return false;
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
