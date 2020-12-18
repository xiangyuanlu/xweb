#include "cmdb_manager.h"

#include "Poco/Data/Statement.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "template/loadManage.h"
#include "template/label.h"


#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/Net/HTTPClientSession.h"
#include <Poco/StreamCopier.h>

using namespace Poco;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPResponse;
using Poco::Net::HTTPClientSession;

using namespace xbrother;
using namespace Poco::Data::Keywords;

using Poco::Data::Session;

E_ERROR CmdbManager::newID(int n, std::list<S_ID> &idPairs) {
    std::list<int> ids;
    if (askForDbIdList(n, ids) != ERROR_NONE) {
        return ERROR_READ_FAIL;
    }

    for (auto &id : ids) {
        S_ID idPair;
        idPair.id = id;
        char buf[32];
        sprintf(buf, "0_%d", id);
        idPair.resource_id = buf;
        idPairs.push_back(idPair);
    }

    return ERROR_NONE;
}

//askForDbIdList 向数据库申请存储空间reqDeviceCnt，先查找已delete的，重新利用，如果不够再申请
E_ERROR CmdbManager::askForDbIdList(int reqDeviceCnt, std::list<int> &ids) {
    Infof("askForDbIdList start");
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("askForDbIdList session connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("askForDbIdList session is not connect");
            return ERROR_CONNECT_FAIL;
        }

        // 先查找reqDeviceCnt个被删除的ID
        session << "SELECT id FROM devices WHERE deleted=1 ORDER BY id ASC limit ?", use(reqDeviceCnt), into(ids), now;
        //查找到的delete个数少于要求的存储空间，需要再向数据库申请新的id
        std::vector<int> id_;
        session << "begin transaction", now;
        for (; ids.size() < reqDeviceCnt;) {
            session << "INSERT INTO devices (deleted) VALUES(1); SELECT LAST_INSERT_ROWID() FROM devices LIMIT 1;", into(id_), now;
            if (id_.size() == 1) {
                ids.push_back(id_[0]);
            }
        }
        session << "commit transaction", now;
    } catch (const std::exception &e) {
        Errorf("askForDbIdList fail: %s", e.what());
        return ERROR_WRITE_FAIL;
    }

    return ERROR_NONE;
}

//askForDbDeviceList 向数据库申请空间，并初始化设备
E_ERROR CmdbManager::askForDbDeviceList(int reqDeviceCnt, std::list<S_Device> &devices) {
    std::list<int> ids;
    auto err = askForDbIdList(reqDeviceCnt, ids);
    if (err != ERROR_NONE) {
        return err;
    }

    for (auto &id : ids) {
        S_Device device;
        device.m_iId = id;
        char buf[32];
        sprintf(buf, "0_%d", id);
        device.m_sName = "";
        device.m_sResourceId = buf;
        device.m_sDeviceType = "";
        device.m_iIsCollect = 0; // 默认stop
        device.m_sProtocol = "";
        device.m_sTransfer = "";
        device.m_sAttributes = "{}";
        device.m_iVersion = 0;
        device.m_iDeleted = DELETED_YES; //默认YES
        devices.push_back(device);
    }

    return ERROR_NONE;
}

//updateDevicesToDB 将设备列表的信息更新到数据库中
E_ERROR CmdbManager::updateDevicesToDB(std::list<S_Device> &vctDevice) {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("updateDevicesToDB session connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("updateDevicesToDB session is not connect");
            return ERROR_CONNECT_FAIL;
        }

        session << "begin transaction", now;
        for (auto &device : vctDevice) {
            device.m_sTransfer = replaceString(device.m_sTransfer, "COM", "/dev/ttyS");
            session << "REPLACE INTO devices (id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                    use(device.m_iId), use(device.m_sName), use(device.m_sResourceId), use(device.m_sDeviceType), use(device.m_iIsCollect),
                    use(device.m_sProtocol), use(device.m_sTransfer), use(device.m_sAttributes), use(device.m_iVersion), use(device.m_iDeleted), now;
        }
        session << "commit transaction", now;
    } catch (const std::exception &e) {
        Errorf("updateDevicesToDB fail: %s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

//根据resource id，读取数据库，寻找到对应的device_type，再去寻找加载设备驱动excel文件，
E_ERROR CmdbManager::FindDeviceTypeByResourceId(const string &resource_id, string &device_type) {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("FindDeviceTypeByResourceId db connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("FindDeviceTypeByResourceId db cannot connect");
            return ERROR_CONNECT_FAIL;
        }
        string dest_res_id = resource_id;
        std::vector<string> vctDeviceType;
        session << "SELECT device_type FROM devices WHERE resource_id=?;", use(dest_res_id), into(vctDeviceType), now;
        if (vctDeviceType.size() == 0) {
            Errorf("FindDeviceTypeByResourceId find no useful device");
            return ERROR_READ_FAIL;
        }
        device_type = vctDeviceType[0];
    } catch (const std::exception &e) {
        Errorf("FindDeviceTypeByResourceId fail:%s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

E_ERROR CmdbManager::GetDeviceListByDeviceType(const string &deviceType, std::list<S_Device> &devices) {
    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("GetDeviceListByDeviceType connect db timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("GetDeviceListByDeviceType cannot connect db");
            return ERROR_CONNECT_FAIL;
        }

        string device_type = deviceType;
        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE device_type=? AND deleted = 0;",
                use(device_type),
                into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(deleteds), now;
        if (ids.size() == 0) {
            Errorf("GetDeviceListByDeviceType find no useful device");
            return ERROR_READ_FAIL;
        }

        for (int i = 0; i < ids.size(); i++) {
            S_Device device;
            device.m_iId = ids[i];
            device.m_sName = names[i];
            device.m_sResourceId = resourceIds[i];
            device.m_sDeviceType = deviceTypes[i];
            device.m_iIsCollect = isCollects[i];
            device.m_sProtocol = protocols[i];
            device.m_sTransfer = transfers[i];
            device.m_iVersion = vers[i];
            device.m_iDeleted = deleteds[i];

            device.m_sAttributes = attrs[i];
            CJsonObject attrObj(device.m_sAttributes);
            if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
                device.m_iLimitInterval = 1000;
            }
            attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

            devices.push_back(device);
        }
    } catch (const std::exception &e) {
        Errorf("GetDeviceListByDeviceType fail:%s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

E_ERROR CmdbManager::GetDeviceListByTransfer(const string &transfer_str, std::list<S_Device> &devices) {
    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("GetDeviceListByDeviceType connect db timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("GetDeviceListByDeviceType cannot connect db");
            return ERROR_CONNECT_FAIL;
        }

        //string s = "\"%" + transfer_str + "%\"";
        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE deleted = 0;",
                //use(s),
                into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(deleteds), now;
        if (ids.size() == 0) {
            Errorf("GetDeviceListByTransfer find no useful device");
            return ERROR_READ_FAIL;
        }
        Errorf("ids cnt:%d", ids.size());
        for (int i = 0; i < ids.size(); i++) {
            map<string, string> mapTransfer;
            StringToMap(transfers[i], mapTransfer);
            if (mapTransfer.find("com") == mapTransfer.end()) {
                Errorf("not found com");
                continue;
            }
            Errorf("com(%d): %s", i, mapTransfer["com"].c_str());
            if (mapTransfer["com"] != transfer_str) {
                continue;
            }

            S_Device device;
            device.m_iId = ids[i];
            device.m_sName = names[i];
            device.m_sResourceId = resourceIds[i];
            device.m_sDeviceType = deviceTypes[i];
            device.m_iIsCollect = isCollects[i];
            device.m_sProtocol = protocols[i];
            device.m_sTransfer = transfers[i];
            Errorf("transfer:%s", transfers[i].c_str());
            device.m_iVersion = vers[i];
            device.m_iDeleted = deleteds[i];

            device.m_sAttributes = attrs[i];
            CJsonObject attrObj(device.m_sAttributes);
            if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
                device.m_iLimitInterval = 1000;
            }
            attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

            devices.push_back(device);
        }

        Errorf("GetDeviceListByTransfer size:%d", devices.size());

    } catch (const std::exception &e) {
        Errorf("GetDeviceListByDeviceType fail:%s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

//从数据库里根据resource id，读取所有设备信息
bool CmdbManager::GetDeviceByResourceId(const string &resourceId, S_Device &device) {
    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;

    if (resourceId.size() == 0) {
        Errorf("GetDeviceListByResourceId req resource id size == 0, fail");
        return false;
    }

    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("sesson connect timeout");
            return false;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("sesson cannot connect");
            return false;
        }
        string rid = resourceId;
        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE resource_id=? AND deleted = 0;",
                use(rid),
                into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(deleteds), now;
        if (ids.size() == 0) {
            Errorf("GetDeviceListByResourceId find no useful device");
            return false;
        }

        device.m_iId = ids[0];
        device.m_sName = names[0];
        device.m_sResourceId = resourceIds[0];
        device.m_sDeviceType = deviceTypes[0];
        device.m_iIsCollect = isCollects[0];
        device.m_sProtocol = protocols[0];
        device.m_sTransfer = transfers[0];
        device.m_iVersion = vers[0];
        device.m_iDeleted = deleteds[0];

        device.m_sAttributes = attrs[0];
        CJsonObject attrObj(device.m_sAttributes);
        if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
            device.m_iLimitInterval = 1000;
        }
        if (!attrObj.Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
            device.m_sStatusRule = "";
        }
        attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);
    } catch (const std::exception &e) {
        Errorf("CmdbManager GetDeviceListByResourceId %s", e.what());
        return false;
    }

    return true;
}

//从数据库里根据resource id，读取所有设备信息
bool CmdbManager::GetDeviceListByResourceId(const std::vector<string> &vctResourceId, std::list<S_Device> &devices) {
    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;

    if (vctResourceId.size() == 0) {
        Errorf("GetDeviceListByResourceId req resource id size == 0, fail");
        return false;
    }
    std::vector<string> reqResourceIds;
    for (auto rsId: vctResourceId) {
        reqResourceIds.push_back(rsId);
    }
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("sesson connect timeout");
            return false;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("sesson cannot connect");
            return false;
        }
        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE resource_id IN (?) AND deleted = 0;",
                in(reqResourceIds),
                into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(deleteds), now;
        if (ids.size() == 0) {
            Errorf("GetDeviceListByResourceId find no useful device");
            return false;
        }

        for (int i = 0; i < ids.size(); i++) {
            S_Device device;
            device.m_iId = ids[i];
            device.m_sName = names[i];
            device.m_sResourceId = resourceIds[i];
            device.m_sDeviceType = deviceTypes[i];
            device.m_iIsCollect = isCollects[i];
            device.m_sProtocol = protocols[i];
            device.m_sTransfer = transfers[i];
            device.m_iVersion = vers[i];
            device.m_iDeleted = deleteds[i];

            device.m_sAttributes = attrs[i];
            CJsonObject attrObj(device.m_sAttributes);
            if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
                device.m_iLimitInterval = 1000;
            }
            if (!attrObj.Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
                device.m_sStatusRule = "";
            }
            attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

            devices.push_back(device);
        }
    } catch (const std::exception &e) {
        Errorf("CmdbManager GetDeviceListByResourceId %s", e.what());
        return false;
    }

    return true;
}

//GetDeviceListByPage 根据page信息从数据库里读取所有deleted=0的设备信息
E_ERROR CmdbManager::GetDeviceListByPage(S_Page &page, std::list<S_Device> &devices) {
    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;

    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("sesson connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("sesson cannot connect");
            return ERROR_CONNECT_FAIL;
        }

        int offset = (page.number - 1) * page.size;
        if (offset < 0) {
            offset = 0;
        }

        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE deleted = 0 ORDER BY id ASC LIMIT ?, ?;",
                use(offset), use(page.size), into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(
                deleteds), now;
        if (ids.size() == 0) {
            Errorf("GetDeviceListByPage find no useful device");
            page.total = 0;
            return ERROR_NONE;
        }

        for (int i = 0; i < ids.size(); i++) {
            S_Device device;
            device.m_iId = ids[i];
            device.m_sName = names[i];
            device.m_sResourceId = resourceIds[i];
            device.m_sDeviceType = deviceTypes[i];
            device.m_iIsCollect = isCollects[i];
            device.m_sProtocol = protocols[i];
            device.m_sTransfer = transfers[i];
            device.m_iVersion = vers[i];
            device.m_iDeleted = deleteds[i];

            device.m_sAttributes = attrs[i];
            CJsonObject attrObj(device.m_sAttributes);
            if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
                device.m_iLimitInterval = 1000;
            }

            if (!attrObj.Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
                device.m_sStatusRule = "";
            }
            attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

            devices.push_back(device);
        }
        std::vector<int> totals;
        session << "SELECT count(*) FROM devices WHERE deleted = 0;", into(totals), now;
        page.total = totals[0];
    } catch (const std::exception &e) {
        Errorf("CmdbManager::GetDeviceListByPage %s", e.what());
        return ERROR_WRITE_FAIL;
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::getDeviceIsCollect(const string &resource_id, int &is_collect) {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("sesson connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("sesson cannot connect");
            return ERROR_CONNECT_FAIL;
        }
        std::vector<int> vctIsCollect;
        std::vector<string> vctResourceId;
        vctResourceId.push_back(resource_id);
        session << "SELECT is_collect FROM devices WHERE resource_id in (?);", use(vctResourceId), into(vctIsCollect), now;
        if (vctIsCollect.size() > 0) {
            is_collect = vctIsCollect[0];
        }
    } catch (const std::exception &e) {
        Errorf("CmdbManager::getDeviceIsCollect %s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

//GetDeviceList 从数据库里读取所有deleted=0的设备信息
E_ERROR CmdbManager::GetDeviceList(std::list<S_Device> &devices) {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("GetDeviceList cmdb session connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("GetDeviceList session cannot connect");
            return ERROR_CONNECT_FAIL;
        }

        std::vector<int> ids;
        std::vector<string> names;
        std::vector<string> resourceIds;
        std::vector<string> deviceTypes;
        std::vector<int> isCollects;
        std::vector<string> protocols;
        std::vector<string> transfers;
        std::vector<string> attrs;
        std::vector<int> vers;
        std::vector<int> deleteds;
        session << "SELECT id, name, resource_id, device_type, is_collect, protocol, transfer, attributes, version, deleted FROM devices WHERE deleted = 0;",
                into(ids), into(names), into(resourceIds), into(deviceTypes), into(isCollects), into(protocols), into(transfers), into(attrs), into(vers), into(deleteds),
                now;
        if (ids.size() == 0) {
            Errorf("GetDeviceList find no useful device");
            return ERROR_NONE;
        }
        for (int i = 0; i < ids.size(); i++) {
            S_Device device;
            device.m_iId = ids[i];
            device.m_sResourceId = resourceIds[i];
            device.m_sDeviceType = deviceTypes[i];
            device.m_iIsCollect = isCollects[i];
            device.m_sProtocol = protocols[i];
            device.m_sTransfer = transfers[i];
            device.m_sAttributes = attrs[i];
            device.m_iVersion = vers[i];
            device.m_iDeleted = deleteds[i];

            CJsonObject attrObj(device.m_sAttributes);
            if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
                device.m_iLimitInterval = 1000;
            }
            if (!attrObj.Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
                device.m_sStatusRule = "";
            }
            attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

            devices.push_back(device);
        }
    } catch (const std::exception &e) {
        Errorf("CmdbManager::GetDeviceList %s", e.what());
        return ERROR_WRITE_FAIL;
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::getValueType(const string &resource_id, int id, string &value_type) {
    string device_type;
    if (FindDeviceTypeByResourceId(resource_id, device_type) != ERROR_NONE) {
        Errorf("getValueType cannot find device type");
        return ERROR_READ_FAIL;
    }
    auto x = loadManage::load(device_type);
    if (!x) {
        Errorf("getValueType loadManage load fail:%s", device_type.c_str());
        return ERROR_READ_FAIL;
    }

    int readSpotCnt = x->getReadLineNum();
    if (readSpotCnt == 0 || id > readSpotCnt) {
        Errorf("getValueType get no useful spot, or id(%d) >= readSpotCnt(%d)", id, readSpotCnt);
        return ERROR_READ_FAIL;
    }

    Spot *pSpot = x->GetReadSpot(id - 1);
    if (pSpot == nullptr) {
        Errorf("getValueType pSpot nullptr");
        return ERROR_READ_FAIL;
    }
    value_type = pSpot->GetValue(label::Label_DataType);

    return ERROR_NONE;
}

E_ERROR CmdbManager::NewDevices(const string &req_content, CJsonObject &device_array) {
    CJsonObject reqContentParser(req_content);
    int device_cnt = reqContentParser[XwebLabel::DEVICES].GetArraySize();

    //先向数据库申请设备列表空间，用于保存新的设备信息，获取到resource id
    std::list<S_Device> devices;
    int curTimeCount = GetSystemTimeCount();
    E_ERROR err = askForDbDeviceList(device_cnt, devices);
    if (err != ERROR_NONE) {
        Errorf("NewDevice: askForDbDeviceList fail");
        return ERROR_READ_FAIL;
    }

    //根据request信息，实例化相关设备
    //for (int i = 0; i < device_cnt; i++) {
    int i = 0;
    for (auto &device : devices) {
        //S_Device &device = devices[i];
        string arrayValue, name, device_type, transfer, protocol, status_rule;
        int limit_interval;

        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::NAME, name);
        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_TYPE, device_type);
        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::TRANSFER, transfer);
        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::PROTOCOL, protocol);
        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::LIMIT_INTERVAL, limit_interval);
        reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::STATUS_RULE, status_rule);

        //设置返回的内容
        {
            CJsonObject retAttrObj;
            retAttrObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
            retAttrObj.Set(XwebLabel::NAME, name);
            retAttrObj.Set(XwebLabel::DEVICE_TYPE, device_type);
            retAttrObj.Set(XwebLabel::TRANSFER, transfer);
            retAttrObj.Set(XwebLabel::LIMIT_INTERVAL, limit_interval);
            retAttrObj.Set(XwebLabel::STATUS_RULE, status_rule);
            retAttrObj.Set(XwebLabel::CI_TYPE, "2");

            device_array.Add(retAttrObj);
        }

        device.m_sName = name;
        device.m_sProtocol = protocol;
        device.m_sTransfer = transfer;
        device.m_sStatusRule = status_rule;
        device.m_sDeviceType = device_type;
        device.m_iIsCollect = COLLECT_COLLECTING;//修改新建设备默认为采集状态 2020-2-25 wuzhixi
        device.m_iDeleted = DELETED_NO;
        device.m_iLimitInterval = limit_interval;
        device.m_iVersion = curTimeCount;

        int readSpotCnt = 0;
        GetReadSpotCntByDeviceTypeFromDriverTable(device_type, readSpotCnt);

        //添加attribute的设备基本信息
        CJsonObject attrObj;
        attrObj.Set(XwebLabel::DEVICE_TYPE, device_type);
        attrObj.Set(XwebLabel::TRANSFER, transfer);
        attrObj.Set(XwebLabel::NAME, name);
        attrObj.Set(XwebLabel::IS_COLLECT, COLLECT_STOPPED);
        attrObj.Set(XwebLabel::DELETED, DELETED_NO);
        attrObj.Set(XwebLabel::CI_TYPE, "2");
        attrObj.Set(XwebLabel::PROTOCOL, protocol); //不使用模板的protocol，使用网页新增的protocol
        attrObj.Set(XwebLabel::STATUS_RULE, status_rule);
        attrObj.Set(XwebLabel::LIMIT_INTERVAL, limit_interval); //不使用模板的protocol，使用网页新增的protocol
        attrObj.Set(XwebLabel::READ_SPOT_CNT, readSpotCnt);

        device.m_sAttributes = attrObj.ToString();
        i++;
    }
    //更新设备信息到数据库
    updateDevicesToDB(devices);

    //Post to xboard
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
    for (auto &device : devices) {
    //for (int i = 0; i < device_cnt; i++) {
        //dataObj[XwebLabel::RESOURCE_ID].Add(devices[i].m_sResourceId);
        dataObj[XwebLabel::RESOURCE_ID].Add(device.m_sResourceId);
    }
    notifyToXboard(HTTP_POST, "/update", dataObj.ToString());

    //POST To xbroker
    string msgToXbroker = "";
    std::lock_guard<std::mutex> lock(m_mt);
    bizmod::ResourceBundle resourceBundle;
    for (auto &device : devices) {
    //for (int i = 0; i < device_cnt; i++) {
        //GetLocalResourceDataByDevice(devices[i], resourceBundle);
        GetLocalResourceDataByDevice(device, resourceBundle);
    }
    resourceBundle.SerializeToString(&msgToXbroker);
    writeXnorthShm(msgToXbroker);
    google::protobuf::ShutdownProtobufLibrary();
    return ERROR_NONE;
}

//根据resource id，找到符合的设备列表，依次将设备的deleted设为YES
E_ERROR CmdbManager::DeleteDevices(const std::vector<string> &vctReqResourceId) {
    std::list<S_Device> oldDevices;
    GetDeviceListByResourceId(vctReqResourceId, oldDevices);
    if (oldDevices.size() == 0) {
        Errorf("DeleteDevices found device size:%d", oldDevices.size());
        return ERROR_READ_FAIL;
    }
    //for (int i = 0; i < vctOldDevice.size(); i++) {
    for (auto &device : oldDevices) {
        device.m_iDeleted = DELETED_YES; //find it, set delete = YES
    }
    
    updateDevicesToDB(oldDevices);

    string uri = "/delete?resource_id=" + vctReqResourceId[0];
    notifyToXboard(HTTP_DELETE, uri, "");

    //POST To xbroker
    string msgToXbroker = "";
    std::lock_guard<std::mutex> lock(m_mt);
    bizmod::ResourceBundle resourceBundle;
    //for (int i = 0; i < vctOldDevice.size(); i++) {
    for (auto &device : oldDevices) {
        GetLocalResourceDataByDevice(device, resourceBundle);
    }
    resourceBundle.SerializeToString(&msgToXbroker);
    writeXnorthShm(msgToXbroker);
    Infof("DeleteDevices finish");
    google::protobuf::ShutdownProtobufLibrary();
    return ERROR_NONE;
}

bool CmdbManager::UpdateTransfer(const S_Device &reqDevice, S_Device &oldDevice) {
    map<string, string> mapReqTransfer, mapOldTransfer;
    StringToMap(reqDevice.m_sTransfer, mapReqTransfer);
    enum TypeUpdate { Update_none, Update_group };
    TypeUpdate type = Update_none;

    do {
        //原设备无transfer，直接替换
        if (oldDevice.m_sTransfer.size() == 0) {
            Errorf("device.m_sTransfer.size() == 0");
            oldDevice.m_sTransfer = reqDevice.m_sTransfer;
            //若是com，需进行更新
            if (mapReqTransfer["transfer"] == "ComTransfer") {
                type = Update_group;
            }
            break;
        }

        //新请求为tcp，无论现有是tcp或者com，都直接覆盖
        if (mapReqTransfer["transfer"] == "TcpTransfer") {
            Errorf("new transfer is Tcp, write direct");
            oldDevice.m_sTransfer = reqDevice.m_sTransfer;
            break;
        }
        //新请求不是tcp, 也不是Com，认为是异常，直接返回
        if (mapReqTransfer["transfer"] != "ComTransfer") {
            Errorf("req transfer wrong: %s", mapReqTransfer["transfer"].c_str());
            break;
        }
        //新请求为Com
        oldDevice.m_sTransfer = replaceString(oldDevice.m_sTransfer, "/dev/ttyS", "COM");
        StringToMap(oldDevice.m_sTransfer, mapOldTransfer);
        //现有是Tcp，则刷写本身，再进行覆盖新com下的通信参数
        if (mapOldTransfer["transfer"] == "TcpTransfer") {
            Errorf("new transfer is Com, old is tcp");
            oldDevice.m_sTransfer = reqDevice.m_sTransfer;
            type = Update_group;
            break;
        }
        //若现有设备不是tcp, 也不是com，直接刷
        if (mapOldTransfer["transfer"] != "ComTransfer") {
            oldDevice.m_sTransfer = reqDevice.m_sTransfer;
            break;
        }
        //新请求是com，现有设备也是Com
        //不管com是否相同，则都需要刷本身，并且更新request新com下的参数
        Errorf("old com:%s, req com:%s", mapOldTransfer["com"].c_str(), mapReqTransfer["com"].c_str());
        //if(mapOldTransfer["com"] == mapReqTransfer["com"]) {
            oldDevice.m_sTransfer = reqDevice.m_sTransfer;
            type = Update_group;
            Errorf("new transfer is Com, old is com");
            //break;
        //}
        //oldDevice.m_sTransfer = replaceString(oldDevice.m_sTransfer, mapOldTransfer["com"], mapReqTransfer["com"]);
        //type = Update_group;
    } while (0);

    //若需要刷组信息，则覆盖组下设备的transfer
    if (type == Update_group) {
        Errorf("update group");
        std::list<S_Device> groupDevices;

        string com = replaceString(mapReqTransfer["com"], "COM", "/dev/ttyS");
        Errorf("old:%s, com:%s", mapReqTransfer["com"].c_str(), com.c_str());
        GetDeviceListByTransfer(com, groupDevices);
        for (auto &d : groupDevices) {
            d.m_sTransfer = reqDevice.m_sTransfer;
        }
        Errorf("a3");
        updateDevicesToDB(groupDevices);
        Errorf("write db done");
    }
    return true;
}

/* 更新设备信息：
 * step1: 解析出request内容中的resource id和attribute
 * step2: 根据resource id寻找到对应的device
 * step3: 读取出device的attribute，将request中的attribute相关字段更新入device
 * step4: 更新数据库
*/
E_ERROR CmdbManager::UpdateDevices(const string &req_content) {
    CJsonObject reqParser(req_content);
    int array_size = reqParser["devices"].GetArraySize();
    if (array_size == 0) {
        Errorf("UpdateDevices devices len==0");
        return ERROR_READ_FAIL;
    }
    //解析出每个device的attribute信息
    std::vector<S_Device> vctReqDevice;
    std::vector<string> vctResourceId;
    for (int i = 0; i < array_size; i++) {
        S_Device device;
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::RESOURCE_ID, device.m_sResourceId)) {
            Errorf("UpdateDevices device %d not found resource id", i);
            return ERROR_PARAM_ERROR;
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_TYPE, device.m_sDeviceType)) {
            device.m_sDeviceType = "";
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::NAME, device.m_sName)) {
            device.m_sName = "";
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::PROTOCOL, device.m_sProtocol)) {
            device.m_sProtocol = "";
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::TRANSFER, device.m_sTransfer)) {
            device.m_sTransfer = "";
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
            device.m_sStatusRule = "";
        }
        if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
            device.m_iLimitInterval = 0;
        }
        vctResourceId.push_back(device.m_sResourceId);
        vctReqDevice.push_back(device);
    }

    //先根据req的resource id列表，寻找到所有的设备列表
    std::list<S_Device> oldDevices;
    GetDeviceListByResourceId(vctResourceId, oldDevices);

    enum TypeUpdate { Update_none, Update_group };
    TypeUpdate type = Update_none;
    //再将其中每一个device的attribute值覆盖掉
    for (int reqDevIdx = 0; reqDevIdx < vctReqDevice.size(); reqDevIdx++) {
        S_Device reqDevice = vctReqDevice[reqDevIdx];
        string req_attr = vctReqDevice[reqDevIdx].m_sAttributes;
        for (auto &device : oldDevices) {
            if (reqDevice.m_sResourceId == device.m_sResourceId) {//找到后，更新以下字段
                if (reqDevice.m_sName.size() > 0) {
                    device.m_sName = reqDevice.m_sName;
                }
                if (reqDevice.m_sTransfer.size() > 0 && reqDevice.m_sTransfer != device.m_sTransfer) {
                    UpdateTransfer(reqDevice, device);
                }
                if (reqDevice.m_sDeviceType.size() > 0) {
                    device.m_sDeviceType = reqDevice.m_sDeviceType;
                }
                if (reqDevice.m_sProtocol.size() > 0) {
                    device.m_sProtocol = reqDevice.m_sProtocol;
                }
                if (reqDevice.m_sStatusRule.size() > 0) {
                    device.m_sStatusRule = reqDevice.m_sStatusRule;
                }
                CJsonObject parser(device.m_sAttributes);
                if (reqDevice.m_iLimitInterval != 0) {
                    parser.Set(XwebLabel::LIMIT_INTERVAL, reqDevice.m_iLimitInterval);
                }
                if (reqDevice.m_sStatusRule.size() > 0) {
                    parser.Set(XwebLabel::STATUS_RULE, reqDevice.m_sStatusRule);
                }
                if (reqDevice.m_sName.size() > 0) {
                    parser.Set(XwebLabel::NAME, reqDevice.m_sName);
                }
                device.m_sAttributes = parser.ToString();
            }
        }
    }
    //将新的设备列表更新到数据库中
    updateDevicesToDB(oldDevices);

    //通知采集模块
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
    for (int i = 0; i < array_size; i++) {
        dataObj[XwebLabel::RESOURCE_ID].Add(vctReqDevice[i].m_sResourceId);
    }
    notifyToXboard(HTTP_POST, "/update", dataObj.ToString());

    //POST To xbroker
    string msgToXbroker = "";
    std::lock_guard<std::mutex> lock(m_mt);
    bizmod::ResourceBundle resourceBundle;
    for (auto &device : vctReqDevice) {
        GetLocalResourceDataByDevice(device, resourceBundle);
    }
    resourceBundle.SerializeToString(&msgToXbroker);
    writeXnorthShm(msgToXbroker);
    google::protobuf::ShutdownProtobufLibrary();
    return ERROR_NONE;
}

// UpdateDevicesStatus 启动/停止采集，更改设备状态，根据resource_id列表，找到相关设备，更新状态，再更新到数据库中，over
E_ERROR CmdbManager::UpdateDevicesStatus(const std::vector<string> &vctReqResourceId, int is_collect) {
    if (vctReqResourceId.size() == 0) {
        return ERROR_PARAM_ERROR;
    }

    std::list<S_Device> devices;
    if (!GetDeviceListByResourceId(vctReqResourceId, devices)) {
        Errorf("UpdateDevicesStatus get none device");
        return ERROR_DB_READ_FAIL;
    }
    for (auto &device : devices) {
        device.m_iIsCollect = is_collect;
    }
    
    E_ERROR ec = updateDevicesToDB(devices);
    if (ec != ERROR_NONE) {
        return ERROR_DB_WRITE_FAIL;
    }

    //Post to xboard
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
    for (auto &device : devices) {
        dataObj[XwebLabel::RESOURCE_ID].Add(device.m_sResourceId);
    }
    dataObj.Set(XwebLabel::IS_COLLECT, is_collect);
    notifyToXboard(HTTP_POST, "/status", dataObj.ToString());

    return ERROR_NONE;
}

//GetDeviceReadSpotList 根据resourceid 寻找到device_type，再去加载驱动json文件中的测点信息内容
E_ERROR CmdbManager::GetDeviceReadSpotList(const string &resourceId, string &path) {
    string device_type;
    if (FindDeviceTypeByResourceId(resourceId, device_type) != ERROR_NONE) {
        Errorf("GetDeviceReadSpotList cannot find device type");
        return ERROR_READ_FAIL;
    }
    E_ERROR err = GetDriverSpotsCJsonObject(device_type, path);
    if (err != ERROR_NONE) {
        Errorf("GetDeviceReadSpotList GetDriverSpotList fail");
        return err;
    }

    return ERROR_NONE;
}

//GetDeviceSpotsStatus 根据resourceid 寻找到设备测点状态
//向采集模块获取resource_id下的测点状态
E_ERROR CmdbManager::GetDeviceSpotsStatus(const string &resourceId, CJsonObject &spotStatusArray) {
    HTTPClientSession s(m_sXboardIp, m_iXboardPort);
    string uri = "/value?resource_id=" + resourceId + "&debug_id=de427434365111e9896a0050563ff0cf";
    HTTPRequest request("GET", uri);
    s.sendRequest(request);

    HTTPResponse response;
    std::istream &rs = s.receiveResponse(response);
    std::ostringstream ostr;
    StreamCopier::copyStream(rs, ostr);
    string respContent = ostr.str();
    CJsonObject parser(respContent);
    if (parser.IsNull(XwebLabel::DATA) || parser[XwebLabel::DATA].IsNull(XwebLabel::SPOTS)) {
        Errorf("GetDeviceSpotsStatus return value is invalid");
        return ERROR_XBOARD_RESP_FAIL;
    }
    int spotCount = parser[XwebLabel::DATA][XwebLabel::SPOTS].GetArraySize();
    if (spotCount == 0) {
        Errorf("GetDeviceSpotsStatus get value fail");
        return ERROR_READ_FAIL;
    }
    //根据resourceid 获取device type
    string device_type;
    FindDeviceTypeByResourceId(resourceId, device_type);

    for (int i = 0; i < spotCount; i++) {
        int time;
        string value;
        string spot_id;
        int status;

        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::TIME, time);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::VALUE, value);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::RESOURCE_ID, spot_id);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::STATUS, status);

        CJsonObject obj;
        obj.Set(XwebLabel::TIMESTAMP, time);
        obj.Set(XwebLabel::REAL_VALUE, value);
        obj.Set(XwebLabel::STATUS, status);
        obj.Set(XwebLabel::RESOURCE_ID, spot_id);

        { //根据0_2_1_600_0，得到stardard id 1_600_0
            //根据0_101_1，获取到的id 1，查找对应测点spot_id 1_1_2
            std::vector<string> vctSpotId = splitString(spot_id, "_");
            if (vctSpotId.size() < 5) {
                Errorf("GetDeviceSpotsStatus spot id size wrong:%d", vctSpotId.size());
                return ERROR_READ_FAIL;
            }
            string standard_id = vctSpotId[2] + "_" + vctSpotId[3] + "_" + vctSpotId[4];
            string value_type = "";
            GetSpotValueType(device_type, standard_id, value_type);
            obj.Set(XwebLabel::VALUE_TYPE, value_type);
            if (value_type == "float") {
                obj.Set(XwebLabel::PRECISION, "2");
            } else {
                obj.Set(XwebLabel::PRECISION, "0");
            }
        }

        spotStatusArray.Add(obj);
    }
    return ERROR_NONE;
}

int CmdbManager::ControlSpotStatus(const string &resourceId, const string &value, string &errCode, string &errorMsg) {
    CJsonObject obj;
    obj.Set(XwebLabel::RESOURCE_ID, resourceId);
    obj.Set(XwebLabel::VALUE, value);

    HTTPClientSession s(m_sXboardIp, m_iXboardPort);
    string uri = "/control";
    HTTPRequest request("POST", uri);
    request.setContentLength((int) obj.ToString().size());
    s.sendRequest(request) << obj.ToString();

    HTTPResponse response;
    std::istream &rs = s.receiveResponse(response);
    std::ostringstream ostr;
    StreamCopier::copyStream(rs, ostr);
    string respContent = ostr.str();
    CJsonObject respObj(respContent);

    respObj.Get("error_code", errCode);
    respObj.Get("error_msg", errorMsg);
    Infof("errCode:%s, errorMsg:%s", errCode.c_str(), errorMsg.c_str());

    return ERROR_NONE;
}

E_ERROR CmdbManager::DeviceConnectionTest(const string &resourceId, string &respString) {
    string uri = "/test?resource_id=" + resourceId;

    httpClient client(m_sXboardIp, m_iXboardPort, 10000);
    auto req = client.GetRequest();
    auto resp = client.GET(uri, req);
    if (resp.status != 200) {
        Errorf("DeviceConnectionTest resp invalid, status:%d", resp.status);
        return ERROR_READ_FAIL;
    }

    if (resp.body.size() == 0) {
        Errorf("DeviceConnectionTest resp size == 0");
        return ERROR_READ_FAIL;
    }

    respString = resp.body;
    return ERROR_NONE;
}

//GetLocalResourceByDevice 根据提供的设备信息，整理设备和测点的信息，组合成北向需要的格式
E_ERROR CmdbManager::GetLocalResourceByDevice(const S_Device &device, string &result, int deleted) {
    //先取设备
    CJsonObject deviceObj;
    deviceObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
    deviceObj.Set(XwebLabel::PARENT_ID, "project_root");
    deviceObj.Set(XwebLabel::VERSION, to_string(device.m_iVersion));
    if (deleted == -1) {
        deviceObj.Set(XwebLabel::DELETED, device.m_iDeleted); //设置成固定的值
    } else {
        deviceObj.Set(XwebLabel::DELETED, deleted);
    }

    CJsonObject attrParser(device.m_sAttributes);
    attrParser.AddEmptySubObject("template_page");
    attrParser["template_page"].Set("templateType", "");

    Infof("GetLocalResourceByDevice, m_sDeviceType:", device.m_sDeviceType.c_str());
    std::vector<string> devType = splitStringByIndex(device.m_sDeviceType, ".", 3);
    if (devType.size() == 2) {
        attrParser.Set(XwebLabel::DEVICE_INFO, devType[0]);
        attrParser.Set(XwebLabel::VENDOR_INFO, devType[1]);
    } else {
        Errorf("Unexpected device_type: %s", device.m_sDeviceType.c_str());
    }

    deviceObj.Set(XwebLabel::ATTRIBUTES, attrParser.ToString());
    result = deviceObj.ToString();

    //再取设备的各个测点
    string spotJsonPath = "";
    GetDeviceReadSpotList(device.m_sResourceId, spotJsonPath);
    CJsonObject resultObj;
    if (!resultObj.BindFile(spotJsonPath)) {
        Errorf("GetLocalResourceByDevice cannot found %s", spotJsonPath.c_str());
        return ERROR_READ_FAIL;
    }
    int spot_size = resultObj[XwebLabel::DATA].GetArraySize();
    string version = to_string(device.m_iVersion);
    string map_ids;
    for (int i = 0; i < spot_size; i++) {
        CJsonObject tmpObj;
        resultObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, map_ids);
        tmpObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId + "_" + map_ids);
        tmpObj.Set(XwebLabel::PARENT_ID, device.m_sResourceId);
        tmpObj.Set(XwebLabel::VERSION, version);
        tmpObj.Set(XwebLabel::DELETED, device.m_iDeleted);
        tmpObj.Set(XwebLabel::ATTRIBUTES, resultObj[XwebLabel::DATA][i].ToString());

        result += "\r\n" + tmpObj.ToString();
    }
    return ERROR_NONE;
}

//GetLocalResourceDataByDevice 根据提供的设备信息，整理设备和测点的信息，组合成北向需要的格式Protobuf
E_ERROR CmdbManager::GetLocalResourceDataByDevice(const S_Device &device, bizmod::ResourceBundle &result, int deleted) {
    bizmod::Resource *pOneResource = nullptr;
    //先取设备
    pOneResource = result.add_resources();
    pOneResource->set_resource_id(device.m_sResourceId);
    pOneResource->set_parent_id("project_root");
    pOneResource->set_version((int64) device.m_iVersion);
    if (deleted == -1) {
        pOneResource->set_deleted(device.m_iDeleted);
    } else {
        pOneResource->set_deleted(deleted); //设置成固定的值
    }

    CJsonObject attrParser(device.m_sAttributes);
    attrParser.AddEmptySubObject("template_page");
    attrParser["template_page"].Set("templateType", "");

    std::vector<string> devType = splitStringByIndex(device.m_sDeviceType, ".", 3);
    if (devType.size() == 2) {
        attrParser.Set(XwebLabel::DEVICE_INFO, devType[0]);
        attrParser.Set(XwebLabel::VENDOR_INFO, devType[1]);
    } else {
        Errorf("Unexpected device_type: %s", device.m_sDeviceType.c_str());
    }
    pOneResource->set_attributes(attrParser.ToString());

    //再取设备的各个测点
    string spotJsonPath = string();
    GetDeviceReadSpotList(device.m_sResourceId, spotJsonPath);
    CJsonObject resultObj;
    if (!resultObj.BindFile(spotJsonPath)) {
        Errorf("GetLocalResourceByDevice cannot found %s", spotJsonPath.c_str());
        return ERROR_READ_FAIL;
    }
    int spot_size = resultObj[XwebLabel::DATA].GetArraySize();
    string map_ids;
    for (int i = 0; i < spot_size; i++) {
        pOneResource = result.add_resources();
        resultObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, map_ids);
        pOneResource->set_resource_id(device.m_sResourceId + "_" + map_ids);
        pOneResource->set_parent_id(device.m_sResourceId);
        pOneResource->set_version((int64) device.m_iVersion);
        pOneResource->set_deleted(device.m_iDeleted);
        pOneResource->set_attributes(resultObj[XwebLabel::DATA][i].ToString());
    }
    return ERROR_NONE;
}

//GetLocalResource 提取所有设备信息及相关测点信息，组合成北向需要的格式
E_ERROR CmdbManager::GetLocalResource(string &result, bool isAsync, string token) {
    if (!isAsync) {
        std::list<S_Device> devices;
        if (GetDeviceList(devices) != ERROR_NONE) {
            Errorf("CmdbManager::GetLocalResource GetDeviceList fail");
            return ERROR_READ_FAIL;
        }
        Infof("GetLocalResource size:%d", devices.size());
        for (auto &device : devices) {
            string tmp;
            GetLocalResourceByDevice(device, tmp);
            result += "\r\n" + tmp;
        }
    } else {
        auto fn = [=]() {
            std::list<S_Device> devices;
            if (GetDeviceList(devices) != ERROR_NONE) {
                Errorf("CmdbManager::GetLocalResource GetDeviceList fail");
                return ERROR_READ_FAIL;
            }
            std::lock_guard<std::mutex> lock(m_mt);
            string msgToXbroker;
            for (auto &device : devices) {
                bizmod::ResourceBundle resourceBundle;
                GetLocalResourceDataByDevice(device, resourceBundle);
                resourceBundle.SerializeToString(&msgToXbroker);
                writeXnorthShm(msgToXbroker, token);
            }
            //发送Resource结束标志
            //bizmod::ResourceBundle resourceBundle;
            //bizmod::Resource *pOneResource = nullptr;
            //pOneResource = resourceBundle.add_resources();
            //pOneResource->set_resource_id("@EOF");

            //resourceBundle.SerializeToString(&msgToXbroker);
            writeXnorthShm("@EOF", token);
            google::protobuf::ShutdownProtobufLibrary();
        };
        thread t1(fn);
        t1.detach();
        result += "\r\n";
    }
    return ERROR_NONE;
}

E_ERROR CmdbManager::GetDeviceCount(int &n) {
    try {
        Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("GetDeviceList cmdb session connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        session.setConnectionTimeout(5);
        if (!session.isConnected()) {
            Errorf("GetDeviceList session cannot connect");
            return ERROR_CONNECT_FAIL;
        }

        std::vector<int> totals;
        session << "SELECT count(*) FROM devices WHERE deleted = 0", into(totals), now;
        n = totals[0];
    } catch (const std::exception &e) {
        Errorf("CmdbManager::GetDeviceList %s", e.what());
        return ERROR_WRITE_FAIL;
    }

    return ERROR_NONE;
}

//获取指定测点状态
E_ERROR CmdbManager::GetSpotStatus(const string &resourceId, const string &contentBody, CJsonObject &spotStatusArray) {
    HTTPClientSession s(m_sXboardIp, m_iXboardPort);
    HTTPRequest request("POST", "/value");
    request.setContentLength((int) contentBody.length());
    s.sendRequest(request) << contentBody;

    HTTPResponse response;
    std::istream &rs = s.receiveResponse(response);
    std::ostringstream ostr;
    StreamCopier::copyStream(rs, ostr);
    string respContent = ostr.str();
    CJsonObject parser(respContent);
    int spotCount = parser[XwebLabel::DATA][XwebLabel::SPOTS].GetArraySize();
    if (spotCount == 0) {
        Errorf("get value fail");
        return ERROR_READ_FAIL;
    }

    for (int i = 0; i < spotCount; i++) {
        int time;
        string value;
        string spot_id;
        int status;

        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::TIME, time);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::VALUE, value);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::RESOURCE_ID, spot_id);
        parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::STATUS, status);

        CJsonObject obj;
        obj.Set(XwebLabel::TIMESTAMP, time);
        obj.Set(XwebLabel::REAL_VALUE, value);
        obj.Set(XwebLabel::STATUS, status);
        obj.Set(XwebLabel::RESOURCE_ID, spot_id);

        string value_type;
        //根据0_101_1，获取到的id 1，查找对应测点spot_id 1_1_2
        std::vector<string> vctSpotId = splitString(spot_id, "_");
        if (vctSpotId.size() != 5) {
            Errorf("spot id size wrong:%d", vctSpotId.size());
            return ERROR_READ_FAIL;
        }
        int id = decStringToInt(vctSpotId[2]);//计算spot id的最后一位数字
        spotStatusArray.Add(obj);
    }
    return ERROR_NONE;

}

E_ERROR CmdbManager::RefreshXnorth() {
    Debugf("start RefreshXnorth");
    auto toNorth = [&]() {
        std::list<S_Device> devices;
        GetDeviceList(devices);

        //POST To xbroker
        string msgToXbroker;
        int device_cnt = devices.size();
        //for (int i = 0; i < device_cnt; i++) {
        for (auto &device : devices) {
            string tmp;
            GetLocalResourceByDevice(device, tmp);
            msgToXbroker += tmp;
        }
        writeXnorthShm(msgToXbroker);
    };
    thread t(toNorth);
    t.detach();
    return ERROR_NONE;
}
