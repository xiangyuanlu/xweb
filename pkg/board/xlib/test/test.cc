#if 1
#include "typedef.h"
#include "algorithm.h"
#include "json/CJsonObject.h"
#include "sqlite_util.h"
#include "crc.h"
using namespace std;


int main() {
    string s = "{\"u_index\":\"1\",\"id\":\"FFFFFFFFFFFFFFFF\",\"u_len\":\"2\",\"status\":\"4\",\"old_u_len\":\"1\"}";
    CJsonObject obj(s);
    cout<<"u_index:"<<s("u_index")<<endl;
    return 1;
}
#endif