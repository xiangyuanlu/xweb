#ifndef MODBUS_RESOURCE_HELPER_H
#define MODBUS_RESOURCE_HELPER_H

#include <memory>
#include <unordered_map>
#include "resource.h"

using namespace std;
namespace xbrother {
    namespace resource {
        class ResourceHelper {
        public:
            static ResourceHelper &getHelper() {
                static ResourceHelper helper;
                return helper;
            }

            bool Init(unordered_map<string, string> &params) {
                IResource *res = CreateResource(params);
                if (res == nullptr) {
                    return false;
                }
                resource_.reset(res);
                return true;
            }

            const shared_ptr<IResource> &getResource() const {
                return resource_;
            }

            ~ResourceHelper() {}

        private:
            shared_ptr<IResource> resource_;

            ResourceHelper() {}
        };
    } // namespace resource
} // namespace xbrother

#endif //MODBUS_RESOURCE_HELPER_H
