#pragma once

#include <string>
#include <vector>
using namespace std;
namespace xbrother {
namespace binary_driver {
#define DATAFIELD "data"
typedef unsigned char byte;
// FieldSource 数据来源
// 0. receive: 数据来源于设备回包;
// 1. protocolfile: 数据来源于协议描述文件中的默认值，直接使用default值进行编码
// 2. templatefile: 数据来源于测点配置表，使用field.Name去找点表的参数
// 3. userinput: 数据来源于用户输入(连接参数)，数值取自CreateProtocol中的param
// 4. flow: 数据来源于流程参数输入
// 5. action: 数据来源于Action
enum FieldSource : byte {
  receive = 0,
  protocolfile,
  templatefile,
  userinput,
  flow,
  action
};

// FieldPadding 补位方式
// node,不补位；left,左补；right，右补
enum FieldPadding : byte { none, left, right };

class Field {
 public:
  Field();

  ~Field();

  string GetName();

  int GetLen() const;

  bool compare(const std::vector<byte> &data);

  FieldSource GetFieldSource() const;

  void GetDefault(byte *buf, int len) const;

  void GetDefault(std::vector<byte> &buf) const;

  bool Encode(const string &src, byte *des, size_t len);

  bool Encode(const string &src, std::vector<byte> &buf);

  void setName(const string &name);

  void setDesc(const string &desc);

  void setLen(int len);

  void setSource(FieldSource source);

  void setPadding(FieldPadding mode, const string &value);

  void setParseFunc(const string &func);

  void setDefault(const std::vector<byte> &v);

  const string &getParseFuncName() const;

 private:
  FieldSource source_;
  FieldPadding padding_;
  // len_
  // 取值范围：等于0，表示长度由default_确定；大于0，输入决定；小于0，一般为回报数据确定
  int len_;
  std::vector<byte> default_;
  std::vector<byte> padvalue_;
  string name_;
  string desc_;
  string parse_func_name_;
  string parse_func_param_;
};
}  // namespace binary_driver
}  // namespace xbrother
