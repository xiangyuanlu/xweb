#include <vector>
#include <unordered_map>

#include "Poco/Data/Statement.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "template/loadManage.h"
#include "cmdb_manager.h"

using namespace xbrother;
using namespace Poco::Data::Keywords;
using Poco::Data::Session;

E_ERROR CmdbManager::checkUpgrade() {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("CmdbManager::Init connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("CmdbManager::Init is not connect");
            return ERROR_CONNECT_FAIL;
        }

        std::vector<string> vctCategory;
        std::vector<int> vctVersion;

        session << "SELECT category, version FROM versions", into(vctCategory), into(vctVersion), now;

        unordered_map<string, int> kv;
        for (int i = 0; i < vctCategory.size(); i++) {
            kv[vctCategory[i]] = vctVersion[i];
        }
        int dbVersion = kv["db"];

        // 执行数据库升级程序: 有数据库字段更新的情况下升级数据库字段并将版本号升级
        if (dbVersion == 0) {
            // 初始化版本，初版发布时的版本号为1
            session << "REPLACE INTO versions(category, version) VALUES('db', 1)", now;
        }
        // 后续升级步骤在此处执行，实现数据库的向前兼容
    } catch (const std::exception &e) {
        Errorf("CmdbManager::checkUpgrade %s", e.what());
        return ERROR_WRITE_FAIL;
    }
}

