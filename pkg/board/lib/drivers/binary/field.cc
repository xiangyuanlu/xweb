#include <iostream>
#include <sstream>
#include "common/log.h"
#include "parser/parser.h"
#include "field.h"

namespace xbrother {
    namespace binary_driver {
        Field::Field() :
                len_(0),
                padding_(FieldPadding::none),
                parse_func_name_(""),
                parse_func_param_("") {
        }

        Field::~Field() {
        }

        string Field::GetName() {
            return name_;
        }

        int Field::GetLen() const {
            return len_;
        }

        FieldSource Field::GetFieldSource() const {
            return source_;
        }

        void Field::GetDefault(byte *buf, int len) const {
            if (default_.empty()) {
                Errorf("field %s default is emptry", name_.c_str());
                return;
            }
            for (unsigned int i = 0; i < (len_ < (unsigned int)len ? len_ : (unsigned int)len); i++) {
                buf[i] = default_[i];
            }
        }

        void Field::GetDefault(std::vector<byte> &buf) const {
            if (default_.size() < len_) {
                Errorf("field %s default size:%d < len_ %d", name_.c_str(), default_.size(), len_);
                return;
            }
            for (unsigned int i = 0; i < len_; i++) {
                buf.push_back(default_[i]);
            }
        }

        bool Field::Encode(const string &src, std::vector<byte> &buf) {
            //1,解析
            if (!parse_func_name_.empty()) {
                if (!xbrother::parser::Encode(parse_func_name_, src, parse_func_param_, buf)) {
                    if (Log::getLog().IsDebugEnabled()) {
                        Errorf("field(%s) encode(%s) failed", name_.c_str(), parse_func_param_.c_str());
                    }
                    return false;
                }
            } else {
                for (auto i = src.begin(); i != src.end(); i++) {
                    buf.push_back((*i));
                }
            }
            int len = len_;
            Infof("%s len_<0 len = %d", __FUNCTION__, len);
            if (len_ <= 0) {
                len = buf.size();
                Infof("%s len_<0 len = %d", __FUNCTION__, len);
            }
            //2,补位
            unsigned int appendlen = len - buf.size();
            if (padding_ != FieldPadding::none && !padvalue_.empty() && appendlen > 0) {
                std::vector<byte> appendvalue;
                while (appendvalue.size() < appendlen) {
                    appendvalue.assign(padvalue_.begin(), padvalue_.end());
                }
                if (appendvalue.size() > appendlen) {
                    //C++11 ֧ 支持
                    appendvalue.resize(appendlen);
                }
                if (padding_ == FieldPadding::left) {
                    buf.insert(buf.begin(), appendvalue.begin(), appendvalue.end());
                }
            }
            Infof("%s len_<0 len = %d", __FUNCTION__, len);
            if (buf.size() > len) {
                //截断
                buf.resize(len);
            } else if (buf.size() < len) {
                Warnf("field(%s) expect len(%ld) real len(%ld) will padding 0x00", name_.c_str(), len_, buf.size());
                //不足补0x00
                if (padding_ == FieldPadding::left) {
                    buf.insert(buf.begin(), len - buf.size(), 0x00);
                } else {
                    buf.resize(len);
                }
            }

            return true;
        }

        bool Field::Encode(const string &src, byte *des, size_t len) {
            std::vector<byte> buf;
            if (!Encode(src, buf)) {
                Errorf("field %s encode fail", name_.c_str());
                return false;
            }
            for (unsigned int i = 0; i < (buf.size() < len ? buf.size() : len); i++) {
                des[i] = buf[i];
            }
        }

        void Field::setName(const string &name) {
            name_ = name;
        }

        void Field::setDesc(const string &desc) {
            desc_ = desc;
        }

        void Field::setLen(int len) {
            if (len >= -1)
                len_ = len;
        }

        void Field::setSource(FieldSource source) {
            source_ = source;
        }

        void Field::setPadding(FieldPadding mode, const string &value) {
            padding_ = mode;
            if (padding_ == FieldPadding::none) {
                return;
            }
            if (value.empty()) {
                padvalue_.push_back(0x00);
                return;
            }
            //hex to bin
            int len = value.size();
            padvalue_.reserve(len / 2);
            for (int i = 0; i < len; i += 2) {
                unsigned int element;
                std::istringstream strhex(value.substr(i, 2));
                strhex >> std::hex >> element;
                padvalue_.push_back(static_cast<byte>(element));
            }
        }

        void Field::setParseFunc(const string &func) {
            unsigned int pos = func.find('(');
            if (pos == string::npos) {
                parse_func_name_.assign(func);
                return;
            }
            parse_func_name_.assign(func.substr(0, pos));
            pos++;
            if ((func.size() - pos - 1) > 0) {
                parse_func_param_.assign(func.substr(pos, func.size() - pos - 1));
            }
        }

        void Field::setDefault(const std::vector<byte> &v) {
            if (len_ == 0)
                len_ = v.size();
            default_.assign(v.begin(), v.end());
        }

        bool Field::compare(const std::vector<byte> &data) {
            return data == default_;
        }

        const string &Field::getParseFuncName() const {
            return parse_func_name_;
        }

    } // namespace binary_driver
} // namespace xbrother