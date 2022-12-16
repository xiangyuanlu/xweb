#ifndef XBAT_MULTIPART_PARSER_H
#define XBAT_MULTIPART_PARSER_H
#include "../../common/typedef.h"
#include "../../common/string_util.h"

using namespace std;

class PartParser {
public:
    PartParser();
    PartParser(const PartParser &) = delete;
    PartParser &operator=(const PartParser &) = delete;
    ~PartParser();

    void bind(const string &partContent);

    string content();
    int contentSize();

    string fileName();
    string name();
    string contentType();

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

    void bind(const string &totalBody);
    PartParser *partParser(int index);
    int partCount();

private:
    int m_nMultiPartCount; //文件个数
    string m_sBoundary; //分割字符串
    std::vector<PartParser *> m_vctPartParser;
    std::vector<string> m_vctPartContent;
    std::vector<int> m_vctPartLength;
};

#endif //XBAT_MULTIPART_PARSER_H
