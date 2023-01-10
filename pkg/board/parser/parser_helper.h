#ifndef XBOARD2_PARSER_HELPER_H
#define XBOARD2_PARSER_HELPER_H

#include <cstdint>
#include <string>
#include <vector>

#include "Poco/Bugcheck.h"
using namespace std;
typedef unsigned char cbyte;
typedef std::vector<cbyte> bytes;

template <typename T, typename F>
class UnionType {
 public:
  UnionType() = default;

  UnionType(F value) : m_f(value) {}

  F &GetF() { return m_f; }

  T &GetT() { return m_t; }

  union {
    T m_t;
    F m_f;
  };
};

template <typename T, typename F>
inline void EBigEndialByte(F inData, bytes &data) {
  switch (sizeof(F)) {
    case 1:
      data.resize(1);
      data[0] = inData;
      break;
    case 2: {
      UnionType<T, F> value(inData);
      data.resize(2);
      data[0] = (cbyte)(value.GetT() >> 8);
      data[1] = (cbyte)(value.GetT());
      break;
    }
    case 4: {
      UnionType<T, F> value(inData);
      data.resize(4);
      data[0] = (cbyte)(value.GetT() >> 24);
      data[1] = (cbyte)(value.GetT() >> 16);
      data[2] = (cbyte)(value.GetT() >> 8);
      data[3] = (cbyte)(value.GetT());
      break;
    }
    case 8: {
      UnionType<T, F> value(inData);
      data.resize(8);
      data[0] = (cbyte)(value.GetT() >> 56);
      data[1] = (cbyte)(value.GetT() >> 48);
      data[2] = (cbyte)(value.GetT() >> 40);
      data[3] = (cbyte)(value.GetT() >> 32);
      data[4] = (cbyte)(value.GetT() >> 24);
      data[5] = (cbyte)(value.GetT() >> 16);
      data[6] = (cbyte)(value.GetT() >> 8);
      data[7] = (cbyte)(value.GetT());
      break;
    }
  }
}

template <typename T, typename F>
inline T DBigEndialByte(const bytes &data) {
  switch (sizeof(T)) {
    case 1: {
      UnionType<T, F> value;
      value.m_f = (F)data[0];
      return value.m_t;
    }
    case 2: {
      UnionType<T, F> value;
      value.m_f = (F)data[1] | ((F)data[0]) << 8;
      return value.m_t;
    }
    case 4: {
      UnionType<T, F> value;
      value.m_f = (F)data[3] | ((F)data[2]) << 8 | ((F)data[1]) << 16 |
                  ((F)data[0]) << 24;
      return value.m_t;
    }
    case 8: {
      UnionType<T, F> value;
      value.m_f = (F)data[7] | ((F)data[6]) << 8 | ((F)data[5]) << 16 |
                  ((F)data[4]) << 24 | ((F)data[3]) << 32 | ((F)data[2]) << 40 |
                  ((F)data[1]) << 48 | ((F)data[0]) << 56;
      return value.m_t;
    }
  }
}

// 只解析低8位有符号数据
template <typename T, typename F>
inline T NLDBigEndialByte(const bytes &data) {
  switch (sizeof(T)) {
    case 2:
      UnionType<T, F> value;
      if ((data[1] | 0x7f) == 0xff) {
        value.m_f = (F)(-1) * (256 - data[1]);
      } else {
        value.m_f = (F)data[1];
      }
      return value.m_t;
  }
}

// 2个字节不变
// 4个字节按2位转换
template <typename T, typename F>
inline T DBigEndialByte2(const bytes &data) {
  switch (sizeof(T)) {
    case 2: {
      UnionType<T, F> value;
      value.m_f = (F)data[1] | ((F)data[0]) << 8;
      return value.m_t;
    }
    case 4: {
      UnionType<T, F> value;
      value.m_f = ((F)data[3] | ((F)data[2]) << 8) |
                  (((F)data[1]) | ((F)data[0]) << 8) << 16;
      return value.m_t;
    }
  }
}

//特别指对L2的解码
template <typename T, typename F>
inline T DLittleEndialByte2(const bytes &data) {
  switch (sizeof(T)) {
    case 2: {
      UnionType<T, F> value;
      value.m_f = (F)data[0] | ((F)data[1]) << 8;
      return value.m_t;
    }
      // python return ExprAdapter(UBInt32(name), encoder=lambda obj, ctx: ((obj
      // & 4294901760) >> 16) + ((obj & 65535) << 16), decoder=lambda obj, ctx:
      // ((obj & 4294901760) >> 16) + ((obj & 65535) << 16))
    case 4: {
      UnionType<T, F> value;
      value.m_f = ((T)data[2]) << 24 | ((T)data[3]) << 16 | ((T)data[0]) << 8 |
                  ((T)data[1]);
      return value.m_t;
    }
  }
}

template <typename T, typename F>
inline void ELittleEndianByte(F inData, bytes &data) {
  switch (sizeof(F)) {
    case 1:
      data.resize(1);
      data[0] = (cbyte)(inData);
      break;
    case 2: {
      UnionType<T, F> value(inData);
      data.resize(2);
      data[0] = (cbyte)(value.GetT());
      data[1] = (cbyte)(value.GetT() >> 8);
      break;
    }
    case 4: {
      data.resize(4);
      UnionType<T, F> value(inData);
      data[0] = (cbyte)(value.GetT());
      data[1] = (cbyte)(value.GetT() >> 8);
      data[2] = (cbyte)(value.GetT() >> 16);
      data[3] = (cbyte)(value.GetT() >> 24);
      break;
    }
    case 8: {
      UnionType<T, F> value(inData);
      data.resize(8);
      data[0] = (cbyte)(value.GetT());
      data[1] = (cbyte)(value.GetT() >> 8);
      data[2] = (cbyte)(value.GetT() >> 16);
      data[3] = (cbyte)(value.GetT() >> 24);
      data[4] = (cbyte)(value.GetT() >> 32);
      data[5] = (cbyte)(value.GetT() >> 40);
      data[6] = (cbyte)(value.GetT() >> 48);
      data[7] = (cbyte)(value.GetT() >> 56);
      break;
    }
  }
}

template <typename T, typename F>
inline T DLittleEndialByte(const bytes &data) {
  switch (data.size()) {
    case 1: {
      UnionType<T, F> value;
      value.m_f = (F)data[0];
      return value.m_t;
    }
    case 2: {
      UnionType<T, F> value;
      value.m_f = (F)data[0] | ((F)data[1]) << 8;
      return value.m_t;
    }
    case 3: {
      UnionType<T, F> value;
      value.m_f = (F)data[0] | ((F)data[1]) << 8 | ((F)data[2]) << 16;
      return value.m_t;
    }
    case 4: {
      UnionType<T, F> value;
      value.m_f = (F)data[0] | ((F)data[1]) << 8 | ((F)data[2]) << 16 |
                  ((F)data[3]) << 24;
      return value.m_t;
    }
    case 8: {
      UnionType<T, F> value;
      value.m_f = (F)data[0] | ((F)data[1]) << 8 | ((F)data[2]) << 16 |
                  ((F)data[3]) << 24 | ((F)data[4]) << 32 | ((F)data[5]) << 40 |
                  ((F)data[6]) << 48 | ((F)data[7]) << 56;
      return value.m_t;
    }
    default:
      return 0;
  }
}

//对L2的大端解码
template <typename T, typename F>
struct DBigEndialL2 {
  T operator()(const bytes &data) { return DBigEndialByte2<T, F>(data); }
};

//对L2的小端解码
template <typename T, typename F>
struct DLigEndialL2 {
  T operator()(const bytes &data) { return DLittleEndialByte2<T, F>(data); }
};

template <typename T, typename F>
struct EBigEndial {
  void operator()(F value, bytes &data) { EBigEndialByte<T, F>(value, data); }
};

template <typename T, typename F>
struct DBigEndial {
  T operator()(const bytes &data) { return DBigEndialByte<T, F>(data); }
};

template <typename T, typename F>
struct NLDBigEndial {
  T operator()(const bytes &data) { return NLDBigEndialByte<T, F>(data); }
};

template <typename T, typename F>
struct DLigEndial {
  T operator()(const bytes &data) { return DLittleEndialByte<T, F>(data); }
};

template <typename T, typename F>
struct ELigEndial {
  void operator()(F value, bytes &data) {
    ELittleEndianByte<T, F>(value, data);
  }
};

unsigned short TwoHexCharToChar(char ch1, char ch2);

template <typename T>
inline int GetCommBit(const T value, int offset) {
  poco_assert(sizeof(T) * 8 > (offset));
  // TODO按老的配置修改成下标从0开始
  return bool((value >> (offset)) & T(1));
}

//通用的设置位信息
template <typename T>
inline void SetCommBit(T &bDest, int iOffset, bool bBitValue) {
  if (!bBitValue) {
    bDest = bDest & ~(T(1) << iOffset);
  } else {
    bDest = bDest | (T(1) << iOffset);
  }
}

template <typename T>
inline T getValueByBits(int start, int end, T value) {
  int allBitSize = sizeof(T) * 8;
  // TODO 按老的配置修改成下标从0开始
  // 00011000
  end += 1;
  value = value >> start;
  value = value << (allBitSize - end + start);
  value = value >> (allBitSize - end + start);
  return value;
}

#endif  // XBOARD2_PARSER_HELPER_H
