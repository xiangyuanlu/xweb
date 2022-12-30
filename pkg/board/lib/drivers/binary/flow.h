#pragma once

#include <string>
#include <vector>
#include <memory>

#include "node.h"
using namespace std;
namespace xbrother {
    namespace binary_driver {
        class Flow {
        public:
            Flow();

            Flow(const Flow &f);

            ~Flow();

            shared_ptr<Node> GetNode(int index);

            void AddNode(shared_ptr<Node> node);

            Flow *Clone();

            const string &getId() const;

            void setId(const string &id);

            const std::vector<shared_ptr<Node>> &getFlowControl() const;

            void setFlowControl(const std::vector<shared_ptr<Node>> &flowControl);

        private:
            string id_;
            std::vector<shared_ptr<Node>> flow_control_;
        };
    } // namespace binary_driver
} // namespace xbrother