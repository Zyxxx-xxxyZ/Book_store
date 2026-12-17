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
    static bool parseInt(const std::string& s,int& out_val) ;
    static bool isValidUserIdOrPwd(const std::string &s) ;
    static bool isValidUsername (const std::string &s);
    static bool isValidIsbn(const std::string &s);
    static bool isValidBookText(const std::string &s);
    static bool splitKeywords(const std::string &raw,std::vector<std::string>& out);
    
};