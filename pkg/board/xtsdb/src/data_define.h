#pragma once

#include "xtsdb_define.h"
#include "common/log.h"
using namespace xbrother;
#define PDB_KB_BYTES(k)     ((k) * 1024)
#define FILE_TYPE_STR_LEN  16
#define COMPRESSDATA_FILE_TYPE_STR  "COMP DATA 1"
#define NORMALDATA_FILE_TYPE_STR    "NORMAL DATA 1"
#define NORMALIDX_FILE_TYPE_STR     "NORMAL IDX 1"

#define NORMAL_DATA_LEN     12
#define NORMALIDX_FILE_BLOCK_SIZE   (1024 * 1024)

#define COMP_DATA_FILE    "comp_"
#define NORMAL_DATA_FILE  "normal_"
#define NORMAL_IDX_FILE   "normal_idx_"

#define HIS_BLOCK_DATA_MAGIC    0x01
#define HIS_BLOCK_PAD_MAGIC     0x00

const int MillisPerSecond = 1;
const int MillisPerMinute = (MillisPerSecond * 60);
const int MillisPerHour = (MillisPerMinute * 60);
const int MillisPerDay = (MillisPerHour * 24);
const int SecondsPerDay = (MillisPerHour * 24);


struct THeadFile {
    int spot_cnt; //测点的总数
    int spot_value_cnt; //每个测点保存的值的个数, 阀值
    int start_time;
    int end_time;
    int data_len;
};
struct THeadSpot {
    int id;
    int rec_cnt;//存入的个数
    int ts;
};
