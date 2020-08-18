#ifndef XWEB_OPERATOR_MANAGE
#define XWEB_OPERATOR_MANAGE

#include "../utils.h"
#include "oplog.h"

class OpLogManager {
public:
    OpLogManager(const string &content);
    ~OpLogManager();
    OpLogManager(const OpLogManager &) = delete;
    OpLogManager &operator=(const OpLogManager &) = delete;

    E_ERROR bind(const string &content);
    E_ERROR search(CJsonObject &dataObj);

private:
    string m_sWhereDesc, m_sWhereTimeGt, m_sWhereTimeLt, m_sWhereUser;
    string m_sSortField, m_sSortsType;
    int m_iPageNumer, m_iPageSize;
    S_OpLogResult m_opLogResult;
};
#endif