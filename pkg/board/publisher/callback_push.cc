#include "callback_push.h"

namespace xbrother {
    namespace pub {
        CallbackPush::CallbackPush(void *handler) : value_handler_((IUpdateValue *) handler) {
        }

        CallbackPush::~CallbackPush() {
            value_handler_ = nullptr;
        }

        bool CallbackPush::push(const boradInfo &info, const spotInfo &info1) {
            if (value_handler_ == nullptr) {
                return false;
            }
            value_handler_->Update(info->GetResource(), std::to_string(info->GetStatus()));
            for (auto &item :info1) {
                value_handler_->Update(item->GetResource(), item->GetValue());
            }
            return true;
        }

        void CallbackPush::init(const baseOption *option) {
        }
    } //pub
} //xbrother