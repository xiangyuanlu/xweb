#ifndef XBROTHER_NORTH_H
#define XBROTHER_NORTH_H

#include <unordered_map>
#include <memory>
#include <string>
using namespace std;

namespace xbrother {

class IUpdateValue {
  public:
    IUpdateValue() {};

    virtual ~IUpdateValue() {};

    virtual bool Update(const string &resource_id, const string &value) = 0;
};

class INorth {
  public:
    INorth() {};

    virtual ~INorth() {};

    virtual string Name() = 0;

    virtual bool Init(const std::unordered_map<string, string> &params, const shared_ptr<IUpdateValue> &set_value_handler) = 0;

    virtual bool Start() = 0;

    virtual void Stop() = 0;

    virtual bool UpdateValue(const string &resource_id, const string &value) = 0;
};

} //xbrother
#endif //XBROTHER_NORTH_H
