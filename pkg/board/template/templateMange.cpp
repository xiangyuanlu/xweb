#include "templateManage.h"
#include "label.h"
#include <exception>
#include "Poco/NumberParser.h"
#include <iostream>
#include "common/log.h"

using namespace std;
using namespace Poco;
namespace xbrother{
    templateManage::~templateManage() {}
    int Spot::ID() {
        auto result = getValue(label::Label_ID);
        if (std::get<1>(result) == false) {
            return 0;
        }
        try {
            return NumberParser::parse(std::get<0>(result));
        } catch(...) {
           return 0;
        }
    }

    string Spot::Name() {
        auto result = getValue(label::Label_SPointName);
        if (std::get<1>(result) == false) {
            return "";
        }
       return  std::get<0>(result);
    }

    double Spot::Rate() {
        auto result = getValue(label::Label_Transform1);
        if (std::get<1>(result) == false) {
            return 1.0;
        }
        try {
            return NumberParser::parseFloat(std::get<0>(result));
        } catch(...) {
            return 1.0;
        }
    }
    int Spot::Priority() {
        auto result = getValue(label::Label_Priority);
        if (std::get<1>(result) == false) {
            return 1;
        }
        try {
            auto isPriority = std::stoi(std::get<0>(result));
            return isPriority;
        } catch(...) {
            return 1;
        }
    }
    int Spot::Display() {
        auto result = getValue(label::Label_IsShow);
        if (std::get<1>(result) == false) {
            return 1;
        }
        try {
            auto isShow = std::stoi(std::get<0>(result));
            return isShow;
        } catch(...) {
            return 1;
        }
    }

    string Spot::ParseFunc() {
        auto result = getValue(label::Label_ParseFunc);
        if (std::get<1>(result) == false) {
            return "";
        }
        return std::get<0>(result);
    }

    string Spot::ConvertFunc() {
        auto result = getValue(label::Label_TransformFunc);
        if (std::get<1>(result) == false) {
            return "";
        }
        return std::get<0>(result);
    }

    string Spot::Mapper() {
        auto result = getValue(label::Label_StateMapp);
        if (std::get<1>(result) == false) {
            return "";
        }
        return std::get<0>(result);
    }
    string Spot::ValueType() {
        auto result = getValue(label::Label_DataType);
        if (std::get<1>(result) == false) {
            return "";
        }
        return std::get<0>(result);
    }

    string Spot::GetValue(const string  &labelName) {
        try {
            auto index = header_->at(labelName);
            if (index <= property_.size()) {
                return property_[index];
            }
            return "";
        } catch (std::out_of_range) {
            return "";
        }
    }

    tuple<string,bool> Spot::getValue(const string &labelName) {
        try {
           auto index = header_->at(labelName);
           if (index <= property_.size()) {
                return make_tuple(property_[index], true);
           }
           return std::make_tuple("",false);
        } catch (std::out_of_range) {
            if (labelName.find("变比") != string::npos) {
                if (header_->find(label::Label_Transform) != header_->end()) {
                    return make_tuple(property_[header_->at(label::Label_Transform)],true);
                }
                if (header_->find(label::Label_Transform2) != header_->end()) {
                    return make_tuple(property_[header_->at(label::Label_Transform2)],true);
                }
                if (header_->find(label::Label_Transform3) != header_->end()) {
                    return make_tuple(property_[header_->at(label::Label_Transform3)], true);
                }
            }
            return std::make_tuple("",false);
        }
    }
}
