#ifndef SNMP_TEST_TLV_POOL_H
#define SNMP_TEST_TLV_POOL_H
#include <vector>
#include <mutex>
#include "asn1.h"

namespace snmp {
//TODO 需要实现无锁队列
class TlvPool {
  public:
    TlvPool(int initSize);

    ~TlvPool();

    asn_ber *get();

    void release(asn_ber *tlv);

  private:

    void reserve();

    void clear();

    enum
    {
      BYTE_BLOCK_RESERVE = 4096
    };

    int tlv_count_;
    std::vector<byte *> byte_block_;
    std::vector<asn_ber *> tlv_list_;
    std::mutex lock_;
};

class TlvPoolHelper {
  public:
    static TlvPoolHelper &getHelper() {
      static TlvPoolHelper helper;
      return helper;
    }

    TlvPool &getPool() {
      return pool_;
    }

  private:
    TlvPoolHelper():pool_(5000) {

    }

    TlvPool pool_;
};

} //snmp

#endif //SNMP_TEST_TLV_POOL_H
