#ifndef XBROTHER_ACTIONS_H
#define XBROTHER_ACTIONS_H

#include <string>
#include <unordered_map>

using namespace std;

namespace xbrother {
    namespace binary_driver {
        class Packet;

        class PacketValue;

        class Node;

        class INodeAction {
        public:
            INodeAction() {};

            virtual ~INodeAction() {};

            virtual int Do(Node &node) = 0;
        };

        class IPacketAction {
        public:
            IPacketAction() {};

            virtual ~IPacketAction() {};

            virtual int
            Do(const Packet &packet, const unordered_map<string, string> &params, PacketValue *pv) = 0;
        };
    } // namespace binary_driver
} // namespace xbrother
#endif //XBROTHER_ACTIONS_H
