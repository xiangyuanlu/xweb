#include "MiniExcelReader.h"
#include "minizip/mz_compat.h"
#include "tinyxml2/tinyxml2.h"
#include <stdio.h>
#include <math.h>
#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <stdexcept>
#include <exception>
#include <string>
#include "common/log.h"

#ifndef PATH_MAX
#define PATH_MAX 260
#endif

using namespace std;
namespace xbrother {
struct ZipEntryInfo
{
    unz64_file_pos pos;
    unsigned long int uncompressed_size;
};

class Zip
{
public:
    ~Zip();

    bool open(const char* file);
    bool openXML(const char* filename, tinyxml2::XMLDocument& doc);

private:
    unsigned char* getFileData(const char* filename, unsigned long& size);
    std::map<std::string, ZipEntryInfo> _files;
    unzFile _zipFile;
};

Zip::~Zip()
{
    unzClose(_zipFile);
}

bool Zip::open(const char* file)
{
    _zipFile = unzOpen64(file);
    if (!_zipFile)
        return false;
    char szCurrentFileName[PATH_MAX]={};
    unz_global_info64 ginfo;
    int err = unzGetGlobalInfo64(_zipFile, &ginfo);
    if (err == MZ_OK){
        std::string currentFileName;
        for (int i = 0; i < ginfo.number_entry; i++)
        {
            unz_file_info64 fileInfo;
            unzGetCurrentFileInfo64(_zipFile, &fileInfo, szCurrentFileName, sizeof(szCurrentFileName) - 1, nullptr, 0, nullptr, 0);
            currentFileName = szCurrentFileName;
            unz64_file_pos posInfo;
            if (unzGetFilePos64(_zipFile, &posInfo) == UNZ_OK)
            {
                ZipEntryInfo entry;
                entry.pos = posInfo;
                entry.uncompressed_size = (unsigned long int)fileInfo.uncompressed_size;
                _files[currentFileName] = entry;
            }
            unzGoToNextFile(_zipFile);
        }
        return true;
    }
    return false;
}

unsigned char* Zip::getFileData(const char* filename, unsigned long& size)
{
    unsigned char * pBuffer = NULL;
    auto it = _files.find(filename);
    if (it == _files.end()) return NULL;
    ZipEntryInfo fileInfo = it->second;
    int nRet = unzGoToFilePos64(_zipFile, &fileInfo.pos);
    if (UNZ_OK != nRet) return NULL;
    nRet = unzOpenCurrentFile(_zipFile);
    if (UNZ_OK != nRet) return NULL;
    pBuffer = new unsigned char[fileInfo.uncompressed_size];
    unzReadCurrentFile(_zipFile, pBuffer, fileInfo.uncompressed_size);
    size = fileInfo.uncompressed_size;
    unzCloseCurrentFile(_zipFile);
    return pBuffer;
}

bool Zip::openXML(const char* filename, tinyxml2::XMLDocument& doc)
{
    unsigned long size = 0;
    unsigned char* data = getFileData(filename, size);
    if (!data) return false;
    doc.Parse((const char*)data, size);
    if (data)
        delete[] data;
    return true;
}

Sheet::~Sheet()
{
    for (unsigned i = 0; i < _cells.size(); i++){
        delete _cells[i];
    }
}

Cell* Sheet::getCell(int row, int col)
{
    if (row < _dimension.firstRow || row > _dimension.lastRow)
        return nullptr;
    if (col < _dimension.firstCol || col > _dimension.lastCol)
        return nullptr;

    return _cells[toIndex(row, col)];
}

int Sheet::toIndex(int row, int col)
{
    return (row - 1) * (_dimension.lastCol - _dimension.firstCol + 1) + (col- _dimension.firstCol);
}

void ExcelFile::readWorkBook(const char* filename) {
    tinyxml2::XMLDocument doc;
    if (!_zip->openXML(filename, doc))
        return;
    tinyxml2::XMLElement* e;
    e = doc.FirstChildElement("workbook");
    e = e->FirstChildElement("sheets");
    e = e->FirstChildElement("sheet");
    while (e) {
        Sheet s;
        s._name = e->Attribute("name");
        if (e->FindAttribute("relationships:id")) {
            s._rid = e->Attribute("relationships:id");
        }
        if (e->FindAttribute("r:id")) {
            s._rid = e->Attribute("r:id");
        }

        s._sheetId = e->IntAttribute("sheetId");
        s._visible = (e->Attribute("state") && !strcmp(e->Attribute("state"), "hidden"));
        e = e->NextSiblingElement("sheet");
        _sheets.push_back(s);
    }
}

void ExcelFile::readWorkBookRels(const char* filename)
{
    tinyxml2::XMLDocument doc;
    if (!_zip->openXML(filename, doc)) return;
    tinyxml2::XMLElement* e = doc.FirstChildElement("Relationships");
    e = e->FirstChildElement("Relationship");
    while (e) {
        const char* rid = e->Attribute("Id");
        for (Sheet& sheet : _sheets) {
            if (sheet._rid == rid) {
                sheet._path = "xl/" + std::string(e->Attribute("Target"));
                break;
            }
        }
        e = e->NextSiblingElement("Relationship");
    }
}

void ExcelFile::readSharedStrings(const char* filename) {
    tinyxml2::XMLDocument doc;
    if (!_zip->openXML(filename, doc))
        return;
    tinyxml2::XMLElement* e;
    e = doc.FirstChildElement("sst");
    e = e->FirstChildElement("si");

    tinyxml2::XMLElement *t, *r;
    int i = 0;
    while (e) {
        t = e->FirstChildElement("t");
        i++;
        if (t) {
            const char* text = t->GetText();
            _sharedString.push_back(text ? text : "");
        } else {
            r = e->FirstChildElement("r");
            std::string value;
            while (r) {
                t = r->FirstChildElement("t");
                if (t->GetText()) {
                    value += t->GetText();
                }
                r = r->NextSiblingElement("r");
            }
            _sharedString.push_back(value);
        }
        e = e->NextSiblingElement("si");
    }
}

void ExcelFile::readStyles(const char* filename){
    tinyxml2::XMLDocument doc;
    _zip->openXML(filename, doc);
}

void ExcelFile::parseCell(const std::string& value, int& row, int& col) {
    int index = 0;
    col = 0;
    int arr[10];
    while (index < (int)value.length()){
        if (isdigit(value[index]))
            break;
        arr[index] = value[index] - 'A' + 1;
        index++;
    }

    for (int i = 0; i < index; i++) {
        col += (int)(arr[i] * pow(26, index - i - 1));
    }

    row = atoi(value.c_str() + index);
}

void ExcelFile::parseRange(const std::string& value, Range& range) {
    int index = value.find_first_of(':');

    if (index != -1) {
        parseCell(value.substr(0, index), range.firstRow, range.firstCol);
        parseCell(value.substr(index+1), range.lastRow, range.lastCol);
    } else {
        parseCell(value, range.firstRow, range.firstCol);
        range.lastCol = range.firstCol;
        range.lastRow = range.firstRow;
    }
}

bool ExcelFile::readSheet(Sheet& sh) {
    tinyxml2::XMLDocument doc;
    tinyxml2::XMLElement *root, *row, *c, *v, *d;
    if (!_zip->openXML(sh._path.c_str(), doc)) return false;
    root = doc.FirstChildElement("worksheet");
    d = root->FirstChildElement("dimension");
    if (d)
        parseRange(d->Attribute("ref"), sh._dimension);
    row = root->FirstChildElement("sheetData");
    row = row->FirstChildElement("row");
    int vecsize = (sh._dimension.lastCol - sh._dimension.firstCol + 1) * (sh._dimension.lastRow - sh._dimension.firstRow + 1);
    sh._cells.resize(vecsize);
    while (row) {
        int rowIdx = row->IntAttribute("r");
        c = row->FirstChildElement("c");
        while (c) {
            int colIdx = 0;
            parseCell(c->Attribute("r"), rowIdx, colIdx);
            int index = sh.toIndex(rowIdx, colIdx);
            const char *s, *t;
            v = c->FirstChildElement("v");
            t = c->Attribute("t");
            Cell* cell = new Cell;
            if (v) {
                s = v->GetText();
                if (s) {
                    if (t && !strcmp(t, "s")) {
                        cell->value = _sharedString[atoi(s)];
                        cell->type = "string";
                    } else {
                        cell->type = "unknow";
                        cell->value = s;
                    }
                }
            }
            if (index<vecsize) {
                sh._cells[index] = cell;
            }
            c = c->NextSiblingElement("c");
        }
        row = row->NextSiblingElement("row");
    }
    return true;
}

ExcelFile::~ExcelFile() {
    if (_zip)
        delete _zip;
}

bool ExcelFile::openBaseInfo(const char *filename) {
    _zip = new Zip();
    if (!_zip->open(filename))
        return false;
    readWorkBook("xl/workbook.xml");
    readWorkBookRels("xl/_rels/workbook.xml.rels");
    readSharedStrings("xl/sharedStrings.xml");
    readStyles("styles.xml");
    for (auto& s : _sheets) {
        if (s.getName()!="设备信息表") {
            continue;
        }
        if (!readSheet(s)) {
            string err = "sheetName:"+s.getName()+" bad format";
            throw std::invalid_argument(err);
        }
    }
    return true;
}

bool ExcelFile::open(const char* filename) {
    _zip = new Zip();
    if (!_zip->open(filename))
        return false;
    readWorkBook("xl/workbook.xml");
    readWorkBookRels("xl/_rels/workbook.xml.rels");
    readSharedStrings("xl/sharedStrings.xml");
    readStyles("styles.xml");
    for (auto& s : _sheets) {
        if (!readSheet(s)) {
            string err = "sheetName:"+s.getName()+" bad format";
            throw std::invalid_argument(err);
        }
    }
    return true;
}

Sheet* ExcelFile::getSheet(const char* name) {
    for (Sheet& sh : _sheets) {
        if (sh._name == name)
            return &sh;
    }
    return nullptr;
}
}