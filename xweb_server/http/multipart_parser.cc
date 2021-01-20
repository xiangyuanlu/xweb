#include "multipart_parser.h"
#include "lib/log/log.h"
#include "utils.h"

/*-----------------------------------MultiPartParser Begin---------------------------------------*/
MultiPartParser::MultiPartParser(const string &boundary) {
    m_sBoundary = "--" + boundary;
    m_vctPartParser.clear();
    m_nMultiPartCount = 0;
}

MultiPartParser::~MultiPartParser() {
    while (m_vctPartParser.size() > 0) {
        PartParser *parser = m_vctPartParser.front();
        m_vctPartParser.erase(m_vctPartParser.begin());
        delete parser;
    }
}

void MultiPartParser::Bind(const string &totalBody) {
    //先boundary尾去掉
    string endBoundary = m_sBoundary + "--";
    std::vector<string> vctContent = String::Split(totalBody, endBoundary);
    if (vctContent.size() == 0) {
        Errorf("MultiPartParser bind: cannot found useful content");
        return;
    }
    string usefulContent = vctContent.at(0);

    //再根据boundary进行切割各块内容，并交给PartParser去处理
    std::vector<string> vctPart = String::Split(usefulContent, m_sBoundary);
    for (auto &part : vctPart) {
        PartParser *parser = new PartParser();
        parser->Bind(part);
        m_vctPartParser.push_back(parser);
    }
}

PartParser *MultiPartParser::PartParser(int index) {
    if (m_vctPartParser.size() <= 0 || m_vctPartParser.size() <= index) {
        Errorf("MultiPartParser partParser: cannot found useful content");
        return nullptr;
    }

    return m_vctPartParser.at(index);
}

int MultiPartParser::PartCount() {
    return m_vctPartParser.size();
}

/*-----------------------------------PartParser Begin---------------------------------------*/
PartParser::PartParser() {
    m_sContent = "";
    m_vctContent.clear();
    m_mapHeader.clear();
}

PartParser::~PartParser() {
}

void PartParser::Bind(const string &fileBody) {
    string boundaryString = "\n\r\n";
    m_vctContent = String::Split(fileBody, boundaryString);
    if (m_vctContent.size() < 2) {
        Errorf("error: PartParser m_vctContent size: %d < 2", m_vctContent.size());
        return;
    }
    m_sContent.clear();
    int contentStartPos = m_vctContent.at(0).size() + boundaryString.size();
    m_sContent = fileBody.substr(contentStartPos, fileBody.size()); //去掉head和换行分隔符，将剩余内容认为是文件数据
    if (m_sContent.size() > 2) {
        m_sContent = m_sContent.substr(0, m_sContent.size() - 2);
    }
    mapHeader();
}

string PartParser::Content() {
    return m_sContent;
}

int PartParser::ContentSize() {
    return m_sContent.size();
}

string PartParser::ContentType() {
    auto iter = m_mapHeader.find("Content-Type");
    if (iter != m_mapHeader.end()) {
        return m_mapHeader["Content-Type"];
    }
    return "";
}

string PartParser::FileName() {
    auto iter = m_mapHeader.find("filename");
    if (iter != m_mapHeader.end()) {
        return m_mapHeader["filename"].substr(1, m_mapHeader["filename"].size() - 2);
    }
    return "";
}

void PartParser::mapHeader() {
    std::vector<string> vctHeader = String::Split(m_vctContent.at(0), "\r\n");
    for (int i = 0; i < vctHeader.size(); i++) {
        mapSerialize(vctHeader.at(i));
    }
}

//Content-Disposition: form-data; name="abcdefg"; filename="abcdef.txt"; Content-Type: text/plain，将该字符串转化成map格式
void PartParser::mapSerialize(const string &src) {
    //切割;
    std::vector<string> vctString = String::Split(src, "; ");
    std::vector<string> tempVectString;
    for (int i = 0; i < vctString.size(); i++) {
        size_t pos = vctString.at(i).find(": ");
        if (pos > 0 && pos != string::npos) { //切割:
            tempVectString.clear();
            tempVectString = String::Split(vctString.at(i), ": ");
            m_mapHeader[tempVectString.at(0)] = tempVectString.at(1);
            continue;
        }
        pos = vctString.at(i).find("=");
        if (pos > 0 && pos != string::npos) {//切割=
            tempVectString.clear();
            tempVectString = String::Split(vctString.at(i), "=");
            m_mapHeader[tempVectString.at(0)] = tempVectString.at(1);
        }
    }
}


string PartParser::Name() {
    auto iter = m_mapHeader.find("name");
    if (iter != m_mapHeader.end()) {
        return m_mapHeader["name"].substr(1, m_mapHeader["name"].size() - 2);
    }
    return "";
}
