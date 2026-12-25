#pragma once
#include <fstream>
#include <string>

template <class T>
class RecordFile {
 public:
  explicit RecordFile(const std::string& filename) {
    file.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
      file.close();
      header = Header{};
      std::ofstream create_head(filename, std::ios::out | std::ios::binary);
      create_head.write(reinterpret_cast<char*>(&header), sizeof(header));
      create_head.close();
      file.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    } else {
      file.seekg(0);
      file.read(reinterpret_cast<char*>(&header), sizeof(header));
    }
  }

  int append(const T& record) {
    file.clear();
    file.seekp(sizeof(header) + header.count * sizeof(T));
    file.write(reinterpret_cast<const char*>(&record), sizeof(record));
    ++header.count;
    file.seekp(0);
    file.write(reinterpret_cast<char*>(&header), sizeof(header));
    return header.count - 1;
  }

  bool read(int id, T& out) {
    if (id >= 0 && id < header.count) {
      file.clear();
      file.seekg(sizeof(header) + id * sizeof(T));
      file.read(reinterpret_cast<char*>(&out), sizeof(out));
      return true;
    }
    return false;
  }

  bool write(int id, const T& record) {
    if (id >= 0 && id < header.count) {
      file.clear();
      file.seekp(sizeof(header) + id * sizeof(T));
      file.write(reinterpret_cast<const char*>(&record), sizeof(record));
      return true;
    }
    return false;
  }

  int size() const { return header.count; }

 private:
  std::fstream file;
  struct Header {
    int count = 0;
  };
  Header header;
};
