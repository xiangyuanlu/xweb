//
// Created by chenjiachuan on 2019/6/26.
//

#ifndef XBOARD2_ISPOTINFO_H
#define XBOARD2_ISPOTINFO_H

#include <memory>
#include <vector>
#include <string>
#include "lib/types/publisher.h"

using namespace std;

namespace xbrother {
    namespace convert {
        class SpotInfo : public xbrother::publisher::ISpotInfo {
        public:
            SpotInfo(const string &value, int id) : value_(value), id_(id) {}

            int GetID();

            string GetResource();

            string GetValue();

            uint8_t GetStatus();

            float GetQuality();

            int64_t GetTimestamp();

        private:
            string value_;
            int id_;
        };

    }
}
#endif //XBOARD2_ISPOTINFO_H
