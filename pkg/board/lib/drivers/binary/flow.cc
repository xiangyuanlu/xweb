#include "flow.h"

namespace xbrother {
    namespace binary_driver {
        Flow::Flow() {

        }

        Flow::Flow(const Flow &f) {
            id_ = f.id_;
            for (unsigned int i = 0; i < f.flow_control_.size(); i++) {
                flow_control_.push_back(f.flow_control_[i]->Clone());
            }
        }

        Flow *Flow::Clone() {
            return new Flow(*this);
        }

        Flow::~Flow() {

        }

        shared_ptr<Node> Flow::GetNode(int index) {
            if ((unsigned int)index < flow_control_.size()) {
                return flow_control_[index];
            }
            return nullptr;
        }

        void Flow::AddNode(shared_ptr<Node> node) {
            flow_control_.push_back(node);
        }

        const string &Flow::getId() const {
            return id_;
        }

        void Flow::setId(const string &id) {
            id_ = id;
        }

        const std::vector<shared_ptr<Node>> &Flow::getFlowControl() const {
            return flow_control_;
        }

        void Flow::setFlowControl(const std::vector<shared_ptr<Node>> &flowControl) {
            flow_control_ = flowControl;
        }

    } // namespace binary_driver
} // namespace xbrother