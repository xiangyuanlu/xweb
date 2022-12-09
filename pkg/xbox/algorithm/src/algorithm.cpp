#include "common/algorithm.h"
#include "common/string.h"
void quickSortVector(std::vector<string> &vctData, int l, int r) {
    if (l < r) {
        int i = l, j = r;
        string x = vctData[l];
        while (i < j) {
            while (i < j && String::is_pre_gt_post(vctData[j], x)) {
                j--;
            }
            if (i < j) {
                vctData[i++] = vctData[j];
            }
            while (i < j && String::is_pre_gt_post(x, vctData[i])) {
                i++;
            }
            if (i < j) {
                vctData[j--] = vctData[i];
            }
        }
        vctData[i] = x;
        quickSortVector(vctData, l, i - 1);
        quickSortVector(vctData, i + 1, r);
    }
}