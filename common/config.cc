#include "config.h"
#include <Poco/FileStream.h>
#include <iostream>
#include <fstream>
using namespace std;
XwebConfig *XwebConfig::m_pInstance = nullptr;

XwebConfig::XwebConfig() {
}

XwebConfig::~XwebConfig() {
}

void XwebConfig::Init(const string& filePath) {
    try {
        Poco::FileInputStream f(filePath);
        parser_.parse(f);
        if ( parser_.result().type() != typeid(Poco::JSON::Object::Ptr) ) {
            return;
        }
        Poco::JSON::Object::Ptr obj = parser_.result().extract<Poco::JSON::Object::Ptr>();
        if (obj->size() == 0 ) {
            return;
        }
    } catch(...) {
        return;
    }
    return;
}

string XwebConfig::GetString(const string& module,const string& key) const {
  string value("");
  try {
    Poco::JSON::Object::Ptr obj = parser_.result().extract<Poco::JSON::Object::Ptr>();
    if (obj->get(module).isEmpty()) {
      return value;
    }
    Poco::JSON::Object::Ptr groups = obj->get(module).extract<Poco::JSON::Object::Ptr>();
    if (groups->get(key).isEmpty()) {
      return value;
    }
    value = groups->get(key).toString();
  } catch(...) {
    return value;
  }
  return value;
}

bool XwebConfig::GetModule(const string &module, unordered_map<string, string> &params) {
    try {
        Poco::JSON::Object::Ptr obj = parser_.result().extract<Poco::JSON::Object::Ptr>();
        if (obj->get(module).isEmpty()) {
            return false;
        }
        Poco::JSON::Object::Ptr groups = obj->get(module).extract<Poco::JSON::Object::Ptr>();

        for (auto & g: groups->getNames()) {
            params[g] = groups->get(g).convert<std::string>();
        }
    } catch (...) {
        return false;
    }
    return true;
}
