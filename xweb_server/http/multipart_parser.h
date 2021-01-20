#ifndef XWEB_MULTIPART_PARSER_H
#define XWEB_MULTIPART_PARSER_H
#include <list>
#include "common/string.h"
using namespace std;

class PartParser {
public:
    PartParser();
    PartParser(const PartParser &) = delete;
    PartParser &operator=(const PartParser &) = delete;
    ~PartParser();

    void Bind(const string &partContent);

    string Content();
    int ContentSize();

    string FileName();
    string Name();
    string ContentType();

private:
    void mapHeader();
    void mapSerialize(const string &src);

private:
    string m_sContent;
    std::vector<string> m_vctContent;
    map<string, string> m_mapHeader;
};

class MultiPartParser {
public:
    MultiPartParser(const string &boundary);
    MultiPartParser(const MultiPartParser &) = delete;
    MultiPartParser &operator=(const MultiPartParser &) = delete;
    ~MultiPartParser();

    void Bind(const string &totalBody);
    PartParser *PartParser(int index);
    int PartCount();

private:
    int m_nMultiPartCount; //文件个数
    string m_sBoundary; //分割字符串
    std::list<PartParser *> m_vctPartParser;
};

#endif //XWEB_MULTIPART_PARSER_H
