#include "normal_data_page.h"
#include "configParam.h"

NormalDataPage::NormalDataPage() {
    this->pPage_ = nullptr;
}

NormalDataPage::~NormalDataPage() {
}

E_ERROR_XTSDB NormalDataPage::Load(uint8_t *pPage) {
    this->pPage_ = pPage;
    return XTSDB_ERROR_NONE;
}

void NormalDataPage::Init(uint8_t *pPage, int32_t pageNo, int64_t spotId, int64_t idxTs) {
    TConfigParam confParam;
    ConfigManager::Instance()->GetConfig(confParam);
    pPage_ = pPage;
    memset(pPage_, 0, confParam.iPageSize);
    NormalDataHead *pHead = (NormalDataHead *) (pPage_);
    pHead->pageNo_ = pageNo;
    pHead->spotId_ = spotId;
    pHead->recCnt_ = 0;
    pHead->pageSize_ = confParam.iPageSize;
    pHead->freeBytes_ = static_cast<uint16_t>(confParam.iPageSize - sizeof(NormalDataHead));
    pHead->idxTs_ = idxTs;

}

int32_t NormalDataPage::GetPageNo() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->pageNo_;
}

int64_t NormalDataPage::GetSpotId() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->spotId_;
}

uint16_t NormalDataPage::GetRecCnt() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->recCnt_;
}

uint16_t NormalDataPage::GetFreeBytes() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->freeBytes_;
}

int64_t NormalDataPage::GetIdxTs() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->idxTs_;
}

int64_t NormalDataPage::GetPageSize() const {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) pPage_;
    return pHead->pageSize_;
}

E_ERROR_XTSDB NormalDataPage::InsertData(const TDataUnit *data) {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    NormalDataHead *pHead = (NormalDataHead *) (pPage_);

    if (pHead->freeBytes_ < NORMAL_DATA_LEN)
        return XTSDB_WRITE_FAIL;

    size_t offset = sizeof(NormalDataHead) + pHead->recCnt_ * NORMAL_DATA_LEN;
    uint32_t ts = data->iTstamp - pHead->idxTs_;
    memcpy(pPage_ + offset, &(ts), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(pPage_ + offset, &(data->val_), sizeof(uint64_t));
    pHead->recCnt_++;
    pHead->freeBytes_ -= NORMAL_DATA_LEN;
    return XTSDB_ERROR_NONE;
}


E_ERROR_XTSDB NormalDataPage::GetRecDataByTs(string spotId, int64_t bgTs, int64_t edTs, vector<TDataUnit> &dataVct) {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    const NormalDataHead *pHead = (NormalDataHead *) pPage_;

    int lwr = 0;
    int upr = pHead->recCnt_ - 1;
    int idx = 0;
    int64_t curTs = 0;

    if (pHead->recCnt_ > 0) {
        idx = upr;
        E_ERROR_XTSDB retVal = GetRecTstamp(idx, &curTs);
        if (retVal != XTSDB_ERROR_NONE)
            return retVal;

        if (bgTs < curTs) {
            while (lwr <= upr) {
                idx = (lwr + upr) / 2;
                retVal = GetRecTstamp(idx, &curTs);
                if (retVal != XTSDB_ERROR_NONE)
                    return retVal;

                if (curTs == bgTs)
                    break;
                else if (curTs < bgTs)
                    lwr = idx + 1;
                else
                    upr = idx - 1;
            }
        }
    }

    if (curTs != bgTs) {
        idx++;
    }

    for (idx; idx < pHead->recCnt_; idx++) {
        size_t offset = sizeof(NormalDataHead) + idx * NORMAL_DATA_LEN;
        uint8_t *pRec = pPage_ + offset;
        TDataUnit data;
        data.sPointId = spotId;
        int64_t iTstamp;
        data.iTstamp = GetRecTstamp(idx, &iTstamp);
        data.iTstamp = iTstamp;
        memcpy((void *) &data.val_, pRec + sizeof(uint32_t), sizeof(int64_t));
        if (data.iTstamp > edTs) {
            break;
        }
        dataVct.push_back(data);
    }

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB NormalDataPage::GetRecTstamp(size_t idx, int64_t *pTstamp) {
    if (pPage_ == nullptr) {
        return XTSDB_PAGE_ERROR;
    }
    const NormalDataHead *pHead = (NormalDataHead *) pPage_;
    if (idx >= pHead->recCnt_)
        return XTSDB_ERROR_PARAM;

    if (pTstamp != nullptr) {
        size_t offset = sizeof(NormalDataHead) + idx * NORMAL_DATA_LEN;
        uint32_t uint32val = *(uint32_t * )(pPage_ + offset);
        *pTstamp = (int64_t) uint32val + pHead->idxTs_;
    }

    return XTSDB_ERROR_NONE;
}




