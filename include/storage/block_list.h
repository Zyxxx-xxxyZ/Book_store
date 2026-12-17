#pragma once

#include<string>
#include<functional>
#include<vector>
#include<iostream>
template<typename Key,typename Value,int MAX_SIZE=400>
class BlockList{
  public:
    BlockList(const std::string &head_file,const std::string &data_file);
    bool insert(const Key &key,const Value &value);
    bool erase(const Key &key,const Value &value);
    std::vector<Value>find(const Key &key);
    void traverseAll(const std::function<void(const Key &key,const Value &value)>& fn) ;
  private:
    struct Entry{Key key; Value value;};
    struct BlockMeta{Entry E_min,E_max; int count,data_id,next_id; };
    struct BlockData{Entry entries[MAX_SIZE];};
};

