#pragma once
#ifdef SHM
#include <mutex>
#include "ipush.h"
#include "../xlib/include/xshm.h"

using namespace std;
namespace xbrother {
    namespace pub {
        class shm : public ipush {
        public:
            bool pushMsg(const shared_ptr<pub::boardMsg> &bMsg) override;
            bool push(const boradInfo &info, const spotInfo &sport);

            void init(const baseOption *op);

            ~shm();

        private:
            std::mutex lock_;

            IShm *m_pShm;
            string m_sShmName;

        };
    } // namespace pub
} // namespace xboard

#endif