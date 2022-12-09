#ifndef XBROTHER_SPOT_PARSER_H
#define XBROTHER_SPOT_PARSER_H
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "spot_info.h"

using namespace std;

namespace xbrother {
    namespace equipment {
        class ISpotParser {
        public:
            ISpotParser() {};

            virtual ~ISpotParser() {};

            virtual bool Parse(const Spot &spot, const unsigned char *data, size_t t, bool flag, string &res) = 0;

            virtual bool Parse(const Spot &spot, const std::vector<unsigned char> &data, bool flag, string &res) = 0;

            virtual bool Parse(const Spot &spot, const string &data) = 0;
        };

        class SpotParser : public ISpotParser {
        public:
            SpotParser();

            ~SpotParser();

            bool Parse(const Spot &spot, const unsigned char *data, size_t t, bool flag, string &res) override;

            bool Parse(const Spot &spot, const std::vector<unsigned char> &data, bool flag, string &res) override;

            bool Parse(const Spot &spot, const string &data) override;

            unsigned int getPos() const;

            void setPos(unsigned int pos);

            unsigned int getLen() const;

            void setLen(unsigned int len);

            void SetPublishInterval(int interval) {
                pub_interval_ = interval;
            }

        private:
            unsigned int pos_;
            unsigned int len_;
            int pub_interval_;

            string get_error(int ret);
        };
    } //namespace equipment
} // namespace xbrother
#endif //XBROTHER_SPOT_PARSER_H
