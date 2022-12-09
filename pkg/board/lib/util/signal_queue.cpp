#include "signal_queue.h"

namespace xbrother{
    namespace  util{
        signalQueue<> usr1Signals;
        signalQueue<SIGUSR2> usr2Signals;
    }
}