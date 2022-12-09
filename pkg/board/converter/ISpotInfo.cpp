//
// Created by chenjiachuan on 2019/6/26.
//

#include "ISpotInfo.h"

namespace xbrother {
    namespace convert {
        int SpotInfo::GetID() {
            return id_;
        }

        string SpotInfo::GetResource() {
            return "";
        }

        string SpotInfo::GetValue() {
            return value_;
        }

        uint8_t SpotInfo::GetStatus() {
            return 0;
        }

        float SpotInfo::GetQuality() {
            return 0;
        }

        int64_t SpotInfo::GetTimestamp() {
            return 0;
        }
    }
}
