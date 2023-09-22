#include "auth_manager.h"

#include <openssl/des.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <uuid/uuid.h>

#include <bitset>
#include <cstring>
#include <ctime>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;
//////加密
const string public_key = "cornmeal";  //共享密钥

// static string Des_Run(const string &in, const string &key, string type);
//  void Des_SetKey(const string &key);
// static void F_func(bitset<32> &in, const bitset<48> &ki, int type);
// static void S_func(bitset<32> &out, const bitset<48> &in, int type);
//  static void Transform64_64(bitset<64> &out, const bitset<64> &in, const int
//  *table, int len); static void Transform48_32(bitset<48> &out, const
//  bitset<32> &in, const int *table, int len); static void
//  Transform32_32(bitset<32> &out, const bitset<32> &in, const int *table, int
//  len); static void Transform(bitset<64> &out, const bitset<64> &in, const int
//  *table, int len); static void Xor(bitset<32> &ina, const bitset<32> &inb);
// static void ByteToBit(bitset<64> &out, const string &in);
// static void BitToByte(string &out, const bitset<64> &in);

//排列选择表1，分左右
const static int PC1_Table[56] = {
    57, 49, 41, 33, 25, 17, 9,  1,  58, 50, 42, 34, 26, 18, 10, 2,  59, 51, 43,
    35, 27, 19, 11, 3,  60, 52, 44, 36, 63, 55, 47, 39, 31, 23, 15, 7,  62, 54,
    46, 38, 30, 22, 14, 6,  61, 53, 45, 37, 29, 21, 13, 5,  28, 20, 12, 4};
//排列选择表2
const static int PC2_Table[48] = {
    14, 17, 11, 24, 1,  5,  3,  28, 15, 6,  21, 10, 23, 19, 12, 4,
    26, 8,  16, 7,  27, 20, 13, 2,  41, 52, 31, 37, 47, 55, 30, 40,
    51, 45, 33, 48, 44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32};

const static int LOOP_Table[16] = {1, 1, 2, 2, 2, 2, 2, 2,
                                   1, 2, 2, 2, 2, 2, 2, 1};

//初始置换表
const static int IP_Table[64] = {
    58, 50, 42, 34, 26, 18, 10, 2, 60, 52, 44, 36, 28, 20, 12, 4,
    62, 54, 46, 38, 30, 22, 14, 6, 64, 56, 48, 40, 32, 24, 16, 8,
    57, 49, 41, 33, 25, 17, 9,  1, 59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7};
//最终置换表，初始置换表的逆
const static int IPR_Table[64] = {
    40, 8, 48, 16, 56, 24, 64, 32, 39, 7, 47, 15, 55, 23, 63, 31,
    38, 6, 46, 14, 54, 22, 62, 30, 37, 5, 45, 13, 53, 21, 61, 29,
    36, 4, 44, 12, 52, 20, 60, 28, 35, 3, 43, 11, 51, 19, 59, 27,
    34, 2, 42, 10, 50, 18, 58, 26, 33, 1, 41, 9,  49, 17, 57, 25};
//扩展表
const static int E_Table[48] = {32, 1,  2,  3,  4,  5,  4,  5,  6,  7,  8,  9,
                                8,  9,  10, 11, 12, 13, 12, 13, 14, 15, 16, 17,
                                16, 17, 18, 19, 20, 21, 20, 21, 22, 23, 24, 25,
                                24, 25, 26, 27, 28, 29, 28, 29, 30, 31, 32, 1};
//排列混合表
const static int P_Table[32] = {16, 7, 20, 21, 29, 12, 28, 17, 1,  15, 23,
                                26, 5, 18, 31, 10, 2,  8,  24, 14, 32, 27,
                                3,  9, 19, 13, 30, 6,  22, 11, 4,  25};

const static int S_Box[8][64] = {
    {// S1
     14, 4,  13, 1, 2,  15, 11, 8,  3,  10, 6,  12, 5,  9,  0, 7,
     0,  15, 7,  4, 14, 2,  13, 1,  10, 6,  12, 11, 9,  5,  3, 8,
     4,  1,  14, 8, 13, 6,  2,  11, 15, 12, 9,  7,  3,  10, 5, 0,
     15, 12, 8,  2, 4,  9,  1,  7,  5,  11, 3,  14, 10, 0,  6, 13},
    {// S2
     15, 1,  8,  14, 6,  11, 3,  4,  9,  7, 2,  13, 12, 0, 5,  10,
     3,  13, 4,  7,  15, 2,  8,  14, 12, 0, 1,  10, 6,  9, 11, 5,
     0,  14, 7,  11, 10, 4,  13, 1,  5,  8, 12, 6,  9,  3, 2,  15,
     13, 8,  10, 1,  3,  15, 4,  2,  11, 6, 7,  12, 0,  5, 14, 9},
    {// S3
     10, 0,  9,  14, 6, 3,  15, 5,  1,  13, 12, 7,  11, 4,  2,  8,
     13, 7,  0,  9,  3, 4,  6,  10, 2,  8,  5,  14, 12, 11, 15, 1,
     13, 6,  4,  9,  8, 15, 3,  0,  11, 1,  2,  12, 5,  10, 14, 7,
     1,  10, 13, 0,  6, 9,  8,  7,  4,  15, 14, 3,  11, 5,  2,  12},
    {// S4
     7,  13, 14, 3, 0,  6,  9,  10, 1,  2, 8, 5,  11, 12, 4,  15,
     13, 8,  11, 5, 6,  15, 0,  3,  4,  7, 2, 12, 1,  10, 14, 9,
     10, 6,  9,  0, 12, 11, 7,  13, 15, 1, 3, 14, 5,  2,  8,  4,
     3,  15, 0,  6, 10, 1,  13, 8,  9,  4, 5, 11, 12, 7,  2,  14},
    {// S5
     2,  12, 4,  1,  7,  10, 11, 6,  8,  5,  3,  15, 13, 0, 14, 9,
     14, 11, 2,  12, 4,  7,  13, 1,  5,  0,  15, 10, 3,  9, 8,  6,
     4,  2,  1,  11, 10, 13, 7,  8,  15, 9,  12, 5,  6,  3, 0,  14,
     11, 8,  12, 7,  1,  14, 2,  13, 6,  15, 0,  9,  10, 4, 5,  3},
    {// S6
     12, 1,  10, 15, 9, 2,  6,  8,  0,  13, 3,  4,  14, 7,  5,  11,
     10, 15, 4,  2,  7, 12, 9,  5,  6,  1,  13, 14, 0,  11, 3,  8,
     9,  14, 15, 5,  2, 8,  12, 3,  7,  0,  4,  10, 1,  13, 11, 6,
     4,  3,  2,  12, 9, 5,  15, 10, 11, 14, 1,  7,  6,  0,  8,  13},
    {// S7
     4,  11, 2,  14, 15, 0, 8,  13, 3,  12, 9, 7,  5,  10, 6, 1,
     13, 0,  11, 7,  4,  9, 1,  10, 14, 3,  5, 12, 2,  15, 8, 6,
     1,  4,  11, 13, 12, 3, 7,  14, 10, 15, 6, 8,  0,  5,  9, 2,
     6,  11, 13, 8,  1,  4, 10, 7,  9,  5,  0, 15, 14, 2,  3, 12},
    {// S8
     13, 2,  8,  4, 6,  15, 11, 1,  10, 9,  3,  14, 5,  0,  12, 7,
     1,  15, 13, 8, 10, 3,  7,  4,  12, 5,  6,  11, 0,  14, 9,  2,
     7,  11, 4,  1, 9,  12, 14, 2,  0,  6,  10, 13, 15, 3,  5,  8,
     2,  1,  14, 7, 4,  10, 8,  13, 15, 12, 9,  0,  3,  5,  6,  11}};

bitset<64> g_key;
bitset<48> g_subKeys[16];

//左移
bitset<28> RotateL(bitset<28> &in, int loop) {
  bitset<28> s;
  for (int i = 0; i < 28 - loop; i++) {
    s[i + loop] = in[i];
  }
  for (int i = 0; i < loop; i++) {
    s[i] = in[28 - loop + i];
  }
  return s;
}

//生成轮密钥
void Des_SetKey() {
  // PC1置换
  string preexchange = g_key.to_string();  //置换前
  string afterexchange = "";               //置换结果
  for (int i = 0; i < 56; i++) {
    afterexchange.append(preexchange.substr(PC1_Table[i] - 1, 1));
  }
  bitset<56> keyPermuted(afterexchange);

  //
  for (int i = 0; i < 16; ++i) {
    //
    bitset<28> leftPart, rightPart;
    for (int j = 0; j < 28; ++j) {
      leftPart[j] = keyPermuted[j + 28];
      rightPart[j] = keyPermuted[j];
    }

    //
    leftPart = RotateL(leftPart, LOOP_Table[i]);
    rightPart = RotateL(rightPart, LOOP_Table[i]);
    for (int j = 0; j < 28; ++j) {
      keyPermuted[j + 28] = leftPart[j];
      keyPermuted[j] = rightPart[j];
    }  //根据移动进行修改
    //
    bitset<56> combined;
    for (int j = 0; j < 28; ++j) {
      combined[j + 28] = leftPart[j];
      combined[j] = rightPart[j];
    }
    //
    string preexchange = combined.to_string();  //置换前
    string afterexchange = "";                  //置换结果
    for (int j = 0; j < 48; j++) {
      afterexchange.append(preexchange.substr(PC2_Table[j] - 1, 1));
      bitset<48> collect(afterexchange);
      g_subKeys[i] = collect;
    }
  }
}

//初始置换
bitset<64> Transform64_64(bitset<64> &out, const bitset<64> &in,
                          const int *table, int len) {
  string preexchange = in.to_string();  //置换前
  string afterexchange = "";            //置换结果
  for (int i = 0; i < len; i++) {
    afterexchange.append(preexchange.substr(table[i] - 1, 1));
  }
  bitset<64> collect(afterexchange);
  out = collect;
  return out;
}
//扩展置换
bitset<48> Transform48_32(bitset<48> &out, const bitset<32> &in,
                          const int *table, int len) {
  string preexchange = in.to_string();  //置换前
  string afterexchange = "";            //置换结果
  for (int i = 0; i < len; i++) {
    afterexchange.append(preexchange.substr(table[i] - 1, 1));
  }
  bitset<48> collect(afterexchange);
  out = collect;
  return out;
}

bitset<32> Transform32_32(bitset<32> &out, const bitset<32> &in,
                          const int *table, int len) {
  string preexchange = in.to_string();  //置换前
  string afterexchange = "";            //置换结果
  for (int i = 0; i < len; i++) {
    afterexchange.append(preexchange.substr(table[i] - 1, 1));
  }
  bitset<32> collect(afterexchange);
  out = collect;
  return out;
}

//异或处理
void Xor(bitset<32> &ina, const bitset<32> &inb) { ina ^= inb; }
void Xor48(bitset<48> &ina, const bitset<48> &inb) { ina ^= inb; }

string Des_Run(string in, int type) {
  string out;
  int len = in.length();  //获取密码长度
  int group = len / 64;   //分块解码，获取分块数

  // DES_ecb
  for (int i = 0; i < group; ++i) {
    string block = in.substr(i * 64, 64);  //获取分块
    bitset<64> inputBits(block);  //将分块存在bitset里方便处理

    // 初始置换
    bitset<64> temp1 = Transform64_64(temp1, inputBits, IP_Table, 64);
    inputBits = temp1;

    // 分割
    bitset<32> leftPart, rightPart;
    for (int j = 0; j < 32; ++j) {
      leftPart[j] = inputBits[j + 32];
      rightPart[j] = inputBits[j];
    }

    if (type != 1) {
      // Decryption 解码
      for (int j = 15; j >= 0; j--) {
        bitset<32> temp = rightPart;  //获取右侧
                                      //扩展置换
        bitset<48> expanded;
        expanded = Transform48_32(expanded, temp, E_Table, 48);

        //与轮密钥异或
        expanded ^= g_subKeys[j];

        // s盒替代
        string substituted = expanded.to_string();
        string neo_substituted = "";
        string splitterm = "";
        int splitterm_c;   //行数据
        int splitterm_d;   //列数据
        int locationdata;  //位置数据
        string termpart = "";
        for (int i = 0; i < 8; i++) {                //分成8组处理
          splitterm = substituted.substr(i * 6, 6);  //获取6位的片段
          splitterm_c = stoi(splitterm.substr(0, 1)) * 2 +
                        stoi(splitterm.substr(5, 1));  //获取行数据
          splitterm_d = stoi(splitterm.substr(1, 1)) * 8 +
                        stoi(splitterm.substr(2, 1)) * 4 +
                        stoi(splitterm.substr(3, 1)) * 2 +
                        stoi(splitterm.substr(4, 1));  //获取列数据
          locationdata =
              S_Box[i][(splitterm_c)*16 + splitterm_d];  //获取位置数据
          termpart =
              termpart.append(bitset<4>(locationdata).to_string());  //获取
        }

        // p盒置换
        bitset<32> tmepp;
        bitset<32> substituted_bit(termpart);
        tmepp = Transform32_32(tmepp, substituted_bit, P_Table, 32);

        //异或处理
        rightPart = tmepp;
        rightPart ^= leftPart;

        //左右交换
        leftPart = temp;
        if (j == 0) {
          bitset<32> exchangetemp;
          exchangetemp = rightPart;
          rightPart = leftPart;
          leftPart = exchangetemp;
        }
      }
      //组合
      bitset<64> combined;
      for (int j = 0; j < 32; ++j) {
        combined[j] = rightPart[j];
        combined[j + 32] = leftPart[j];
      }
      //最终置换
      bitset<64> finalchange;
      finalchange = Transform64_64(finalchange, combined, IPR_Table, 64);
      combined = finalchange;
      out += combined.to_string();
    }
  }
  return out;
}

/*转换
void ByteToBit(bitset<64> &out, const string &in) {
  for (int i = 0; i < 8; ++i) {
    for (int j = 0; j < 8; ++j) {
      out[i * 8 + j] = (in[i] >> (7 - j)) & 0x1;
    }
  }
}

void BitToByte(string &out, const bitset<64> &in) {
  for (int i = 0; i < 8; ++i) {
    char byte = 0;
    for (int j = 0; j < 8; ++j) {
      byte |= (in[i * 8 + j] << (7 - j));
    }
    out += byte;
  }
}*/

//去除填充返回原码
string remove(string inputtext) {
  if (!inputtext.empty()) {  //确保存在输入
    string padding =
        inputtext.substr(inputtext.length() - 8, 8);  //获取填充的字符的字节流
    int paddingnum = stoi(padding, nullptr, 2);  //获取填充的数个数，
    inputtext = inputtext.substr(
        0, inputtext.length() - 8 * paddingnum);  //去除填充的字符
  } else
    ;
  inputtext = inputtext.substr(64, inputtext.length() - 128);  //去除前后8位的盐
  string truecode = "";                                        //原始字符
  string temp;                                                 //临时变量
  int x;                                                       //临时变量
  for (size_t i = 0; i < inputtext.length(); i += 8) {         //逐个获取
    temp = inputtext.substr(0 + i, 8);                         ////临时存储
    x = stoi(temp.substr(0, 4), nullptr, 2) * 16 +
        stoi(temp.substr(4, 4), nullptr, 2);  //转为十进制数
    truecode += char(x);                      //字符拼接
  }
  return truecode;  //返回未填充未加密的原码
}

/*生成密钥
string generatekey(){
    string keyvalue="";
    unsigned long currentTime = time(nullptr);//获取时间戳
    unsigned long timeWindow  = currentTime / 600; //获取时间窗口
    string timeSpot = timeWindow + "";//转为string类型
    timeSpot+=public_key;//组合
    hash<string> hash_fn;
    string str_hash = to_string(hash_fn(timeSpot));//哈希计算
    str_hash=str_hash.substr(0,4)+str_hash.substr(str_hash.length()-4,4);//获取8个字符组成密钥
    keyvalue=str_hash;
    cout<<str_hash<<endl;//测试
    return keyvalue;
}*/

///////
AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {}

AuthManager::~AuthManager() {}

bool AuthManager::Init(const string &authFile) {
  m_sAuthFile = authFile;
  CJsonObject authObj;
  if (!authObj.ParseFile(authFile)) {
    return false;
  }

  CJsonObject usersObj = authObj["users"];
  if (!usersObj.IsArray()) {
    return false;
  }

  for (int i = 0; i < usersObj.GetArraySize(); i++) {
    string account;
    string password;
    usersObj[i].Get("account", account);
    usersObj[i].Get("password", password);
    //增加解码
    //公钥
    string publickey =
        "0110000101101100011101100110011100111001001110000011011000110011";
    string private_key = "";
    bitset<64> gg(publickey);  //存储密钥比特流
    g_key = gg;
    Des_SetKey();  //设置密码
    // private_key=generatekey();
    //临时对明文容错处理--前端修改后删除
    if (account != "admin") {
      string encrycode_account = account;
      string encrycode_password = password;
      account = remove(Des_Run(encrycode_account, -1));
      password = remove(Des_Run(encrycode_password, -1));
    }
    m_mAccountMap[account] = password;
  }

  CJsonObject cacheObj;
  if (!cacheObj.ParseFile("/tmp/auth_cache.json")) {
    return true;
  }

  if (!cacheObj["sessions"].IsArray()) {
    return true;
  }

  for (int i = 0; i < cacheObj["sessions"].GetArraySize(); i++) {
    string session;
    int timestamp;
    string account;

    cacheObj["sessions"][i].Get("session", session);
    cacheObj["sessions"][i].Get("timestamp", timestamp);
    cacheObj["sessions"][i].Get("account", account);
    std::pair<int, string> x;
    x.first = timestamp;
    x.second = account;
    m_mSessionMap[session] = x;
  }

  return true;
}

// Login 使用host，account，password
// 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
bool AuthManager::Login(const string &host, const string &account,
                        const string &password, string &session) {
  m_mt.lock();
  auto passwd = m_mAccountMap[account];
  m_mt.unlock();
  if (passwd != password) {
    return false;
  }
  genUUID(session);
  m_mt.lock();
  // 每次登陆，先扫描一次，清理掉过期的session
  int now = time(NULL);
  std::vector<string> delSessions;
  for (auto &iter : m_mSessionMap) {
    if (now - iter.second.first > 3600) {
      // 超时
      delSessions.push_back(iter.first);
    }
  }
  for (auto &s : delSessions) {
    m_mSessionMap.erase(s);
  }
  std::pair<int, string> x;
  x.first = now;
  x.second = account;
  m_mSessionMap[session] = x;
  cacheSession();
  m_mt.unlock();

  return true;
}

bool AuthManager::cacheSession() {
  CJsonObject cacheObj;
  cacheObj.AddEmptySubArray("sessions");
  for (auto &iter : m_mSessionMap) {
    CJsonObject sessionObj;
    sessionObj.Set("session", iter.first);
    sessionObj.Set("timestamp", iter.second.first);
    sessionObj.Set("account", iter.second.second);

    cacheObj["sessions"].Add(sessionObj);
  }
  cacheObj.SaveFile("/tmp/auth_cache.json");
  return true;
}

bool AuthManager::Logout(const string &session) {
  m_mt.lock();
  m_mSessionMap.erase(session);
  cacheSession();
  m_mt.unlock();
  return true;
}

bool AuthManager::ChangePassword(const string &cookie,
                                 const string &oldPassword,
                                 const string &newPassword) {
  map<string, string> cookieMap;
  String::ToMap(cookie, cookieMap);
  m_mt.lock();
  auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
  m_mt.unlock();
  auto username = x.second;

  CJsonObject authObj;
  if (!authObj.ParseFile(m_sAuthFile)) {
    return false;
  }

  CJsonObject &usersObj = authObj["users"];
  if (!usersObj.IsArray()) {
    return false;
  }

  for (int i = 0; i < usersObj.GetArraySize(); i++) {
    string account;
    usersObj[i].Get("account", account);
    if (username != account) {
      continue;
    }
    string password;
    usersObj[i].Get("password", password);
    if (oldPassword != password) {
      return false;
    }
    m_mt.lock();
    m_mAccountMap[account] = newPassword;
    m_mt.unlock();
    usersObj[i].Set("password", newPassword);
  }
  if (!authObj.SaveFile(m_sAuthFile)) {
    m_mt.lock();
    m_mAccountMap[username] = oldPassword;
    m_mt.unlock();
    return false;
  }
  return true;
}

bool AuthManager::CheckAuth(const string &ip, const string &cookie) {
  map<string, string> cookieMap;
  String::ToMap(cookie, cookieMap);
  m_mt.lock();
  auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
  m_mt.unlock();
  if (x.first == 0) {
    // 未登录过
    return false;
  }

  if (time(NULL) - x.first > 3600) {
    //登录超时
    return false;
  }
  // 更新时间戳
  m_mt.lock();
  x.first = time(NULL);
  m_mt.unlock();

  return true;
}
