#ifndef XBOARD2_IPUSH_H
#define XBOARD2_IPUSH_H
#include "lib/types/publisher.h"
#include <memory>
#include <vector>
#include <list>
#include "option.h"

using namespace std;
namespace xbrother{
    namespace pub{
        typedef struct SPOT_MSG{
            int64_t timestamp;
            string resource_id;
            string value;
            uint8_t status;
        }spotMsg;

        typedef struct BOARD_MSG{
            int64_t timestamp;
            string resource_id;
            uint8_t status;
            std::vector<shared_ptr<spotMsg>> spot_msg;
        }boardMsg;

        typedef xbrother::publisher::IBoardInfo* boradInfo;
        typedef std::list<shared_ptr<xbrother::publisher::ISpotInfo>> spotInfo;
        class ipush{
        public:
            virtual bool pushMsg(const shared_ptr<pub::boardMsg> &bMsg){return true;};
            virtual bool push(const boradInfo &,const spotInfo &)=0;
            virtual void init(const baseOption *) =0;
        };
    }
}
#endif //XBOARD2_IPUSH_H
