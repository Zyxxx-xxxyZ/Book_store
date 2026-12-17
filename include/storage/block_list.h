#pragma once

#include<string>
#include<functional>
#include<vector>
#include<fstream>
template<typename Key,typename Value,int MAX_SIZE=400>
class BlockList{
  public:
    BlockList(const std::string &head_file,const std::string &data_file);
    bool insert(const Key &key,const Value &value);
    bool erase(const Key &key,const Value &value);
    std::vector<Value>find(const Key &key);
    void traverseAll(const std::function<void(const Key &key,const Value &value)>& fn) ;
  private:
    std::fstream head_file;
    std::fstream data_file;
    struct FileHeader{int head_id=-1;int block_count=0;int free_head=-1;};
    FileHeader file_header; 
    struct Entry{
      Key key; 
      Value value;
      bool operator <(const Entry &o) const {
        return key<o.key||(key==o.key&&value<o.value);
      }
      bool operator ==(const Entry &o) const {
        return key==o.key&&value==o.value;
      }
      bool operator >(const Entry &o) const {
        return !(key<o.key||(key==o.key&&value<o.value));
      }
    };
    
    struct BlockMeta{Entry E_min,E_max; int count,data_id,next_id; };
    struct BlockData{Entry entries[MAX_SIZE];};
};

