#include "packet_actions.h"

#include "check_func.h"
#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/util/byte_to_hex.h"
#include "lib/util/x_split.h"
#include "local_func.h"
#include "parser/parser.h"

namespace xbrother {
namespace action {
UpdateFieldAction::UpdateFieldAction(const std::vector<string> &params) {
  setParams(params);
}

void UpdateFieldAction::setParams(const std::vector<string> &params) {
  //"type=len;field=len;relation_field=data;func_source=action;func="
  for (auto &i : params) {
    unordered_map<string, string> buf;
    xbrother::util::SplitStringToMap(i, ';', '=', buf);
    shared_ptr<CalcParam> tmp = std::make_shared<CalcParam>();
    if (buf["type"] == "value") {
      tmp->calc_type = ACTION_T_VALUE;
    } else {
      tmp->calc_type = ACTION_T_LEN;
    }
    if (buf["func_source"] == "encode") {
      tmp->func_source = ACTION_F_ENCODE;
    } else if (buf["func_source"] == "action") {
      tmp->func_source = ACTION_F_LOCAL;
    } else {
      tmp->func_source = ACTION_F_DECODE;
    }
    tmp->rate = 1.0;
    if (buf.find("rate") != buf.end() && !buf["rate"].empty()) {
      tmp->rate = atof(buf["rate"].c_str());
      tmp->rate = tmp->rate == 0.0 ? 1.0 : tmp->rate;
    }
    string func = buf["func"];
    int pos = func.find('(');
    if (pos == string::npos) {
      tmp->func_name.assign(func);
    } else {
      tmp->func_name.assign(func.substr(0, pos));
      pos++;
      if ((func.size() - pos - 1) > 0) {
        tmp->func_params.assign(func.substr(pos, func.size() - pos - 1));
      }
    }
    tmp->field_name = buf["field"];
    xbrother::util::SplitString(buf["relation_field"], ',', false,
                                tmp->relation_fields);
    calc_len_fields_[buf["field"]] = tmp;
  }
}

int UpdateFieldAction::Do(const Packet &packet,
                          const unordered_map<string, string> &params,
                          PacketValue *pv) {
  std::vector<cbyte> buf;
  std::vector<cbyte> tmp_buf;
  string tmp_str;
  //获取接收的全部值
  pv->GetPacketValue(buf);
  if (buf.empty()) {
    return ACTION_NODE_EMPTY;
  }
  int index = 0;
  int len = 0;
  int pos = 0;
  for (auto &field : packet.getFields()) {
    len = field->GetLen();
    if (len <= 0) {
      len = pv->GetFieldValueLen(index);
      if (len < 0) {
        return ACTION_UPDATE_FIELD;
      }
    }
    if ((pos + len) > buf.size()) {
      return ACTION_RECV_LEN_LESS;
    }
    switch (field->GetFieldSource()) {
      case FieldSource::receive:
      case FieldSource::action:
        if (!field->getParseFuncName().empty()) {
          tmp_buf.clear();
          if ((pos + len) >= buf.size()) {
            tmp_str.assign(buf.begin() + pos, buf.end());
          } else {
            tmp_str.assign(buf.begin() + pos, buf.begin() + pos + len);
          }
          if (!field->Encode(tmp_str, tmp_buf)) {
            Errorf("field(%s) encode failed", field->GetName().c_str());
            return ACTION_PARAMS_ERROR;
          }
          pv->SetFieldValue(index, tmp_buf);
        } else {
          pv->SetFieldValue(index, &buf[pos], len);
        }
    }
    auto info = calc_len_fields_.find(field->GetName());
    if (info != calc_len_fields_.end()) {
      // TODO 增加其它方式
      if (info->second->calc_type == ACTION_T_LEN) {
        if (calc_len(index, info->second, packet, pv) != SUCCESS_X) {
          Errorf("UpdateFieldAction: calc(%s) len field(%s)",
                 info->second->func_name.c_str(), field->GetName().c_str());
          return ACTION_PARAMS_ERROR;
        }
      }
    }
    pos += len;
    index++;
  }
  return 0;
}

int UpdateFieldAction::calc_len(int index,
                                const shared_ptr<CalcParam> &calc_info,
                                const Packet &packet, PacketValue *pv) {
  int f_len = -1;
  std::vector<unsigned char> buf;
  auto field = packet.GetField(index);
  if (field == nullptr) {
    Errorf("%s not found field %d", __FUNCTION__, index);
    return ACTION_ERROR;
  }
  switch (field->GetFieldSource()) {
    case FieldSource::protocolfile:
    case FieldSource::templatefile:
    case FieldSource::userinput:
      field->GetDefault(buf);
      break;
    default:
      pv->GetFieldValue(index, buf);
  }
  switch (calc_info->func_source) {
    case ACTION_F_LOCAL:
      f_len = CalcLenFunc(calc_info->func_name, buf.data(), buf.size());
      break;
    case ACTION_F_DECODE:
      int64_t v = 0;
      if (xbrother::parser::Decode(calc_info->func_name, buf,
                                   calc_info->func_params, v) != SUCCESS_X) {
        f_len = -1;
      } else {
        f_len = static_cast<int>(v);
      }
      break;
  }
  if (f_len < 0) return ACTION_ERROR;
  int r_len = static_cast<int>(f_len * calc_info->rate);
  Infof("UpdateFieldAction calc_len r_len:%d", r_len);
  // TODO 有BUG 当fields长度为: >0 -1 >0 计算错误
  //仅当fields长度为: >0 >0 ... -1 才有效
  for (auto &item : calc_info->relation_fields) {
    auto r_field = packet.GetField(item);
    int r_field_index = packet.GetFieldIndex(item);
    if (r_field == nullptr) continue;
    if (r_field->GetLen() < 0) {
      pv->SetAutoLenFieldLen(r_field_index, r_len);
      break;
    }
    r_len -= r_field->GetLen();
    if (r_len < 0) r_len = 0;
  }

  return SUCCESS_X;
}

CheckAction::CheckAction(const std::vector<string> &params) {
  pos_ = 0;
  len_ = 0;
  mode_ = 0;
  setParams(params);
}

bool CheckAction::setParams(const std::vector<string> &params) {
  unordered_map<string, string> kv;
  for (auto &i : params) {
    unordered_map<string, string> buf;
    xbrother::util::SplitStringToMap(i, ';', '=', buf);
    kv.insert(buf.begin(), buf.end());
  }
  field_ = kv["field"];
  endian_ = kv["endian"];
  func_ = kv["func"];
  if (kv["mode"] == "check") mode_ = 1;
  if (kv["data"] == "value") {
    pos_ = atoi(kv["start"].c_str());
    len_ = atoi(kv["end"].c_str());
  } else {
    star_ = kv["start"];
    end_ = kv["end"];
  }

  return true;
}

int CheckAction::Do(const Packet &packet,
                    const unordered_map<string, string> &params,
                    PacketValue *pv) {
  int field_index = packet.GetFieldIndex(field_);
  if (field_index < 0 || pv == nullptr) {
    Errorf("CheckAction: params error(%s=%d)", field_.c_str(), field_index);
    return ACTION_PARAMS_ERROR;
  }
  if (len_ == 0 && end_.empty()) {
    Errorf("CheckAction: params error(len_=0,end_=empty)");
    return ACTION_PARAMS_ERROR;
  }

  //获取接收的原始数据
  std::vector<cbyte> buf;
  pv->GetPacketValue(buf);
  if (buf.empty()) return ACTION_NODE_EMPTY;
  int pos = 0;
  int end_pos = 0;
  if (len_ != 0) {
    pos = pos_;
    end_pos = len_;
    if (len_ < 0) {
      end_pos = buf.size() + len_;
    }
  } else {
    int count = 0;
    for (auto &i : packet.getFields()) {
      if (i->GetName() == star_) pos = count;
      switch (i->GetFieldSource()) {
        case FieldSource::protocolfile:
        case FieldSource::templatefile:
        case FieldSource::userinput:
          count += i->GetLen();
          break;
        default:
          count += pv->GetFieldValueLen(packet.GetFieldIndex(i->GetName()));
      }
      if (i->GetName() == end_) {
        end_pos = count - 1;
        break;
      }
    }
  }
  if (pos >= buf.size() || end_pos < 0 || pos < 0 || end_pos < pos ||
      (end_pos - pos) >= buf.size()) {
    Errorf("CheckAction: params error(pos=%d,end_pos=%d,size=%d)", pos, end_pos,
           buf.size());
    return ACTION_PARAMS_ERROR;
  }
  std::vector<cbyte> data;
  CalcCheck(func_, &buf[pos], end_pos - pos + 1, endian_, data);
  if (data.empty()) {
    Errorf("CheckAction: params error(func=%s not support)", func_.c_str());
    return ACTION_PARAMS_ERROR;
  }
  if (mode_ == 1) {
    auto field = packet.GetField(field_index);
    if (field == nullptr) {
      Errorf("CheckAction: field not found(%s=%d)", field_.c_str(),
             field_index);
      return ACTION_PARAMS_ERROR;
    }
    switch (field->GetFieldSource()) {
      case FieldSource::protocolfile:
      case FieldSource::templatefile:
      case FieldSource::userinput:
        if (field->compare(data)) return SUCCESS_X;
        if (Log::getLog().IsDebugEnabled()) {
          Errorf("Check Value(%s) not equal",
                 xbrother::util::ByteToHex(data).c_str());
        }
        return ACTION_CHECK_FIELD;
      default:
        if (pv->CompareFieldValue(field_index, data)) return SUCCESS_X;
        if (Log::getLog().IsDebugEnabled()) {
          Errorf("Check Value(%s) not equal",
                 xbrother::util::ByteToHex(data).c_str());
        }
        return ACTION_CHECK_FIELD;
    }
  } else {
    pv->SetFieldValue(field_index, data);
    pv->UpdatePacketValue();
  }

  return SUCCESS_X;
}

LenAction::LenAction(const std::vector<string> &params) : rate_(1.0) {
  setParams(params);
}

int LenAction::Do(const Packet &packet,
                  const unordered_map<string, string> &params,
                  PacketValue *pv) {
  int64_t len = 0;
  for (auto &item : relation_fields_) {
    auto r_field = packet.GetField(item);
    if (r_field == nullptr) {
      return ACTION_PARAMS_ERROR;
    }
    switch (r_field->GetFieldSource()) {
      case FieldSource::templatefile:
      case FieldSource::protocolfile:
      case FieldSource::userinput:
        len += r_field->GetLen();
        break;
      case FieldSource::action:
        if (r_field->GetLen() > 0) {
          len += r_field->GetLen();
        } else {
          len += pv->GetFieldValueLen(packet.GetFieldIndex(item));
        }
        break;
      default:
        len += pv->GetFieldValueLen(packet.GetFieldIndex(item));
    }
  }
  auto len_field = packet.GetField(field_);
  if (len_field == nullptr) {
    Errorf("LenAction: len field(%s) not found", field_.c_str());
    return ACTION_PARAMS_ERROR;
  }
  std::vector<unsigned char> buf;
  if (!len_field->Encode(std::to_string(static_cast<int64_t>(len * rate_)),
                         buf)) {
    Errorf("LenAction: len field(%s) encode failed", field_.c_str());
    return ACTION_PARAMS_ERROR;
  }

  int index = packet.GetFieldIndex(field_);
  pv->SetFieldValue(index, buf);
  pv->UpdatePacketValue();
  return SUCCESS_X;
}

void LenAction::setParams(const std::vector<string> &params) {
  unordered_map<string, string> kv;
  for (auto &i : params) {
    unordered_map<string, string> buf;
    xbrother::util::SplitStringToMap(i, ';', '=', buf);
    kv.insert(buf.begin(), buf.end());
  }
  field_ = kv["field"];
  xbrother::util::SplitString(kv["relation_field"], ',', false,
                              relation_fields_);
  if (kv.find("rate") != kv.end()) {
    rate_ = atof(kv["rate"].c_str());
  }
  if (rate_ <= 0) {
    rate_ = 1.0;
  }
}

int ValidateAction::Do(const Packet &packet,
                       const unordered_map<string, string> &params,
                       PacketValue *pv) {
  int index = 0;
  int len = 0;
  int pos = 0;
  std::vector<cbyte> buf;
  pv->GetPacketValue(buf);
  if (buf.empty()) {
    return ACTION_NODE_EMPTY;
  }
  for (auto &field : packet.getFields()) {
    len = field->GetLen();
    if (len < 1) {
      len = pv->GetFieldValueLen(index);
      if (len < 0) {
        return ACTION_VALIDATE_FIELD;
      }
    }
    if ((pos + len) > buf.size()) {
      return ACTION_RECV_LEN_LESS;
    }
    std::vector<cbyte> f_data(buf.begin() + pos, buf.begin() + pos + len);
    if (fields_.find(field->GetName()) != fields_.end()) {
      switch (field->GetFieldSource()) {
        case FieldSource::protocolfile:
        case FieldSource::templatefile:
        case FieldSource::userinput:
          if (!field->compare(f_data)) {
            if (Log::getLog().IsDebugEnabled()) {
              Errorf("validate action: field(%s) value(%s) not equal",
                     field->GetName().c_str(),
                     xbrother::util::ByteToHex(f_data).c_str());
            }
            return ACTION_VALIDATE_FIELD;
          }
          break;
        default:
          if (!pv->CompareFieldValue(index, f_data)) {
            if (Log::getLog().IsDebugEnabled()) {
              Errorf("validate action: field(%s) value(%s) not equal",
                     field->GetName().c_str(),
                     xbrother::util::ByteToHex(f_data).c_str());
            }
            return ACTION_VALIDATE_FIELD;
          }
      }
    }
    pos += len;
    index++;
  }
  return SUCCESS_X;
}

ValidateAction::ValidateAction(const std::vector<string> &params) {
  setParams(params);
}

void ValidateAction::setParams(const std::vector<string> &params) {
  unordered_map<string, string> kv;
  for (auto &i : params) {
    unordered_map<string, string> buf;
    xbrother::util::SplitStringToMap(i, ';', '=', buf);
    kv.insert(buf.begin(), buf.end());
  }
  std::vector<string> names;
  xbrother::util::SplitString(kv["fields"], ',', false, names);
  for (auto &name : names) {
    fields_[name] = true;
  }
}
}  // namespace action
}  // namespace xbrother
