#pragma once
#include<string>
#include<vector>
#include"common/types.h"
#include<cstdint>
class CommandParser{
  public:
    static bool tokenize(const std::string &line,std::vector<std::string>& tokens);
    static bool parseShow(const std::vector<std::string>&tokens,ShowQuery& out);
    static bool parseModify(const std::vector<std::string>&tokens,ModifyParams&out);
    static bool parsePrice(const std::string &s,int64_t &out_val);
};