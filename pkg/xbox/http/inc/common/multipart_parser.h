#pragma once
#include <list>
#include "common/string.h"

using namespace std;
enum PartType {
    Part_File,
    Part_Index,
    Part_Filename,
    Part_End,
    Part_VOL_STD,
    Part_I_LOAD,
    Part_SOC_PARAM,
    Part_None,
};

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
    PartType GetPartType();

private:
    void mapHeader();
    void mapSerialize(const string &src);

private:
    string m_sContent;
    std::vector<string> m_vctContent;
    map<string, string> m_mapHeader;
    PartType m_eType;
};

class MultiPartParser {
public:
    MultiPartParser(const string &boundary);
    MultiPartParser(const MultiPartParser &) = delete;
    MultiPartParser &operator=(const MultiPartParser &) = delete;
    ~MultiPartParser();

    void Bind(const string &totalBody);
    PartParser *GetPartParser(int index);
    int PartCount();

private:
    int m_nMultiPartCount; //文件个数
    string m_sBoundary; //分割字符串
    std::vector<PartParser *> m_vctPartParser;
};

