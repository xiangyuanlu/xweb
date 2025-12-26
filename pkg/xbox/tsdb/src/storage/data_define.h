//
// Created by wuzhixi on 2020/5/19.
//
#pragma once

#include "tsdb/xtsdb_define.h"

#define PDB_KB_BYTES(k)     ((k) * 1024)
#define FILE_TYPE_STR_LEN  16
#define COMPRESSDATA_FILE_TYPE_STR  "COMP DATA 1"
#define NORMALDATA_FILE_TYPE_STR    "NORMAL DATA 1"
#define NORMALIDX_FILE_TYPE_STR     "NORMAL IDX 1"

#define NORMAL_DATA_LEN     12
#define NORMALIDX_FILE_BLOCK_SIZE   (1024 * 1024)

#define COMP_DATA_FILE    "comp_data_"
#define NORMAL_DATA_FILE  "normal_data_"
#define NORMAL_IDX_FILE   "normal_idx_"

#define HIS_BLOCK_DATA_MAGIC    0x01
#define HIS_BLOCK_PAD_MAGIC     0x00

const int64_t MillisPerSecond = 1;
const int64_t MillisPerMinute = MillisPerSecond * 60;
const int64_t MillisPerHour = MillisPerMinute * 60;
const int64_t MillisPerDay = MillisPerHour * 24;

typedef struct _DataFileMeta {
    char fileTitle[FILE_TYPE_STR_LEN];//文件头字符串
    uint32_t pageSize;//页大小
    uint32_t dateCode;//文件的天编码，即当前文件存储数据与1970-1-1之间的天数
    uint32_t fileType;//文件类型，普通文件为0，压缩文件为1
    uint32_t readOnly;//文件是否关闭，即是否可写。关闭为0，打开为1----（该值位置与普通文件关闭条件有关，位置有改动需注意WriteDataToFile函数）
    char padding[4064]; //对齐4K
} DataFileMeta;


typedef struct _CompBlkIdx {
    int64_t blkPos_;
    int32_t blkLen_;
    int32_t bgTsForDay_;
} CompBlkIdx;

typedef struct _CompSpotId {
    int64_t spotId_;
    int64_t bgPos_;
    int32_t blkIdxCnt_;
    uint32_t allBlkIdxCrc_;
} CompSpotId;

typedef struct _CompDataFooter {
    int64_t blkDataLen_;
    int64_t devIdsPos_;
    int64_t devCnt_;
    uint32_t devCrc_;
    uint32_t footCrc_;
} CompDataFooter;


typedef struct _CompBlockHead {
    uint32_t magic_;
    uint32_t dataLen_;
} CompBlockHead;

