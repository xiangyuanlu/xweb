#ifndef XWEB_JSONMANAGE_H
#define XWEB_JSONMANAGE_H

#include <Poco/JSON/Parser.h>
#include <Poco/JSON/JSONException.h>
#include <Poco/StreamCopier.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/JSON/Query.h>
#include <Poco/JSON/PrintHandler.h>

#include "../common/typedef.h"
#include "lib/log/log.h"

using namespace Poco::Dynamic;
using  namespace Poco;
using namespace std;
using namespace xbrother;

//用于构造Json Object
class JsonObject {
public:
    JsonObject();
    ~JsonObject();

    JSON::Object getObject();
    template <typename T>
    E_ERROR getValue(const string &key, T &value) {
        if (!m_object.has(key)) {
            Errorf("no %s", key.c_str());
            return ERROR_READ_FAIL;
        }
        value = m_object.getValue<T>(key);
        return ERROR_NONE;
    }

    void addObject(const string &key, const Dynamic::Var &value);
    void setValue(const string &key, const Dynamic::Var &value);

    void addMap(map<Dynamic::Var, Dynamic::Var> mapContent);

    string toString();

    void setSucceed();
    void setSucceedWithData(const string &key, const Dynamic::Var &value);
    void setFail(E_ERROR err = ERROR_UNKNOWN);
    void setFailWithData(const string &key, const Dynamic::Var &value, E_ERROR err = ERROR_UNKNOWN);

    void clear();

private:
    JSON::Object m_object;
};

class JsonArray {
public:
    JsonArray();
    ~JsonArray();
    JSON::Array getArray();
    int size();

    void clear();
    void addObject(const JSON::Object &object);
    //可设置如此格式：["0_101", "0_102"]
    void setValue(unsigned int index, const Dynamic::Var &value);

    template <typename T>
    E_ERROR getValue(int index, T &value) {
        if (index >= size()) {
            return ERROR_READ_FAIL;
        }

        value = m_array.getElement<T>(index);
        return ERROR_NONE;
    }

    //获取第i个对象转化为string
    string getString(int index);

    string toString();

private:
    JSON::Array m_array;
    unordered_map<string, Dynamic::Var> m_mapKey2Value;
};

class JsonParser {
public:
    JsonParser();
    JsonParser(const string &content);
    ~JsonParser();

    E_ERROR bind(const string &contentString);
    E_ERROR bindFile(const string &path);

    //获取JsonObject所有的键值对
    unordered_map<string, Var> getMapContent();
    void setMapContent(const unordered_map<string, Var> &mapContent);

    //使用模板，支持读取多种格式值
    template <typename T>
    E_ERROR getValue(const string &key, T &value) {
        if (m_mapKey2Value.find(key) == m_mapKey2Value.end()) {
            Errorf("not found %s", key.c_str());
            return ERROR_READ_FAIL;
        }
        value = m_mapKey2Value[key].convert<T>();
        return ERROR_NONE;
    }

    //根据arrayName获取数组长度
    int getArrayLen(const string &arrayName);
    //根据arrayName和Index获取数组的字符串，用于进一步解析
    E_ERROR getArrayString(const string &arrayName, int arrayIndex, string &content);
    E_ERROR getArrayString(const string &arrayName, std::vector<string> &arr);
    JsonArray getJsonArray(const string &key);

    //获取arrayName数组下第index个的键为key的值
    template <typename T>
    E_ERROR getArrayValue(const string &arrayName, int arrayIndex, const string &key, T &value) {
        JSON::Array::Ptr pArry = m_pContentObj->getArray(arrayName);
        JSON::Array::ConstIterator iter = pArry->begin();
        int idx = 0;
        for (; iter != pArry->end(); iter++, idx++) {
            if (idx == arrayIndex) {
                string arrayContent;
                arrayContent = iter->toString();
                JsonParser tempParser(arrayContent);
                tempParser.getValue<T>(key, value);
                return ERROR_NONE;
            }
        }
        return ERROR_READ_FAIL;
    }

    //更改数据
    E_ERROR setValue(const string &key, const Dynamic::Var &value);

    //转化为JsonObject，非JSON::object
    void toJsonObject();

    //返回JSON::Object
    JSON::Object getObject();
    string toString();

    E_ERROR outputToFile(const string &path);

private:
    JSON::Object::Ptr m_pContentObj;
    JsonObject m_jsonObject;
    unordered_map<string, Dynamic::Var> m_mapKey2Value;
};
#endif
