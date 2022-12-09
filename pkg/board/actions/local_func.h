#ifndef ACTION_LOCAL_FUNC_H
#define ACTION_LOCAL_FUNC_H

#include <string>
#include <vector>
using namespace std;
namespace xbrother {
namespace action {

int CalcLenFunc(const string& name, const unsigned char *data, int len);

void CalcValueFunc(const string& name, int data, std::vector<unsigned char>& buf);

int LecsLenDecode(const unsigned char *data, int len);

int LecsLenDecodeEx(const unsigned char *data, int len);

void LecsLenEncode(int data, std::vector<unsigned char>& buf);

} // namespace action
} // namespace xbrother

#endif //ACTION_LOCAL_FUNC_H
