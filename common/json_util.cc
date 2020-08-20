#include <fstream>

#include <Poco/FileStream.h>

#include "json_util.h"

/*-------------------------------------------JsonParser-----------------------------------------------------------------*/

/*-------------------------------------------JsonObject-----------------------------------------------------------------*/
JsonObject::JsonObject() {
    clear();
}

JsonObject::~JsonObject() {

}

JSON::Object JsonObject::getObject() {
    return m_object;
}

void JsonObject::clear() {
    m_object.clear();
}

void JsonObject::addObject(const string &key, const Dynamic::Var &value) {
    m_object.set(key, value);
}

void JsonObject::setValue(const string &key, const Dynamic::Var &value) {
    m_object.set(key, value);
}

void JsonObject::addMap(map<Dynamic::Var, Dynamic::Var> mapContent) {
    auto iter = mapContent.begin();
    while (iter != mapContent.end()) {
        m_object.set(iter->first, iter->second);
        iter++;
    }
}

string JsonObject::toString() {
    stringstream jsonStream;
    m_object.stringify(jsonStream, 3);
    return jsonStream.str();
}

void JsonObject::setSucceed() {
    addObject("error_code", "00");
    addObject("error_msg", "Succeed");
}

void JsonObject::setSucceedWithData(const string &key, const Dynamic::Var &value) {
    addObject(key, value);
    setSucceed();
}

void JsonObject::setFail(E_ERROR err) {
    addObject("error_code", to_string(err));
    addObject("error_msg", ErrorString[err].str);
}

void JsonObject::setFailWithData(const string &key, const Dynamic::Var &value, E_ERROR err) {
    addObject(key, value);
    setFail(err);
}

/*--------------------------------------------------------JsonArray----------------------------------------------------*/
JsonArray::JsonArray() {
    clear();
}
JsonArray::~JsonArray() {

}

void JsonArray::clear() {
    m_array.clear();
}

JSON::Array JsonArray::getArray() {
    return m_array;
}

int JsonArray::size() {
    return m_array.size();
}

void JsonArray::addObject(const JSON::Object &object) {
    m_array.add(object);
}

void JsonArray::setValue(unsigned int index, const Dynamic::Var& value) {
    m_array.set(index, value);
}


string JsonArray::getString(int index) {
    //先获取指针
    JSON::Array::ConstIterator iter = m_array.begin();
    int i = 0;
    for (; iter != m_array.end(); iter++, i++) {
        if (i == index) {
            return iter->toString();
        }
    }
    return "";
}

string JsonArray::toString() {
    stringstream jsonStream;
    m_array.stringify(jsonStream, 3);
    return jsonStream.str();
}

/*------------------------------------------------JsonParser------------------------------------------------------------*/

JsonParser::JsonParser() {
}
JsonParser::~JsonParser() {
}

JsonParser::JsonParser(const string &content) {
    bind(content);
}

E_ERROR JsonParser::bind(const string &contentString) {
    JSON::Parser parser;
    parser.reset();
    Dynamic::Var jsonVar = parser.parse(contentString);
    m_pContentObj = jsonVar.extract<JSON::Object::Ptr>();
    if (m_pContentObj.get() == nullptr) {
        Errorf("JsonParser, content is illegal:%s", contentString.c_str());
        return ERROR_READ_FAIL;
    }
    if (m_pContentObj->size() == 0) {
        Errorf("JsonParser bind fail, size == 0");
        return ERROR_READ_FAIL;
    }
    auto iter = m_pContentObj->begin();
    for (; iter != m_pContentObj->end(); iter++) {
        m_mapKey2Value[iter->first] = iter->second;
    }
    toJsonObject();
}

E_ERROR JsonParser::bindFile(const string &filePath) {
    try {
        FileInputStream f(filePath);
        JSON::Parser parser;
        parser.parse(f);
        if (parser.result().type() != typeid(JSON::Object::Ptr)) {
            Errorf("JsonParser bind fail:not jason type");
            return ERROR_READ_FAIL;
        }
        m_pContentObj = parser.result().extract<JSON::Object::Ptr>();
        if (m_pContentObj->size() == 0) {
            Errorf("JsonParser bindFile fail, size == 0");
            return ERROR_READ_FAIL;
        }
        auto iter = m_pContentObj->begin();
        for (; iter != m_pContentObj->end(); iter++) {
            m_mapKey2Value[iter->first] = iter->second;
        }
        toJsonObject();
    } catch(...) {
        Errorf("JsonParser bind fail, exception == 0");
        return ERROR_READ_FAIL;
    }
    return ERROR_NONE;
}

unordered_map<string, Var> JsonParser::getMapContent() {
    return m_mapKey2Value;
}

void JsonParser::setMapContent(const unordered_map<string, Var> &mapContent) {
    m_mapKey2Value.clear();
    auto iter = mapContent.begin();
    while (iter != mapContent.end()) {
        m_mapKey2Value[iter->first] = iter->second;
        iter++;
    }
    toJsonObject();
}

JSON::Object JsonParser::getObject() {
    return m_jsonObject.getObject();
}

int JsonParser::getArrayLen(const string &arrayName) {
    JSON::Array::Ptr pArray = m_pContentObj->getArray(arrayName);
    JSON::Array::ConstIterator it = pArray->begin();
    int len = 0;
    for (; it != pArray->end(); it++) {
        len++;
    }
    return len;
}

//getJsonArrayIdxContent: 获取json数组中第index个对象，并转化为string值
E_ERROR JsonParser::getArrayString(const string &arrayName, int index, string &content) {
    JSON::Array::Ptr pArray = m_pContentObj->getArray(arrayName);
    JSON::Array::ConstIterator iter = pArray->begin();
    int i = 0;
    for (; iter != pArray->end(); iter++, i++) {
        if (i == index) {
            content = iter->toString();
            return ERROR_NONE;
        }
    }
    return ERROR_READ_FAIL;
}

//getJsonArrayIdxContent: 获取json数组中第index个对象，并转化为string值
E_ERROR JsonParser::getArrayString(const string &arrayName, std::vector<string>& arr) {
    JSON::Array::Ptr pArray = m_pContentObj->getArray(arrayName);
    JSON::Array::ConstIterator iter = pArray->begin();
    for (; iter != pArray->end(); iter++) {
        string content = iter->toString();
        arr.push_back(content);
    }
    return ERROR_NONE;
}

E_ERROR JsonParser::outputToFile(const string &path) {

    string output = m_jsonObject.toString();
    if (output.size() == 0) {
        Errorf("outputToFile fail:%s", path.c_str());
        return ERROR_WRITE_FAIL;
    }

    ofstream fd(path, ios::out);
    fd << output;
    fd.close();
    return ERROR_NONE;
}

void JsonParser::toJsonObject() {
    auto iter = m_mapKey2Value.begin();
    m_jsonObject.clear();
    for (; iter != m_mapKey2Value.end(); iter++) {
        m_jsonObject.addObject(iter->first, iter->second);
    }
}

string JsonParser::toString() {
    return m_jsonObject.toString();
}

E_ERROR JsonParser::setValue(const string &key, const Dynamic::Var &value) {
    m_jsonObject.setValue(key, value);
    return ERROR_NONE;
}

JsonArray JsonParser::getJsonArray(const string &key) {
    JsonArray retArray;
    string arrayString;
    int arrayLen = getArrayLen(key);
    for (int i = 0; i < arrayLen; i++) {
        //先转化为string
        string tmp;
        if (getArrayString(key, i, tmp) == ERROR_NONE) {
            //再转化为JSON::Object
            JsonParser parser(tmp);
            retArray.addObject(parser.getObject());
        }
    }

    return retArray;
}
