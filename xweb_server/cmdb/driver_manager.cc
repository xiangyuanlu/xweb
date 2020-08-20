#include <map>

#include "cmdb_manager.h"

#include "Poco/Data/Statement.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "template/loadManage.h"

using namespace xbrother;
using namespace Poco::Data::Keywords;
using Poco::Data::Session;

E_ERROR CmdbManager::initDrivers() {
    std::list<S_Driver> existDrivers;
    auto err = getDrivers(existDrivers);
    if (err != ERROR_NONE) {
        return err;
    }
    map<string, S_Driver> mDrivers;
    for (auto &d : existDrivers) {
        mDrivers[d.m_sDeviceType] = d;
    }

    std::vector<string> driverFiles;
    loadManage::listTemplates(driverFiles);

    std::list<S_Driver> drivers;
    for (auto &drvFile : driverFiles) {
        if (!stringEndWith(drvFile, ".xlsx")) {
            continue;
        }
        string deviceType = replaceString(stripString(drvFile, ".xlsx"), "_", ".");
        if (mDrivers.find(deviceType) != mDrivers.end()) {
            continue;
        }

        //读取测点总数，并更新到数据表中
        auto x = loadManage::load(deviceType);
        if (!x) {
            Errorf("initDrivers loadManage load fail: %s", deviceType.c_str());
            return ERROR_READ_FAIL;
        }
        baseInfo info = x->getBaseInfo();
        int readSpotCnt = x->getReadLineNum();

        CJsonObject attrObj;
        attrObj.Set(XwebLabel::READ_SPOT_CNT, readSpotCnt);

        string name = info["company"] + "/" + info["type"] + "/" + info["model"];
        attrObj.Set(XwebLabel::NAME, name);

        S_Driver drv;
        drv.m_sAttributes = attrObj.ToString();
        drv.m_sDeviceType = deviceType;

        drv.m_sDeviceInfo = name;
        if (info["group"] != "") {
            drv.m_sDeviceInfo = info["group"];
        }

        drv.m_sFileName = drvFile;
        drv.m_iUpTime = int(time(NULL));
        drv.m_sProtocol = info.at("protocol");
        drv.m_iStatus = 0;
        drv.m_iDeleted = 0;


        drivers.push_back(drv);

        UpdateDriverSpotsToJsonFile(deviceType);
    }

    return updateDriversToDb(drivers);
}

E_ERROR CmdbManager::updateDriversToDb(std::list<S_Driver> &drivers) {
    if (drivers.size() == 0) {
        return ERROR_NONE;
    }

    std::vector<string> deviceTypes;
    std::vector<string> deviceInfos;
    std::vector<string> protocols;
    std::vector<int> upTimes;
    std::vector<string> fileNames;
    std::vector<int> stats;
    std::vector<string> attrs;

    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    for (auto &d : drivers) {
        deviceTypes.push_back(d.m_sDeviceType);
        deviceInfos.push_back(d.m_sDeviceInfo);
        protocols.push_back(d.m_sProtocol);
        upTimes.push_back(d.m_iUpTime);
        fileNames.push_back(d.m_sFileName);
        stats.push_back(d.m_iStatus);
        attrs.push_back(d.m_sAttributes);
    }

    session << "REPLACE INTO drivers (device_type, device_info, protocol, up_time, file_name, status, attributes) VALUES(?, ?, ?, ?, ?, ?, ?)",
            use(deviceTypes), use(deviceInfos), use(protocols), use(upTimes), use(fileNames), use(stats), use(attrs), now;
    std::vector<string> vctResourceId;
    int cnt = deviceTypes.size();
    for (int i = 0; i < cnt; i++) {
        string device_type = deviceTypes[i];
        std::list<S_Device> devices;
        if (GetDeviceListByDeviceType(device_type, devices) != ERROR_NONE) {
            continue;
        }
        for (auto &device : devices) {
            vctResourceId.push_back(device.m_sResourceId);
        }
    }

    //通知采集模块
    if (vctResourceId.size() == 0) {
        Warnf("updateDriversToDb resource id size == 0, not notify to xboard");
        return ERROR_NONE;
    }
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
    for (int i = 0; i < vctResourceId.size(); i++) {
        dataObj[XwebLabel::RESOURCE_ID].Add(vctResourceId[i]);
    }
    notifyToXboard(HTTP_POST, "/update", dataObj.ToString());
    system("killall xnorth");   //重新加载xnorth从而重新推送Resource
    return ERROR_NONE;
}

E_ERROR CmdbManager::getDrivers(const string &query, S_Page &page, std::list<S_Driver> &drivers) {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    string q = "%" + query + "%";
    int offset = (page.number - 1) * page.size;
    if (offset < 0) {
        offset = 0;
    }

    std::vector<string> deviceTypes;
    std::vector<string> deviceInfos;
    std::vector<string> protocols;
    std::vector<int> upTimes;
    std::vector<string> fileNames;
    std::vector<int> stats;
    std::vector<int> totals;
    std::vector<string> attrs;

    session << "SELECT count(*) FROM drivers WHERE device_type LIKE ? OR device_info LIKE ?", use(q), use(q), into(totals), now;
    page.total = totals[0];

    session << "SELECT device_type, device_info, protocol, up_time, file_name, status, attributes FROM drivers WHERE device_type LIKE ? OR device_info LIKE ? ORDER BY up_time DESC LIMIT ?, ?",
            use(q), use(q), use(offset), use(page.size), into(deviceTypes), into(deviceInfos), into(protocols), into(upTimes), into(fileNames), into(stats), into(attrs), now;
    int count = deviceTypes.size();
    for (int i = 0; i < count; i++) {
        S_Driver drv;
        drv.m_sDeviceType = deviceTypes[i];
        drv.m_sDeviceInfo = deviceInfos[i];
        drv.m_sProtocol = protocols[i];
        drv.m_iUpTime = upTimes[i];
        drv.m_sFileName = fileNames[i];
        drv.m_iStatus = stats[i];

        drv.m_sAttributes = attrs[i];
        CJsonObject attrObj(attrs[i]);
        attrObj.Get(XwebLabel::READ_SPOT_CNT, drv.m_iReadSpotCnt);

        drivers.push_back(drv);
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::GetReadSpotCntByDeviceTypeFromDriverTable(string &deviceType, int &readSpotCnt) {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    std::vector<string> attrs;
    session << "SELECT attributes FROM drivers WHERE device_type LIKE ?", use(deviceType), into(attrs), now;

    int cnt = attrs.size();
    if (cnt >= 1) {
        CJsonObject attrObj(attrs[0]);
        if (!attrObj.Get(XwebLabel::READ_SPOT_CNT, readSpotCnt)) {
            return ERROR_READ_FAIL;
        }
    } else {
        return ERROR_READ_FAIL;
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::getDrivers(std::list<S_Driver> &drivers) {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    std::vector<string> deviceTypes;
    std::vector<string> deviceInfos;
    std::vector<string> protocols;
    std::vector<int> upTimes;
    std::vector<string> fileNames;
    std::vector<int> stats;
    std::vector<string> attrs;

    session << "SELECT device_type, device_info, protocol, up_time, file_name, status, attributes FROM drivers ORDER BY up_time DESC ",
            into(deviceTypes), into(deviceInfos), into(protocols), into(upTimes), into(fileNames), into(stats), into(attrs), now;

    int cnt = deviceTypes.size();
    for (int i = 0; i < cnt; i++) {
        S_Driver drv;
        drv.m_sDeviceType = deviceTypes[i];
        drv.m_sDeviceInfo = deviceInfos[i];
        drv.m_sProtocol = protocols[i];
        drv.m_iUpTime = upTimes[i];
        drv.m_sFileName = fileNames[i];
        drv.m_iStatus = stats[i];
        drv.m_sAttributes = attrs[i];
        CJsonObject attrObj(attrs[i]);
        attrObj.Get(XwebLabel::READ_SPOT_CNT, drv.m_iReadSpotCnt);

        drivers.push_back(drv);
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::getDriversByDeviceType(string &deviceType, std::list<S_Driver> &drivers) {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }

    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    std::vector<string> deviceTypes;
    std::vector<string> deviceInfos;
    std::vector<string> protocols;
    std::vector<int> upTimes;
    std::vector<string> fileNames;
    std::vector<int> stats;
    std::vector<string> attrs;

    session << "SELECT device_type, device_info, protocol, up_time, file_name, status, attributes FROM drivers WHERE device_type = ? ORDER BY up_time DESC",
            use(deviceType), into(deviceTypes), into(deviceInfos), into(protocols), into(upTimes), into(fileNames), into(stats), into(attrs), now;

    for (int i = 0; i < deviceTypes.size(); i++) {
        S_Driver drv;
        drv.m_sDeviceType = deviceTypes[i];
        drv.m_sDeviceInfo = deviceInfos[i];
        drv.m_sProtocol = protocols[i];
        drv.m_iUpTime = upTimes[i];
        drv.m_sFileName = fileNames[i];
        drv.m_iStatus = stats[i];
        drv.m_sAttributes = attrs[i];

        drivers.push_back(drv);
    }

    return ERROR_NONE;
}

// 删除驱动信息
E_ERROR CmdbManager::RemoveDriver(string &deviceType) {
    //删除数据库
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        Errorf("RemoveDriver get connect fail");
        return ERROR_CONNECT_TIMEOUT;
    }

    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
        Errorf("RemoveDriver connect db fail");
        return ERROR_CONNECT_FAIL;
    }
    session << "DELETE FROM drivers WHERE device_type = ?", use(deviceType), now;

    // 删除驱动文件
    if (!loadManage::removeTemplate(deviceType)) {
        Errorf("RemoveDriver removeTemplate fail");
        return ERROR_DRIVER_REMOVE_FAIL;
    }

    //删除测点列表json文件
    string path = m_sDriverJsonDir + deviceType + ".json";
    if (CanAccess(path)) {
        writeSystemCmdWithoutResult("rm " + path);
    }
    return ERROR_NONE;
}
