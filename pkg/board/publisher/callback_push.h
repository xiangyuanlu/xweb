#ifndef XBOARD_CALLBACK_PUSH_H
#define XBOARD_CALLBACK_PUSH_H

#include <lib/types/north.h>

#include "ipush.h"

using namespace std;
namespace xbrother {
    namespace pub {

        class CallbackPush : public ipush {
        public:
            CallbackPush(void *handler);

            ~CallbackPush();

            bool push(const boradInfo &info, const spotInfo &info1) override;

            void init(const baseOption *option) override;

        private:
            IUpdateValue *value_handler_;
        };

    } //pub
} //xbrother

#endif //XBOARD_CALLBACK_PUSH_H
