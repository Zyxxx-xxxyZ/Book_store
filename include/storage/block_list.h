#pragma once

#include <algorithm>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
template <typename Key, typename Value, int MAX_SIZE = 400>
class BlockList {
 private:
  std::fstream head_file;
  std::fstream data_file;
  struct FileHeader {
    int head_id = -1;
    int block_count = 0;
    int free_head = -1;
  };
  FileHeader file_header;
  struct Entry {
    Key key{};
    Value value{};
    bool operator<(const Entry& o) const { return key < o.key || (key == o.key && value < o.value); }
    bool operator==(const Entry& o) const { return key == o.key && value == o.value; }
    bool operator>(const Entry& o) const { return o < *this; }
    bool operator<=(const Entry& o) const { return !(o < *this); }
    bool operator>=(const Entry& o) const { return !(*this < o); }
  };

  struct BlockMeta {
    Entry E_min = Entry{}, E_max = Entry{};
    int count = 0, next_id = -1;
  };
  struct BlockData {
    Entry entries[MAX_SIZE + 5];
  };

 public:
  BlockList(const std::string& head_path, const std::string& data_path) {
    head_file.open(head_path, std::ios::in | std::ios::out | std::ios::binary);
    data_file.open(data_path, std::ios::in | std::ios::out | std::ios::binary);
    if (!head_file.is_open() || !data_file.is_open()) {
      head_file.close();
      data_file.close();
      file_header = FileHeader{};
      std::ofstream create_head(head_path, std::ios::out | std::ios::binary);
      create_head.write(reinterpret_cast<char*>(&file_header), sizeof(file_header));
      create_head.close();
      std::ofstream create_data(data_path, std::ios::out | std::ios::binary);
      create_data.close();
      head_file.open(head_path, std::ios::in | std::ios::out | std::ios::binary);
      data_file.open(data_path, std::ios::in | std::ios::out | std::ios::binary);
    } else {
      head_file.seekg(0);
      head_file.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    }
  }

  void metas_read(std::vector<BlockMeta>& metas) {
    head_file.clear();
    head_file.seekg(0);
    head_file.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    metas.resize(file_header.block_count);
    if (!metas.empty()) head_file.read(reinterpret_cast<char*>(metas.data()), sizeof(BlockMeta) * metas.size());
  }
  void metas_write(std::vector<BlockMeta>& metas) {
    head_file.clear();
    head_file.seekp(0);
    head_file.write(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    if (!metas.empty()) head_file.write(reinterpret_cast<char*>(metas.data()), sizeof(BlockMeta) * metas.size());
  }
  void block_read(int i, BlockData& data) {
    data_file.clear();
    data_file.seekg(static_cast<std::streamoff>(sizeof(BlockData)) * i);
    data_file.read(reinterpret_cast<char*>(&data), sizeof(BlockData));
  }
  void block_write(int i, BlockData& data) {
    data_file.clear();
    data_file.seekp(static_cast<std::streamoff>(sizeof(BlockData)) * i);
    data_file.write(reinterpret_cast<char*>(&data), sizeof(BlockData));
  }
  void block_insert(int i, int idx, BlockData& data, Entry& obj, std::vector<BlockMeta>& metas) {
    for (int j = metas[i].count; j >= idx; --j) data.entries[j + 1] = data.entries[j];
    data.entries[idx] = obj;
    metas[i].count++;
    metas[i].E_min = data.entries[1];
    metas[i].E_max = data.entries[metas[i].count];
    if (metas[i].count <= MAX_SIZE)
      block_write(i, data);
    else {
      BlockData data2 = BlockData{};
      BlockMeta cur2 = BlockMeta{};
      for (int j = 1; j <= metas[i].count - MAX_SIZE / 2; ++j) {
        data2.entries[j] = data.entries[j + MAX_SIZE / 2];
        data.entries[j + MAX_SIZE / 2] = Entry{};
      }
      cur2.count = metas[i].count - MAX_SIZE / 2;
      cur2.E_min = data2.entries[1];
      cur2.E_max = data2.entries[cur2.count];
      cur2.next_id = metas[i].next_id;

      metas[i].count = MAX_SIZE / 2;
      metas[i].E_min = data.entries[1];
      metas[i].E_max = data.entries[metas[i].count];

      int new_id;
      if (file_header.free_head != -1) {
        new_id = file_header.free_head;
        file_header.free_head = metas[new_id].next_id;
        metas[new_id] = cur2;
      } else {
        new_id = static_cast<int>(metas.size());
        metas.push_back(cur2);
        file_header.block_count++;
      }
      metas[i].next_id = new_id;
      block_write(i, data);
      block_write(new_id, data2);
    }
    metas_write(metas);
  }
  bool insert(const Key& key, const Value& value) {
    std::vector<BlockMeta> metas;
    metas_read(metas);
    Entry obj = {key, value};
    if (file_header.head_id == -1) {
      BlockMeta cur = BlockMeta{};
      cur.count = 1;
      cur.E_max = cur.E_min = obj;
      cur.next_id = -1;
      int id;
      if (file_header.free_head != -1) {
        id = file_header.free_head;
        file_header.free_head = metas[id].next_id;
        metas[id] = cur;
      } else {
        id = static_cast<int>(metas.size());
        metas.push_back(cur);
        file_header.block_count++;
      }
      file_header.head_id = id;
      BlockData data = BlockData{};
      data.entries[1] = obj;
      block_write(id, data);
      metas_write(metas);
      return true;
    }
    int cur_id = file_header.head_id;
    while (metas[cur_id].next_id != -1 && metas[cur_id].E_max < obj) {
      cur_id = metas[cur_id].next_id;
    }
    BlockData data = BlockData{};
    block_read(cur_id, data);
    int idx = static_cast<int>(std::lower_bound(data.entries + 1, data.entries + metas[cur_id].count + 1, obj) - data.entries);
    if (idx <= metas[cur_id].count && data.entries[idx] == obj) return false;
    block_insert(cur_id, idx, data, obj, metas);
    return true;
  }
  bool erase(const Key& key, const Value& value) {
    std::vector<BlockMeta> metas;
    metas_read(metas);
    Entry obj = {key, value};
    int prev = -1;
    for (int i = file_header.head_id; i != -1; prev = i, i = metas[i].next_id) {
      BlockMeta& cur = metas[i];
      if (obj >= cur.E_min && obj <= cur.E_max) {
        BlockData data = BlockData{};
        block_read(i, data);
        int idx = static_cast<int>(std::lower_bound(data.entries + 1, data.entries + cur.count + 1, obj) - data.entries);
        if (idx <= cur.count && data.entries[idx] == obj) {
          for (int j = idx + 1; j <= cur.count; ++j) data.entries[j - 1] = data.entries[j];
          data.entries[cur.count] = Entry{};
          --cur.count;
          if (cur.count > 0) {
            cur.E_min = data.entries[1];
            cur.E_max = data.entries[cur.count];
          }
          if (cur.count < MAX_SIZE / 2 && cur.next_id != -1 && (cur.count == 0 || metas[cur.next_id].count + cur.count <= MAX_SIZE / 2)) {
            BlockData nxt_data = BlockData{};
            int tmp = cur.next_id;
            BlockMeta& nxt = metas[cur.next_id];
            block_read(cur.next_id, nxt_data);
            cur.next_id = nxt.next_id;

            for (int j = cur.count + 1; j <= cur.count + nxt.count; ++j) {
              data.entries[j] = nxt_data.entries[j - cur.count];
            }
            cur.count += nxt.count;
            cur.E_min = data.entries[1];
            cur.E_max = data.entries[cur.count];
            for (int j = 1; j <= nxt.count; ++j) nxt_data.entries[j] = Entry{};
            nxt = BlockMeta{};
            nxt.next_id = file_header.free_head;
            file_header.free_head = tmp;
            block_write(tmp, nxt_data);
          } else if (cur.count == 0 && (cur.next_id == -1)) {
            if (prev == -1) {
              file_header.head_id = -1;
            } else {
              metas[prev].next_id = -1;
            }
            cur = BlockMeta{};
            cur.next_id = file_header.free_head;
            file_header.free_head = i;
          }
          block_write(i, data);
          metas_write(metas);
          return true;
        }
        return false;
      } else if (obj < cur.E_min) {
        break;
      }
    }
    return false;
  }
  std::vector<Value> find(const Key& key) {
    std::vector<Value> Ans;
    Ans.clear();
    std::vector<BlockMeta> metas;
    metas_read(metas);
    if (file_header.head_id == -1) return Ans;
    for (int i = file_header.head_id; i != -1; i = metas[i].next_id) {
      BlockMeta& cur = metas[i];
      if (key >= cur.E_min.key && key <= cur.E_max.key) {
        BlockData data = BlockData{};
        block_read(i, data);
        int idx = static_cast<int>(std::lower_bound(data.entries + 1, data.entries + cur.count + 1, key, [](const Entry& e, const Key& k) { return e.key < k; }) - data.entries);
        for (; idx <= cur.count; ++idx) {
          if (data.entries[idx].key > key)
            break;
          else
            Ans.push_back(data.entries[idx].value);
        }
      } else if (key < cur.E_min.key)
        break;
    }
    return Ans;
  }
  void traverseAll(const std::function<void(const Key& key, const Value& value)>& fn) {
    std::vector<BlockMeta> metas;
    metas_read(metas);
    for (int cur = file_header.head_id; cur != -1; cur = metas[cur].next_id) {
      BlockData data = BlockData{};
      block_read(cur, data);
      for (int idx = 1; idx <= metas[cur].count; ++idx) {
        fn(data.entries[idx].key, data.entries[idx].value);
      }
    }
  }
};
