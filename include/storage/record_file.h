#pragma once
#include<string>
#include<fstream>

template<class T>
class RecordFile{
  public:
    explicit RecordFile (const std::string &filename);
    int append(const T &record);
    bool read(int id,T &out);
    bool write(int id,const T&record);
    int size() const;
  private:
    std::fstream file;
    struct Header{int free_head=-1;int count=0;};
    Header header;
};
