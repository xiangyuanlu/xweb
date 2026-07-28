#include <Poco/StreamCopier.h>

#include <cinatra.hpp>
#include <regex>
#include <nlohmann/json.hpp>
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "Poco/Data/Statement.h"
// #include "Poco/Net/HTTPClientSession.h"
// #include "Poco/Net/HTTPRequest.h"
// #include "Poco/Net/HTTPResponse.h"
#include "cinatra.hpp"
#include "cmdb_manager.h"
#include "common/file.h"
#include "template/label.h"
#include "template/loadManage.h"
using namespace Poco;
// using Poco::Net::HTTPClientSession;
// using Poco::Net::HTTPRequest;
// using Poco::Net::HTTPResponse;

using namespace xbrother;
using namespace Poco::Data::Keywords;

using Poco::Data::Session;
int checkIOPassthrough();
// 0:成功 大于1：该index冲突 -1：其他错误
int CmdbManager::uniqueCheckInDB(const std::vector<std::string> &values,
                                 const std::string &field,
                                 const std::string &table) {
  // int CmdbManager::deviceIdCheckInDB(const std::vector<std::string> &values)
  // {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("uniqueCheckInDB session connect timeout");
      return -1;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("uniqueCheckInDB session is not connect");
      return -1;
    }
    std::vector<std::string> temps;
    for (int i = 0, n = values.size(); i < n; ++i) {
      auto val = values[i];
      auto sql =
          "SELECT " + field + " FROM " + table + " WHERE " + field + "=?;";
      session << sql, use(val), into(temps), now;
      // session
      //     << "SELECT device_id FROM devices WHERE device_id=? AND deleted =
      //     0;", use(val), into(temps), now;
      if (!temps.empty()) return i + 1;
    }
  } catch (const std::exception &e) {
    Errorf("uniqueCheckInDB fail: %s", e.what());
    return -1;
  }

  return 0;
}

// 0:成功 大于1：该index冲突 -1：其他错误
int CmdbManager::uniqueCheckInDB(const std::vector<S_Device> &devices,
                                 const std::string &field,
                                 const std::string &table) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("uniqueCheckInDB session connect timeout");
      return -1;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("uniqueCheckInDB session is not connect");
      return -1;
    }
    std::vector<std::string> temps;
    for (int i = 0, n = devices.size(); i < n; ++i) {
      auto device_id = devices[i].m_sDeviceId;
      auto resource_id = devices[i].m_sResourceId;
      auto sql = "SELECT " + field + " FROM " + table + " WHERE " + field +
                 "=? AND resource_id IS NOT ?;";
      session << sql, use(device_id), use(resource_id), into(temps), now;
      if (!temps.empty()) return i + 1;
    }
  } catch (const std::exception &e) {
    Errorf("uniqueCheckInDB fail: %s", e.what());
    return -1;
  }

  return 0;
}

// TODO将上一次deleted=1、含有最大id的记录删除
int CmdbManager::askDevicesWithDeviceID(
    const std::vector<std::string> &device_ids, std::list<S_Device> &devices) {
  // int res = deviceIdCheckInDB(device_ids);
  int res = uniqueCheckInDB(device_ids, "device_id");
  // Errorf("uniqueCheckInDB res: %d", res);
  if (res != 0) return res;
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("askDevicesWithDeviceID session connect timeout");
      return -1;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("askDevicesWithDeviceID session is not connect");
      return -1;
    }
    session << "begin transaction", now;
    for (int i = 0, n = device_ids.size(); i < n; ++i) {
      S_Device device;
      device.m_sName = "";
      device.m_sDeviceId = device_ids[i];
      device.m_sDeviceType = "";
      device.m_iIsCollect = 0;  // 默认stop
      device.m_sProtocol = "";
      device.m_sTransfer = "";
      device.m_sAttributes = "{}";
      device.m_iVersion = 0;
      device.m_iDeleted = DELETED_YES;  //默认YES
      //先添加一个空行来获取一个自增的id，设deleted为1防止误用
      session << "INSERT INTO devices (deleted,device_id) VALUES(1,?); "
                 "SELECT LAST_INSERT_ROWID() FROM devices LIMIT 1;",
          use(device.m_sDeviceId), into(device.m_iId), now;
      char buf[32];
      sprintf(buf, "0_%d", device.m_iId);
      device.m_sResourceId = buf;
      devices.push_back(device);
    }
    session << "commit transaction", now;
  } catch (const std::exception &e) {
    Errorf("askDevicesWithDeviceID fail: %s", e.what());
    return -1;
  }

  return 0;
}

bool CmdbManager::GetDefaultDeviceID(int size,
                                     std::list<std::string> &device_ids) {
  if (size < 1) return false;
  //获取最大的id，以此为基础给出递增device_ids
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("GetDefaultDeviceID session connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("GetDefaultDeviceID session is not connect");
      return false;
    }
    std::vector<int> maxID;
    session << "SELECT MAX(id) FROM devices;", into(maxID), now;
    int baseID;
    if (maxID.size() == 0) {
      baseID = 1;
    } else {
      baseID = maxID[0] + 1;
    }
    for (int i = 0; i < size; i++) {
      char buf[32];
      sprintf(buf, "0_%d", baseID);
      device_ids.push_back(buf);
      baseID++;
    }
  } catch (const std::exception &e) {
    Errorf("GetDefaultDeviceID fail: %s", e.what());
    //如果失败，用0填充
    device_ids.resize(size);
    for (int i = 0; i < size; i++) {
      device_ids.push_back("0");
    }
    return false;
  }

  return true;
}

// updateDevicesToDB 将设备列表的信息更新到数据库中
bool CmdbManager::updateDevicesToDB(std::list<S_Device> &vctDevice) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("updateDevicesToDB session connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("updateDevicesToDB session is not connect");
      return false;
    }

    session << "begin transaction", now;
    for (auto &device : vctDevice) {
      device.m_sTransfer =
          String::Replace(device.m_sTransfer, "COM", "/dev/ttyS");
      session << "REPLACE INTO devices (id, name, resource_id, device_id, "
                 "device_type, is_collect, protocol, transfer, attributes, "
                 "version, deleted) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
          use(device.m_iId), use(device.m_sName), use(device.m_sResourceId),
          use(device.m_sDeviceId), use(device.m_sDeviceType),
          use(device.m_iIsCollect), use(device.m_sProtocol),
          use(device.m_sTransfer), use(device.m_sAttributes),
          use(device.m_iVersion), use(device.m_iDeleted), now;
    }
    session << "commit transaction", now;
  } catch (const std::exception &e) {
    Errorf("updateDevicesToDB fail: %s", e.what());
    return false;
  }
  malloc_trim(0);
  return true;
}

//当该ID是最大ID时保留id,删除以前被置删除位为1的记录,否则直接删除
bool CmdbManager::deleteDevicesInDB(std::list<S_Device> &devices) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("deleteDevicesInDB session connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("deleteDevicesInDB session is not connect");
      return false;
    }

    session << "begin transaction", now;
    for (auto &device : devices) {
      std::list<int> largeID;
      session << "SELECT id FROM devices WHERE id > ? limit 1",
          use(device.m_iId), into(largeID), now;
      if (largeID.empty()) {
        session << "DELETE FROM devices WHERE deleted=1 AND id <?",
            use(device.m_iId), now;
        session << "REPLACE INTO devices (id) VALUES(?)", use(device.m_iId),
            now;
      } else {
        session << "DELETE FROM devices WHERE id = ?", use(device.m_iId), now;
      }
    }
    session << "commit transaction", now;
  } catch (const std::exception &e) {
    Errorf("deleteDevicesInDB fail: %s", e.what());
    return false;
  }
  malloc_trim(0);
  return true;
}

//根据resource
// id，读取数据库，寻找到对应的device_type，再去寻找加载设备驱动excel文件，
bool CmdbManager::FindDeviceTypeByResourceId(const string &resource_id,
                                             string &device_type) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("FindDeviceTypeByResourceId db connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("FindDeviceTypeByResourceId db cannot connect");
      return false;
    }
    string dest_res_id = resource_id;
    std::vector<string> vctDeviceType;
    session << "SELECT device_type FROM devices WHERE resource_id=?;",
        use(dest_res_id), into(vctDeviceType), now;
    if (vctDeviceType.size() == 0) {
      Errorf("FindDeviceTypeByResourceId find no useful device");
      return false;
    }
    device_type = vctDeviceType[0];
  } catch (const std::exception &e) {
    Errorf("FindDeviceTypeByResourceId fail:%s", e.what());
    return false;
  }
  malloc_trim(0);
  return true;
}

bool CmdbManager::GetDeviceListByDeviceType(const string &deviceType,
                                            std::list<S_Device> &devices) {
  std::vector<int> ids;
  std::vector<string> names;
  std::vector<string> resourceIds;
  std::vector<string> deviceIds;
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
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("GetDeviceListByDeviceType cannot connect db");
      return false;
    }

    string device_type = deviceType;
    session << "SELECT id, name, resource_id, device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE device_type=? AND deleted = 0;",
        use(device_type), into(ids), into(names), into(resourceIds),
        into(deviceIds), into(deviceTypes), into(isCollects), into(protocols),
        into(transfers), into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceListByDeviceType find no useful device");
      return false;
    }

    for (int i = 0; i < ids.size(); i++) {
      S_Device device;
      device.m_iId = ids[i];
      device.m_sName = names[i];
      device.m_sResourceId = resourceIds[i];
      device.m_sDeviceId = deviceIds[i];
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
    return false;
  }
  malloc_trim(0);
  return true;
}

bool CmdbManager::GetDeviceListByTransfer(const string &transfer_str,
                                          std::list<S_Device> &devices) {
  std::vector<int> ids;
  std::vector<string> names;
  std::vector<string> resourceIds;
  std::vector<string> deviceIds;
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
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("GetDeviceListByDeviceType cannot connect db");
      return false;
    }

    session << "SELECT id, name, resource_id,device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE deleted = 0;",
        into(ids), into(names), into(resourceIds), into(deviceIds),
        into(deviceTypes), into(isCollects), into(protocols), into(transfers),
        into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceListByTransfer find no useful device");
      return false;
    }
    Errorf("ids cnt:%d", ids.size());
    for (int i = 0; i < ids.size(); i++) {
      map<string, string> mapTransfer;
      String::ToMap(transfers[i], mapTransfer);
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
      device.m_sDeviceId = deviceIds[i];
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

    Errorf("GetDeviceListByTransfer size:%d", devices.size());
  } catch (const std::exception &e) {
    Errorf("GetDeviceListByDeviceType fail:%s", e.what());
    return false;
  }
  malloc_trim(0);
  return true;
}

//从数据库里根据resource id，读取所有设备信息
bool CmdbManager::GetDeviceByResourceId(const string &resourceId,
                                        S_Device &device) {
  std::vector<int> ids;
  std::vector<string> names;
  std::vector<string> resourceIds;
  std::vector<string> deviceIds;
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
    session << "SELECT id, name, resource_id, device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE resource_id=? AND deleted = 0;",
        use(rid), into(ids), into(names), into(resourceIds), into(deviceIds),
        into(deviceTypes), into(isCollects), into(protocols), into(transfers),
        into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceListByResourceId find no useful device");
      return false;
    }

    device.m_iId = ids[0];
    device.m_sName = names[0];
    device.m_sResourceId = resourceIds[0];
    device.m_sDeviceId = deviceIds[0];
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

  malloc_trim(0);
  return true;
}

//从数据库里根据resource id，读取所有设备信息
bool CmdbManager::GetDeviceListByResourceId(
    const std::vector<string> &vctResourceId, std::list<S_Device> &devices) {
  std::vector<int> ids;
  std::vector<string> names;
  std::vector<string> resourceIds;
  std::vector<string> deviceIds;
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
  for (auto rsId : vctResourceId) {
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
    session << "SELECT id, name, resource_id, device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE resource_id IN (?) AND deleted = 0;",
        in(reqResourceIds), into(ids), into(names), into(resourceIds),
        into(deviceIds), into(deviceTypes), into(isCollects), into(protocols),
        into(transfers), into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceListByResourceId find no useful device");
      return false;
    }

    for (int i = 0; i < ids.size(); i++) {
      S_Device device;
      device.m_iId = ids[i];
      device.m_sName = names[i];
      device.m_sResourceId = resourceIds[i];
      device.m_sDeviceId = deviceIds[i];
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
  malloc_trim(0);
  return true;
}

// GetDeviceListByPage 根据page信息从数据库里读取所有deleted=0的设备信息
bool CmdbManager::GetDeviceListByPage(S_Page &page,
                                      std::list<S_Device> &devices) {
  std::vector<int> ids;
  std::vector<string> names;
  std::vector<string> resourceIds;
  std::vector<string> deviceIds;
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
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("sesson cannot connect");
      return false;
    }

    int offset = (page.number - 1) * page.size;
    if (offset < 0) {
      offset = 0;
    }

    session << "SELECT id, name, resource_id, device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE deleted = 0 ORDER BY id ASC LIMIT ?, ?;",
        use(offset), use(page.size), into(ids), into(names), into(resourceIds),
        into(deviceIds), into(deviceTypes), into(isCollects), into(protocols),
        into(transfers), into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceListByPage find no useful device");
      page.total = 0;
      return true;
    }

    for (int i = 0; i < ids.size(); i++) {
      S_Device device;
      device.m_iId = ids[i];
      device.m_sName = names[i];
      device.m_sResourceId = resourceIds[i];
      device.m_sDeviceId = deviceIds[i];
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
    session << "SELECT count(*) FROM devices WHERE deleted = 0;", into(totals),
        now;
    page.total = totals[0];
  } catch (const std::exception &e) {
    Errorf("CmdbManager::GetDeviceListByPage %s", e.what());
    return false;
  }

  malloc_trim(0);
  return true;
}

bool CmdbManager::getDeviceIsCollect(const string &resource_id,
                                     int &is_collect) {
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
    std::vector<int> vctIsCollect;
    std::vector<string> vctResourceId;
    vctResourceId.push_back(resource_id);
    session << "SELECT is_collect FROM devices WHERE resource_id in (?);",
        use(vctResourceId), into(vctIsCollect), now;
    if (vctIsCollect.size() > 0) {
      is_collect = vctIsCollect[0];
    }
  } catch (const std::exception &e) {
    Errorf("CmdbManager::getDeviceIsCollect %s", e.what());
    return false;
  }
  return true;
}

// GetDeviceList 从数据库里读取所有deleted=0的设备信息
// bool CmdbManager::GetDeviceList(std::list<S_Device> &devices) {
//   try {
//     Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
//     if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
//       Errorf("GetDeviceList cmdb session connect timeout");
//       return false;
//     }
//     session.setConnectionTimeout(5);
//     if (!session.isConnected()) {
//       Errorf("GetDeviceList session cannot connect");
//       return false;
//     }

//     std::vector<int> ids;
//     std::vector<string> names;
//     std::vector<string> resourceIds;
//     std::vector<string> deviceIds;
//     std::vector<string> deviceTypes;
//     std::vector<int> isCollects;
//     std::vector<string> protocols;
//     std::vector<string> transfers;
//     std::vector<string> attrs;
//     std::vector<int> vers;
//     std::vector<int> deleteds;
//     session << "SELECT id, name, resource_id, device_id, device_type, "
//                "is_collect, protocol, transfer, attributes, version, deleted
//                " "FROM devices WHERE deleted = 0;",
//         into(ids), into(names), into(resourceIds), into(deviceIds),
//         into(deviceTypes), into(isCollects), into(protocols),
//         into(transfers), into(attrs), into(vers), into(deleteds), now;
//     if (ids.size() == 0) {
//       Errorf("GetDeviceList find no useful device");
//       return true;
//     }
//     for (int i = 0; i < ids.size(); i++) {
//       S_Device device;
//       device.m_iId = ids[i];
//       device.m_sResourceId = resourceIds[i];
//       device.m_sDeviceId = deviceIds[i];
//       device.m_sDeviceType = deviceTypes[i];
//       device.m_iIsCollect = isCollects[i];
//       device.m_sProtocol = protocols[i];
//       device.m_sTransfer = transfers[i];
//       device.m_sAttributes = attrs[i];
//       device.m_iVersion = vers[i];
//       device.m_iDeleted = deleteds[i];

//       CJsonObject attrObj(device.m_sAttributes);
//       if (!attrObj.Get(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval)) {
//         device.m_iLimitInterval = 1000;
//       }
//       if (!attrObj.Get(XwebLabel::STATUS_RULE, device.m_sStatusRule)) {
//         device.m_sStatusRule = "";
//       }
//       attrObj.Get(XwebLabel::READ_SPOT_CNT, device.m_iReadSpotCnt);

//       devices.push_back(device);
//     }
//   } catch (const std::exception &e) {
//     Errorf("CmdbManager::GetDeviceList %s", e.what());
//     return false;
//   }
//   malloc_trim(0);
//   return true;
// }

bool CmdbManager::GetDeviceList(std::list<S_Device> &devices) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("GetDeviceList cmdb session connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("GetDeviceList session cannot connect");
      return false;
    }

    std::vector<int> ids;
    std::vector<string> names;
    std::vector<string> resourceIds;
    std::vector<string> deviceIds;
    std::vector<string> deviceTypes;
    std::vector<int> isCollects;
    std::vector<string> protocols;
    std::vector<string> transfers;
    std::vector<string> attrs;
    std::vector<int> vers;
    std::vector<int> deleteds;
    session << "SELECT id, name, resource_id, device_id, device_type, "
               "is_collect, protocol, transfer, attributes, version, deleted "
               "FROM devices WHERE deleted = 0 ORDER BY device_type;",
        into(ids), into(names), into(resourceIds), into(deviceIds),
        into(deviceTypes), into(isCollects), into(protocols), into(transfers),
        into(attrs), into(vers), into(deleteds), now;
    if (ids.size() == 0) {
      Errorf("GetDeviceList find no useful device");
      return true;
    }
    for (int i = 0; i < ids.size(); i++) {
      S_Device device;
      device.m_iId = ids[i];
      device.m_sResourceId = resourceIds[i];
      device.m_sDeviceId = deviceIds[i];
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
    return false;
  }
  malloc_trim(0);
  return true;
}

bool CmdbManager::getValueType(const string &resource_id, int id,
                               string &value_type) {
  string device_type;
  if (!FindDeviceTypeByResourceId(resource_id, device_type)) {
    Errorf("getValueType cannot find device type");
    return false;
  }
  auto x = loadManage::load(device_type);
  if (!x) {
    Errorf("getValueType loadManage load fail:%s", device_type.c_str());
    return false;
  }

  int readSpotCnt = x->getReadLineNum();
  if (readSpotCnt == 0 || id > readSpotCnt) {
    Errorf("getValueType get no useful spot, or id(%d) >= readSpotCnt(%d)", id,
           readSpotCnt);
    return false;
  }

  Spot *pSpot = x->GetReadSpot(id - 1);
  if (pSpot == nullptr) {
    Errorf("getValueType pSpot nullptr");
    return false;
  }
  value_type = pSpot->GetValue(label::Label_DataType);

  return true;
}

bool CmdbManager::NewDevices(const string &req_content,
                             CJsonObject &device_array, string &err_msg) {
  CJsonObject reqContentParser(req_content);
  int device_cnt = reqContentParser[XwebLabel::DEVICES].GetArraySize();
  std::vector<std::string> device_ids;
  bool ioTransferStat = checkIOPassthrough();
  for (int i = 0; i < device_cnt; i++) {
    //获取device_id
    string device_id = "";
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_ID,
                                                device_id);
    if (device_id.size() > 64) {
      err_msg = "设备编码 " + device_id + " 长度超过了64位";
      return false;
    }
    device_ids.push_back(device_id);
    string protocol = "";
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::PROTOCOL,
                                                protocol);
    if ((ioTransferStat == false) && 
      ((strncmp(protocol.c_str(), "protocol=rainbowC02glibc", strlen("protocol=rainbowC02glibc")) == 0) || 
      (strncmp(protocol.c_str(), "protocol=rainbowA02", strlen("protocol=rainbowA02")) == 0))) {
      err_msg = "创建失败，IO口被占用";
      return false;
    }
    //检查通信参数
    string transfer;
    reqContentParser["devices"][i].Get("transfer", transfer);
    if (!String::Contain(transfer, "ComTransfer")) continue;
    map<string, string> mapTransfer;
    String::ToMap(transfer, mapTransfer);
    if (File::IsUsed(mapTransfer["com"])) {
      int xboard_id = Shell::ProcessId("\"xboard.v2 -f\"");
      string res;
      Shell::ExecCmdWithResultOriginal("fuser " + mapTransfer["com"], res);

      if (String::Contain(res, to_string(xboard_id))) {
        Errorf("%s it is xboard use %s", __FUNCTION__,
               mapTransfer["com"].c_str());
        continue;
      }

      Errorf("%s fail: com %s is been occupied", __FUNCTION__,
             mapTransfer["com"].c_str());
      err_msg = "创建失败，串口被占用";
      return false;
    }
  }

  if (device_ids.size() > 1) {
    //去重
    auto device_idsCopy = device_ids;
    sort(device_idsCopy.begin(), device_idsCopy.end());
    for (auto it = device_idsCopy.begin() + 1; it != device_idsCopy.end();
         it++) {
      if (*it == *(it - 1)) {
        err_msg = "批量设置了重复的设备编码 " + (*it);
        return false;
      }
    }
  }
  //校验
  auto emptyRegex = std::regex("\\s*");
  auto device_idRegex = std::regex("[\u4e00-\u9fa5\\w\\s\\.,\\(\\)#\\$\\*-]+");
  for (const string &device_id : device_ids) {
    if (std::regex_match(device_id, emptyRegex)) {
      err_msg = "设备编码不能为空";
      return false;
    } else if (!std::regex_match(device_id, device_idRegex)) {
      err_msg = "设备编码 " + device_id + " 含有特殊字符";
      return false;
    }
  }

  //先向数据库申请设备列表空间，用于保存新的设备信息，获取到resource id
  std::list<S_Device> devices;
  int curTimeCount = Time::GetSystemTimeCount();
  // bool err = askForDbDeviceList(device_cnt, devices);
  int errIndex = askDevicesWithDeviceID(device_ids, devices);
  if (errIndex != 0) {
    if (errIndex == -1) {
      err_msg = "获取数据库失败";
    } else {
      err_msg = "此次创建的" + std::to_string(errIndex) +
                "号设备的设备编码: " + device_ids[errIndex - 1] +
                " 与其他设备冲突";
    }
    return false;
  }

  //根据request信息，实例化相关设备
  int i = 0;
  for (auto &device : devices) {
    string arrayValue, name, device_type, transfer, protocol, status_rule;
    int limit_interval;

    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::NAME, name);
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_TYPE,
                                                device_type);
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::TRANSFER, transfer);
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::PROTOCOL, protocol);
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::LIMIT_INTERVAL,
                                                limit_interval);
    reqContentParser[XwebLabel::DEVICES][i].Get(XwebLabel::STATUS_RULE,
                                                status_rule);

    //设置返回的内容
    {
      CJsonObject retAttrObj;
      retAttrObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
      retAttrObj.Set(XwebLabel::DEVICE_ID, device.m_sDeviceId);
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
    device.m_iIsCollect =
        COLLECT_COLLECTING;  //修改新建设备默认为采集状态 2020-2-25 wuzhixi
    device.m_iDeleted = DELETED_NO;
    device.m_iLimitInterval = limit_interval;
    device.m_iVersion = curTimeCount;

    int readSpotCnt = 0;
    //    GetReadSpotCntByDeviceTypeFromDriverTable(device_type, readSpotCnt);

    //添加attribute的设备基本信息
    CJsonObject attrObj;
    attrObj.Set(XwebLabel::DEVICE_TYPE, device_type);
    attrObj.Set(XwebLabel::TRANSFER, transfer);
    attrObj.Set(XwebLabel::NAME, name);
    attrObj.Set(XwebLabel::IS_COLLECT, COLLECT_STOPPED);
    attrObj.Set(XwebLabel::DELETED, DELETED_NO);
    attrObj.Set(XwebLabel::CI_TYPE, "2");
    attrObj.Set(XwebLabel::PROTOCOL,
                protocol);  //不使用模板的protocol，使用网页新增的protocol
    attrObj.Set(XwebLabel::STATUS_RULE, status_rule);
    attrObj.Set(XwebLabel::LIMIT_INTERVAL,
                limit_interval);  //不使用模板的protocol，使用网页新增的protocol
    attrObj.Set(XwebLabel::READ_SPOT_CNT, readSpotCnt);

    device.m_sAttributes = attrObj.ToString();
    i++;
    malloc_trim(0);
  }
  //更新设备信息到数据库
  updateDevicesToDB(devices);

  // Post to xboard
  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
  for (auto &device : devices) {
    dataObj[XwebLabel::RESOURCE_ID].Add(device.m_sResourceId);
  }
  notifyToXboard(HTTP_POST, "/update", dataObj.ToString());
  //发布资源,格式暂时沿用北向的
  auto postResourceFunc = [=]() {
    string resourceToken = "";
    GetResourceByDeviceList(devices, resourceToken);
    notifyToXboard(HTTP_POST, "/resource", resourceToken);
  };
  thread postResourceThread(postResourceFunc);
  postResourceThread.detach();

  // POST To xbroker
  auto fn = [=]() {
    std::lock_guard<std::mutex> lock(m_mt);
    int msgsize = 0;
    for (auto &device : devices) {
      WriteDeviceAndSpot(device, msgsize, "");
    }
    Infof("NewDevices end, msg size:%d", msgsize);
  };
  thread t1(fn);
  t1.detach();
  return true;
}

//根据resource id，找到符合的设备列表，依次将设备的deleted设为YES
bool CmdbManager::DeleteDevices(const std::vector<string> &vctReqResourceId, bool waitPushResource) {
  std::list<S_Device> oldDevices;
  GetDeviceListByResourceId(vctReqResourceId, oldDevices);
  if (oldDevices.size() == 0) {
    Errorf("DeleteDevices found device size:%d", oldDevices.size());
    return false;
  }
  for (auto &device : oldDevices) {
    device.m_iDeleted = DELETED_YES;  // find it, set delete = YES
  }

  deleteDevicesInDB(oldDevices);
  //先暂停采集，避免数据推送至北向与删除的资源推送冲突
  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
  for (const auto &device : vctReqResourceId) {
    dataObj[XwebLabel::RESOURCE_ID].Add(device);
  }
  dataObj.Set(XwebLabel::IS_COLLECT, 0);
  notifyToXboard(HTTP_POST, "/status", dataObj.ToString());
  //再通知采集删除设备
  string uri = "/delete?resource_id=" + vctReqResourceId[0];
  for (int i = 1, n = vctReqResourceId.size(); i < n; ++i) {
    uri += ("," + vctReqResourceId[i]);
  }
  notifyToXboard(HTTP_DELETE, uri, "");

  // POST To xbroker
  auto fn = [=]() {
    std::lock_guard<std::mutex> lock(m_mt);
    int msgsize = 0;
    for (auto &device : oldDevices) {
      WriteDeviceAndSpot(device, msgsize, "");
    }
    Infof("DeleteDevices end, msg size:%d", msgsize);
  };
  thread t1(fn);
  if (waitPushResource) {
    t1.join();
  } else {
    t1.detach();
  }


  return true;
}

//写入设备信息到共享内存
bool CmdbManager::WriteDeviceAndSpot(const S_Device &device, int &msgsize,
                                     std::string token) {
  bizmod::ResourceBundle result;
  bizmod::Resource *pOneResource = nullptr;
  int curTime = Time::GetSystemTimeCount();
  //先取设备
  pOneResource = result.add_resources();
  pOneResource->set_resource_id(device.m_sResourceId);
  pOneResource->set_parent_id("project_root");
  pOneResource->set_version((int64)curTime);
  pOneResource->set_deleted(device.m_iDeleted);

  CJsonObject attrParser(device.m_sAttributes);
  attrParser.AddEmptySubObject("template_page");
  attrParser["template_page"].Set("templateType", "");

  std::vector<string> devType =
      String::SplitByIndex(device.m_sDeviceType, ".", 3);
  if (devType.size() == 2) {
    attrParser.Set(XwebLabel::DEVICE_INFO, devType[0]);
    attrParser.Set(XwebLabel::VENDOR_INFO, devType[1]);
  } else {
    Errorf("Unexpected device_type: %s", device.m_sDeviceType.c_str());
  }
  pOneResource->set_attributes(attrParser.ToString());
  //再取设备的各个测点
  string spotJsonPath = "";
  bool getSpotJsonPath = GetDriverSpotsCJsonObject(device.m_sDeviceType, spotJsonPath);
  CJsonObject resultObj;
  if (!getSpotJsonPath || !resultObj.ParseFile(spotJsonPath)) {
    Errorf("GetLocalResourceByDevice cannot found %s", spotJsonPath.c_str());
    if (result.ByteSizeLong() > 0) {
      std::string data;
      result.SerializeToString(&data);
      msgsize += data.size();
      writeXnorthShm(data, token);
      Infof("=======>the deleted device:%s fallback push without spots",
            device.m_sResourceId.c_str());
    }
    return false;
  }
  int spot_size = resultObj[XwebLabel::DATA].GetArraySize();
  // string map_ids;
  string id;
  for (int i = 0; i < spot_size; i++) {
    pOneResource = result.add_resources();
    // resultObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, map_ids);
    resultObj[XwebLabel::DATA][i].Get(XwebLabel::ID, id);
    pOneResource->set_resource_id(device.m_sResourceId + "_" + id);
    pOneResource->set_parent_id(device.m_sResourceId);
    pOneResource->set_version((int64)curTime);
    pOneResource->set_deleted(device.m_iDeleted);
    pOneResource->set_attributes(resultObj[XwebLabel::DATA][i].ToString());

    // 2000测点发一次，大约700k左右
    if (i % 2000 == 0 && i != 0) {
      std::string data;
      result.SerializeToString(&data);
      msgsize += data.size();
      writeXnorthShm(data, token);

      result.clear_resources();
      Infof(
          "=======>the device:%s is to big, split it use 2000, spot_size:%d, "
          "current pos:%d",
          device.m_sResourceId.c_str(), spot_size, i);
    }
  }

  if (result.ByteSizeLong() > 0) {
    std::string data;
    result.SerializeToString(&data);
    msgsize += data.size();
    writeXnorthShm(data, token);
    result.clear_resources();
    Infof("=======>the device:%s , spot_size:%d", device.m_sResourceId.c_str(),
          spot_size);
  }

  malloc_trim(0);
  return true;
}

bool CmdbManager::UpdateTransfer(const S_Device &reqDevice,
                                 S_Device &oldDevice) {
  map<string, string> mapReqTransfer, mapOldTransfer;
  String::ToMap(reqDevice.m_sTransfer, mapReqTransfer);
  enum TypeUpdate { Update_none,
                    Update_group };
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

    if (mapReqTransfer["transfer"] == "UdpTransfer") {
      Infof("new transfer is Udp client, write direct");
      oldDevice.m_sTransfer = reqDevice.m_sTransfer;
      break;
    }
    if (mapReqTransfer["transfer"] == "UdpServerTransfer" ||
        mapReqTransfer["transfer"] == "LuaUdpServerTransfer") {
      Errorf("new transfer is Udp Server, write direct");
      oldDevice.m_sTransfer = reqDevice.m_sTransfer;
      break;
    }
    //新请求为tcp，无论现有是tcp或者com，都直接覆盖
    if (mapReqTransfer["transfer"] == "TcpTransfer") {
      Errorf("new transfer is Tcp, write direct");
      oldDevice.m_sTransfer = reqDevice.m_sTransfer;
      break;
    }
    //新增双网tcp，iec61850采集使用
    if (mapReqTransfer["transfer"] == "DoubleTcpTransfer") {
      Errorf("new transfer is DoubleTcpTransfer, write direct");
      oldDevice.m_sTransfer = reqDevice.m_sTransfer;
      break;
    }
    //新增ieec104冗余组tcp，iec104采集使用
    if (mapReqTransfer["transfer"] == "IEC104Transfer") {
      Errorf("new transfer is IEC104Transfer, write direct");
      oldDevice.m_sTransfer = reqDevice.m_sTransfer;
      break;
    }
    //新请求不是tcp, 也不是Com，认为是异常，直接返回
    if (mapReqTransfer["transfer"] != "ComTransfer") {
      Errorf("req transfer wrong: %s", mapReqTransfer["transfer"].c_str());
      break;
    }
    //新请求为Com
    oldDevice.m_sTransfer =
        String::Replace(oldDevice.m_sTransfer, "/dev/ttyS", "COM");
    String::ToMap(oldDevice.m_sTransfer, mapOldTransfer);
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
    Errorf("old com:%s, req com:%s", mapOldTransfer["com"].c_str(),
           mapReqTransfer["com"].c_str());
    oldDevice.m_sTransfer = reqDevice.m_sTransfer;
    type = Update_group;
    Errorf("new transfer is Com, old is com");
  } while (0);

  //若需要刷组信息，则覆盖组下设备的transfer
  if (type == Update_group) {
    Errorf("update group");
    std::list<S_Device> groupDevices;

    string com = String::Replace(mapReqTransfer["com"], "COM", "/dev/ttyS");
    Errorf("old:%s, com:%s", mapReqTransfer["com"].c_str(), com.c_str());
    GetDeviceListByTransfer(com, groupDevices);
    for (auto &d : groupDevices) {
      d.m_sTransfer = reqDevice.m_sTransfer;
    }
    //???是不是多存了一次数据库？
    updateDevicesToDB(groupDevices);
  }
  return true;
}

/* 更新设备信息：
 * step1: 解析出request内容中的resource id,device_id和attribute
 * step2: 根据resource id寻找到对应的device
 * step3: 读取出device的attribute，将request中的attribute相关字段更新入device
 * step4: 更新数据库
 */
bool CmdbManager::UpdateDevices(const string &req_content, string &err_msg, bool push_resource) {
  Errorf("UpdateDevices");
  CJsonObject reqParser(req_content);
  int array_size = reqParser["devices"].GetArraySize();
  if (array_size == 0) {
    Errorf("UpdateDevices devices len==0");
    return false;
  }
  //解析出每个device的attribute信息
  std::vector<S_Device> vctReqDevice;
  std::vector<string> vctResourceId;
  std::vector<string> vctDeviceId;
  for (int i = 0; i < array_size; i++) {
    // update之前先检查即将使用的COM口是否已经被透传占用
    string transfer;
    reqParser["devices"][i].Get("transfer", transfer);
    if (String::Contain(transfer, "ComTransfer")) {
      map<string, string> mapTransfer;
      String::ToMap(transfer, mapTransfer);
      if (File::IsUsed(mapTransfer["com"])) {
        int xboard_id = Shell::ProcessId("\"xboard.v2 -f\"");
        string res;
        string cmd = "fuser " + mapTransfer["com"];
        Shell::ExecCmdWithResultOriginal(cmd, res);
        if (String::Contain(res, to_string(xboard_id))) {
          Errorf("%s it is xboard use %s", __FUNCTION__,
                 mapTransfer["com"].c_str());
        } else {
          Errorf("%s fail: com %s is been occupied", __FUNCTION__,
                 mapTransfer["com"].c_str());
          err_msg = "修改失败，串口被占用";
          return false;
        }
      }
    }
    //---------------------------------------------
    S_Device device;
    Infof("%s deleted: %d", __FUNCTION__, device.m_iDeleted);
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::RESOURCE_ID,
                                              device.m_sResourceId)) {
      Errorf("UpdateDevices device %d not found resource id", i);
      return false;
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_ID,
                                              device.m_sDeviceId)) {
      Errorf("UpdateDevices device %d not found device id", i);
      return false;
    }
    if (device.m_sDeviceId.size() > 64) {
      err_msg = "设备编码 " + device.m_sDeviceId + " 长度超过了64位";
      return false;
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::DEVICE_TYPE,
                                              device.m_sDeviceType)) {
      device.m_sDeviceType = "";
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::NAME,
                                              device.m_sName)) {
      device.m_sName = "";
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::PROTOCOL,
                                              device.m_sProtocol)) {
      device.m_sProtocol = "";
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::TRANSFER,
                                              device.m_sTransfer)) {
      device.m_sTransfer = "";
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::STATUS_RULE,
                                              device.m_sStatusRule)) {
      device.m_sStatusRule = "";
    }
    if (!reqParser[XwebLabel::DEVICES][i].Get(XwebLabel::LIMIT_INTERVAL,
                                              device.m_iLimitInterval)) {
      device.m_iLimitInterval = 0;
    }
    device.m_iDeleted = 0;
    vctResourceId.push_back(device.m_sResourceId);
    vctDeviceId.push_back(device.m_sDeviceId);
    vctReqDevice.push_back(device);
  }
  if (vctDeviceId.size() > 1) {
    //去重
    auto vctDeviceIdCopy = vctDeviceId;
    sort(vctDeviceIdCopy.begin(), vctDeviceIdCopy.end());
    for (auto it = vctDeviceIdCopy.begin() + 1; it != vctDeviceIdCopy.end();
         it++) {
      if (*it == *(it - 1)) {
        err_msg = "批量设置了重复的设备编码 " + (*it);
        return false;
      }
    }
  }
  //校验
  auto emptyRegex = std::regex("\\s*");
  auto device_idRegex = std::regex("[\u4e00-\u9fa5\\w\\s\\.,\\(\\)#\\$\\*-]+");
  for (const string &device_id : vctDeviceId) {
    if (std::regex_match(device_id, emptyRegex)) {
      err_msg = "设备编码不能为空";
      return false;
    } else if (!std::regex_match(device_id, device_idRegex)) {
      err_msg = "设备编码 " + device_id + " 含有特殊字符";
      return false;
    }
  }

  int res = uniqueCheckInDB(vctReqDevice, "device_id");
  if (res != 0) {
    err_msg = res > 0
                  ? "设备编码 " + vctDeviceId[res - 1] + " 与已存在的设备冲突"
                  : "校验设备编码失败";
    return false;
  }

  //先根据req的resource id列表，寻找到所有的设备列表
  std::list<S_Device> oldDevices;
  GetDeviceListByResourceId(vctResourceId, oldDevices);

  // enum TypeUpdate { Update_none, Update_group };
  // TypeUpdate type = Update_none;
  //再将其中每一个device的attribute值覆盖掉
  for (const S_Device &reqDevice : vctReqDevice) {
    // S_Device reqDevice = vctReqDevice[reqDevIdx];
    // string req_attr = vctReqDevice[reqDevIdx].m_sAttributes;
    for (auto &device : oldDevices) {
      // Attributes字段是设备基本属性的集合
      CJsonObject attrObj(device.m_sAttributes);
      if (reqDevice.m_sResourceId ==
          device.m_sResourceId) {  //找到后，更新以下字段
        if (reqDevice.m_sDeviceId.size() > 0) {
          device.m_sDeviceId = reqDevice.m_sDeviceId;
        }
        if (reqDevice.m_sDeviceType.size() > 0) {
          device.m_sDeviceType = reqDevice.m_sDeviceType;
          attrObj.Set(XwebLabel::DEVICE_TYPE, reqDevice.m_sDeviceType);
        }
        if (reqDevice.m_sTransfer.size() > 0 &&
            reqDevice.m_sTransfer != device.m_sTransfer) {
          UpdateTransfer(reqDevice, device);
          attrObj.Set(XwebLabel::TRANSFER, reqDevice.m_sTransfer);
        }
        if (reqDevice.m_sName.size() > 0) {
          device.m_sName = reqDevice.m_sName;
          attrObj.Set(XwebLabel::NAME, reqDevice.m_sName);
        }
        if (reqDevice.m_sProtocol.size() > 0) {
          device.m_sProtocol = reqDevice.m_sProtocol;
          attrObj.Set(XwebLabel::PROTOCOL, reqDevice.m_sProtocol);
        }
        if (reqDevice.m_sStatusRule.size() > 0) {
          device.m_sStatusRule = reqDevice.m_sStatusRule;
          attrObj.Set(XwebLabel::STATUS_RULE, reqDevice.m_sStatusRule);
        }

        //以下只在Attributes更新
        if (reqDevice.m_iLimitInterval >= 0) {
          attrObj.Set(XwebLabel::LIMIT_INTERVAL, reqDevice.m_iLimitInterval);
        }
        device.m_sAttributes = attrObj.ToString();
      }
    }
  }
  //将新的设备列表更新到数据库中
  //依靠设备编码的唯一性在数据库中解决冲突(PS:这里原本对更新结果没有任何判断2022-10-28
  bool updateFlag = updateDevicesToDB(oldDevices);
  if (!updateFlag) {
    err_msg = "更新设备信息失败，请确保设备编码唯一";
    // err_msg = "更新设备信息失败";
    return false;
  }

  //通知采集模块
  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
  for (int i = 0; i < array_size; i++) {
    dataObj[XwebLabel::RESOURCE_ID].Add(vctReqDevice[i].m_sResourceId);
  }
  notifyToXboard(HTTP_POST, "/update", dataObj.ToString());
  //发布资源
  auto postResourceFunc = [=]() {
    string resourceToken = "";
    GetResourceByDeviceList(oldDevices, resourceToken);
    notifyToXboard(HTTP_POST, "/resource", resourceToken);
  };
  thread postResourceThread(postResourceFunc);
  postResourceThread.detach();

  // POST To xbroker
  auto fn = [=]() {
    string msgToXbroker = "";
    std::lock_guard<std::mutex> lock(m_mt);
    bizmod::ResourceBundle resourceBundle;
    for (auto &device : oldDevices) {
      GetLocalResourceDataByDevice(device, resourceBundle);
    }
    resourceBundle.SerializeToString(&msgToXbroker);
    writeXnorthShm(msgToXbroker);
  };
  if (push_resource) {
    thread t1(fn);
    t1.detach();
  } else {
    Errorf("apply devices");
  }

  malloc_trim(0);
  return true;
}

int checkIOPassthrough() {
  try {
    // IO透传配置文件路径
    std::string io_passthrough_config_path = "/xbrother/app/xtemplate/config_io_passthrough.json";
    std::ifstream config_file(io_passthrough_config_path);
    if (config_file.is_open()) {
      nlohmann::json config_json;
      config_file >> config_json;
      config_file.close();
      
      // 检查enabled字段，如果已启用则阻止开启采集
      if (config_json.contains("enabled")) {
        int enabled = config_json.value("enabled", 0);
        if (enabled == 1) {
          Errorf("IO透传已启用，无法开启采集设备。采集与透传是互斥关系，请先关闭IO透传");
          return false;
        }
      }
    }
  } catch (const std::exception& e) {
    // 解析配置文件失败，记录警告但不阻止采集（向后兼容）
    Infof("检查IO透传状态失败: %s, 跳过IO透传状态检查", e.what());
  }

  return true;
}

// UpdateDevicesStatus
// 启动/停止采集，更改设备状态，根据resource_id列表，找到相关设备，更新状态，再更新到数据库中，over
bool CmdbManager::UpdateDevicesStatus(
    const std::vector<string> &vctReqResourceId, int is_collect, string &err_msg) {
  if (vctReqResourceId.size() == 0) {
    return false;
  }

  std::list<S_Device> devices;
  if (!GetDeviceListByResourceId(vctReqResourceId, devices)) {
    Errorf("UpdateDevicesStatus get none device");
    return false;
  }
  bool ioTransferStat = checkIOPassthrough();
  bool excludeFlag = false;
  std::vector<std::string> board_io_deviceId;
  for (auto &device : devices) {
    if ((is_collect == 1) && (ioTransferStat == false) && 
    ((strncmp(device.m_sProtocol.c_str(), "protocol=rainbowC02glibc", strlen("protocol=rainbowC02glibc")) == 0) || 
    (strncmp(device.m_sProtocol.c_str(), "protocol=rainbowA02", strlen("protocol=rainbowA02")) == 0))) {
      excludeFlag = true;
      board_io_deviceId.push_back(device.m_sResourceId);
      continue;
    }
    device.m_iIsCollect = is_collect;
  }

  if (excludeFlag == true) {
    err_msg = "";
    if (!board_io_deviceId.empty()) {
      try {
        nlohmann::json devInfoJson = nlohmann::json::array();
        for (size_t i = 0; i < board_io_deviceId.size(); i++) {
          devInfoJson.push_back(board_io_deviceId[i]);
        }
        err_msg = devInfoJson.dump();
      } catch (const std::exception& e) {
        // 解析IO占用设备信息处理
        Errorf("IO占用设备信息处理报 %s", e.what());
      }
    }
  }

  bool ec = updateDevicesToDB(devices);
  if (!ec) {
    return false;
  }

  // Post to xboard
  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::RESOURCE_ID);
  for (auto &device : devices) {
    if ((is_collect == 1) && (ioTransferStat == false) && 
    ((strncmp(device.m_sProtocol.c_str(), "protocol=rainbowC02glibc", strlen("protocol=rainbowC02glibc")) == 0) || 
    (strncmp(device.m_sProtocol.c_str(), "protocol=rainbowA02", strlen("protocol=rainbowA02")) == 0))) {
      continue;
    }
    dataObj[XwebLabel::RESOURCE_ID].Add(device.m_sResourceId);
  }
  dataObj.Set(XwebLabel::IS_COLLECT, is_collect);
  if (!dataObj[XwebLabel::RESOURCE_ID].IsEmpty()) {
    notifyToXboard(HTTP_POST, "/status", dataObj.ToString());
  }
  if (excludeFlag == true) {
    return false;
  } else {
    return true;
  }
  
}

// GetDeviceReadSpotList 根据resourceid
// 寻找到device_type，再去加载驱动json文件中的测点信息内容
bool CmdbManager::GetDeviceReadSpotList(const string &resourceId,
                                        string &path) {
  string device_type;
  if (!FindDeviceTypeByResourceId(resourceId, device_type)) {
    Errorf("GetDeviceReadSpotList cannot find device type by resource_id: %s",
           resourceId);
    return false;
  }
  if (!GetDriverSpotsCJsonObject(device_type, path)) {
    Errorf("GetDeviceReadSpotList get spotsjson file by device_type:%s fail",
           device_type);
    return false;
  }

  return true;
}

// GetDeviceSpotsStatus 根据resourceid 寻找到设备测点状态
//向采集模块获取resource_id下的测点状态
bool CmdbManager::GetDeviceSpotsStatus(const string &resourceId,
                                       CJsonObject &spotStatusArray) {
  string uri = "http://" + m_sXboardIp + ":" + std::to_string(m_iXboardPort) +
               "/value?resource_id=" + resourceId +
               "&debug_id=de427434365111e9896a0050563ff0cf";
  auto cli = cinatra::client_factory::instance().new_client();
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli->close(); }};

  auto res_data = cli->get(uri);

  CJsonObject parser((std::string)res_data.resp_body);
  if (parser.IsNull(XwebLabel::DATA) ||
      parser[XwebLabel::DATA].IsNull(XwebLabel::SPOTS)) {
    Errorf("GetDeviceSpotsStatus return value is invalid");

    return false;
  }
  int spotCount = parser[XwebLabel::DATA][XwebLabel::SPOTS].GetArraySize();
  if (spotCount == 0) {
    Errorf("GetDeviceSpotsStatus get value fail");

    return false;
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
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::RESOURCE_ID,
                                                     spot_id);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::STATUS, status);

    CJsonObject obj;
    obj.Set(XwebLabel::TIMESTAMP, time);
    obj.Set(XwebLabel::REAL_VALUE, value);
    obj.Set(XwebLabel::STATUS, status);
    obj.Set(XwebLabel::RESOURCE_ID, spot_id);

    {  //根据0_2_1_600_0，得到stardard id 1_600_0
      //根据0_101_1，获取到的id 1，查找对应测点spot_id 1_1_2
      std::vector<string> vctSpotId = String::Split(spot_id, "_");
      if (vctSpotId.size() < 5) {
        Errorf("GetDeviceSpotsStatus spot id size wrong:%d", vctSpotId.size());

        return false;
      }
      string standard_id =
          vctSpotId[2] + "_" + vctSpotId[3] + "_" + vctSpotId[4];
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
  malloc_trim(0);

  return true;
}

bool CmdbManager::ControlSpotStatus(const string &resourceId,
                                    const string &value, string &errCode,
                                    string &errorMsg) {
  CJsonObject obj;
  obj.Set(XwebLabel::RESOURCE_ID, resourceId);
  obj.Set(XwebLabel::VALUE, value);
  string uri = "http://" + m_sXboardIp + ":" + std::to_string(m_iXboardPort) +
               "/control";
  auto cli = cinatra::client_factory::instance().new_client();
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli->close(); }};
  auto res_data = cli->post(uri, obj.ToString());

  CJsonObject respObj(std::string(res_data.resp_body));

  respObj.Get("error_code", errCode);
  respObj.Get("error_msg", errorMsg);
  Infof("errCode:%s, errorMsg:%s", errCode.c_str(), errorMsg.c_str());

  return true;
}

bool CmdbManager::DeviceConnectionTest(const string &resourceId,
                                       string &respString) {
  string uri = "http://" + m_sXboardIp + ":" + to_string(m_iXboardPort) +
               "/test?resource_id=" + resourceId;
  auto cli = cinatra::client_factory::instance().new_client();
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli->close(); }};
  cinatra::response_data resp = cli->get(uri, 10);

  if (resp.status == 200) {
    if (resp.resp_body.size() != 0) {
      respString = resp.resp_body;

      return true;
    }
    Errorf("DeviceConnectionTest resp size == 0");
  } else {
    Errorf("DeviceConnectionTest resp invalid, status:%d", resp.status);
  }

  return false;
  // httpClient client(m_sXboardIp, m_iXboardPort, 10000);
  // auto req = client.GetRequest();
  // auto resp = client.GET(uri, req);
  // if (respStatus != 200) {
  //   Errorf("DeviceConnectionTest resp invalid, status:%d", respStatus);
  //   return false;
  // }

  // if (resp.body.size() == 0) {
  //   Errorf("DeviceConnectionTest resp size == 0");
  //   return false;
  // }

  // respString = resp.body;
  // return true;
}

// GetLocalResourceByDevice
// 根据提供的设备信息，整理设备和测点的信息，组合成北向需要的格式
bool CmdbManager::GetLocalResourceByDevice(const S_Device &device,
                                           string &result, int deleted) {
  //先取设备
  CJsonObject deviceObj;
  int curTime = Time::GetSystemTimeCount();
  deviceObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
  deviceObj.Set(XwebLabel::DEVICE_ID, device.m_sDeviceId);
  deviceObj.Set(XwebLabel::PARENT_ID, "project_root");
  deviceObj.Set(XwebLabel::VERSION, to_string(curTime));
  if (deleted == -1) {
    deviceObj.Set(XwebLabel::DELETED, device.m_iDeleted);  //设置成固定的值
  } else {
    deviceObj.Set(XwebLabel::DELETED, deleted);
  }

  CJsonObject attrParser(device.m_sAttributes);
  attrParser.AddEmptySubObject("template_page");
  attrParser["template_page"].Set("templateType", "");

  Infof("GetLocalResourceByDevice, m_sDeviceId:", device.m_sDeviceId.c_str());
  std::vector<string> devType =
      String::SplitByIndex(device.m_sDeviceType, ".", 3);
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
  if (!resultObj.ParseFile(spotJsonPath)) {
    Errorf("GetLocalResourceByDevice cannot found %s", spotJsonPath.c_str());
    return false;
  }
  int spot_size = resultObj[XwebLabel::DATA].GetArraySize();
  string version = to_string(curTime);
  // string map_ids;
  string id;
  for (int i = 0; i < spot_size; i++) {
    CJsonObject tmpObj;
    resultObj[XwebLabel::DATA][i].Get(XwebLabel::ID, id);
    tmpObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId + "_" + id);
    tmpObj.Set(XwebLabel::PARENT_ID, device.m_sResourceId);
    tmpObj.Set(XwebLabel::VERSION, version);
    tmpObj.Set(XwebLabel::DELETED, device.m_iDeleted);
    tmpObj.Set(XwebLabel::ATTRIBUTES, resultObj[XwebLabel::DATA][i].ToString());

    result += "\r\n" + tmpObj.ToString();
  }
  return true;
}

bool CmdbManager::GetResourceByDeviceList(const std::list<S_Device> &devices,
                                          string &result) {
  CJsonObject resObj;
  std::string deviceType;
  //全量获取时,设备已按设备类型排序,每种设备类型带固定的测点
  //使用设备类型作为相同类型设备和测点分类
  CJsonObject deviceGroupObj;
  int count = 0;  //设备或测点的数量
  auto it = devices.begin();
  while (it != devices.end()) {
    //读取测点资源
    if (deviceType != it->m_sDeviceType) {
      deviceType = it->m_sDeviceType;
      std::string jsonFilePath;
      if (!GetDriverSpotsCJsonObject(deviceType, jsonFilePath)) {
        Errorf("CmdbManager::GetLocalResource GetJsonFile fail");
        continue;
      }
      CJsonObject spotResourceObj;
      if (!spotResourceObj.ParseFile(jsonFilePath)) {
        Errorf("CmdbManager::GetLocalResource ParseJsonFile fail");
        continue;
      }
      spotResourceObj.Get(XwebLabel::SPOT_COUNT, count);
      deviceGroupObj.Clear();
      deviceGroupObj.Add(XwebLabel::DEVICE_TYPE, deviceType);
      deviceGroupObj.Add(XwebLabel::SPOTS, spotResourceObj[XwebLabel::DATA]);
      deviceGroupObj.Add(XwebLabel::SPOT_COUNT, count);
      count = 0;
      deviceGroupObj.AddEmptySubArray(XwebLabel::DEVICES);
    }
    CJsonObject deviceResourceObj;
    deviceResourceObj.Set(XwebLabel::RESOURCE_ID, it->m_sResourceId);
    deviceResourceObj.Set(XwebLabel::DEVICE_ID, it->m_sDeviceId);
    deviceResourceObj.Set(XwebLabel::PARENT_ID, "project_root");
    deviceResourceObj.Set(XwebLabel::ATTRIBUTES,
                          CJsonObject(it->m_sAttributes));

    deviceGroupObj[XwebLabel::DEVICES].Add(deviceResourceObj);
    ++count;
    ++it;
    if (it == devices.end() || deviceType != it->m_sDeviceType) {
      deviceGroupObj.Add(XwebLabel::DEVICE_COUNT, count);
      //该类设备已经全部结束,添加到结果中
      resObj.Add(deviceGroupObj);
    }
  }
  result = resObj.ToString();
  return true;
}

// GetLocalResourceDataByDevice
// 根据提供的设备信息，整理设备和测点的信息，组合成北向需要的格式Protobuf
bool CmdbManager::GetLocalResourceDataByDevice(const S_Device &device,
                                               bizmod::ResourceBundle &result,
                                               int deleted) {
  bizmod::Resource *pOneResource = nullptr;
  int curTime = Time::GetSystemTimeCount();
  //先取设备
  pOneResource = result.add_resources();
  pOneResource->set_resource_id(device.m_sResourceId);
  pOneResource->set_parent_id("project_root");
  pOneResource->set_version((int64)curTime);
  if (deleted == -1) {
    Infof("%s set_deleted: %d", __FUNCTION__, device.m_iDeleted);
    pOneResource->set_deleted(device.m_iDeleted);
  } else {
    pOneResource->set_deleted(deleted);  //设置成固定的值
  }

  CJsonObject attrParser(device.m_sAttributes);
  attrParser.AddEmptySubObject("template_page");
  attrParser["template_page"].Set("templateType", "");

  std::vector<string> devType =
      String::SplitByIndex(device.m_sDeviceType, ".", 3);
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
  if (!resultObj.ParseFile(spotJsonPath)) {
    Errorf("GetLocalResourceByDevice cannot found %s", spotJsonPath.c_str());
    return false;
  }
  int spot_size = resultObj[XwebLabel::DATA].GetArraySize();
  string map_ids;
  for (int i = 0; i < spot_size; i++) {
    pOneResource = result.add_resources();
    resultObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, map_ids);
    pOneResource->set_resource_id(device.m_sResourceId + "_" + map_ids);
    pOneResource->set_parent_id(device.m_sResourceId);
    pOneResource->set_version((int64)curTime);
    pOneResource->set_deleted(device.m_iDeleted);
    pOneResource->set_attributes(resultObj[XwebLabel::DATA][i].ToString());
  }
  malloc_trim(0);
  return true;
}

// GetLocalResource 提取所有设备信息及相关测点信息，组合成北向需要的格式
//一次性获取全量资源并通过接口返回时占用内存大且耗时,建议使用下面那个函数(22-11-2)
bool CmdbManager::GetLocalResource(string &result, bool isAsync, string token) {
  if (!isAsync) {
    std::list<S_Device> devices;
    if (!GetDeviceList(devices)) {
      Errorf("CmdbManager::GetLocalResource GetDeviceList fail");
      return false;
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
      if (!GetDeviceList(devices)) {
        Errorf("CmdbManager::GetLocalResource GetDeviceList fail");
        return;
      }
      std::lock_guard<std::mutex> lock(m_mt);
      int msgSize = 0;
      for (auto &device : devices) {
        WriteDeviceAndSpot(device, msgSize, token);
      }
      //发送Resource结束标志
      Infof("=====>send EOF, msgSize:%d, token:%s", msgSize, token);
      writeXnorthShm("@EOF" + to_string(msgSize), token);
    };
    thread t1(fn);
    t1.detach();
    result += "\r\n";
  }
  return true;
}

//获取加载的所有设备和测点资源,测点不展开,result为类二维的json字符串
bool CmdbManager::GetLocalResource(string &result) {
  std::list<S_Device> devices;
  if (!GetDeviceList(devices)) {
    Errorf("CmdbManager::GetLocalResource GetDeviceList fail");
    return false;
  }
  int deviceSize = devices.size();
  Infof("GetLocalResource size:%d", deviceSize);
  if (deviceSize < 1) return true;
  /*
  resObj:
  [
    {
      "device_type": "2.5.14.1.1.1.2",
      "spots": [{},{}],
      "spot_count": 2,
      "devices": [{}],
      "device_count": 1
    },
    {
      "device_type": "2.5.14.1.1.1.3",
      "spots": [{},{}],
      "spot_count": 2,
      "devices": [{},{}],
      "device_count": 2
    },
  ],
  */
  return GetResourceByDeviceList(devices, result);
}

bool CmdbManager::GetDeviceCount(int &n) {
  try {
    Session session(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (session.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("GetDeviceList cmdb session connect timeout");
      return false;
    }
    session.setConnectionTimeout(5);
    if (!session.isConnected()) {
      Errorf("GetDeviceList session cannot connect");
      return false;
    }

    std::vector<int> totals;
    session << "SELECT count(*) FROM devices WHERE deleted = 0", into(totals),
        now;
    n = totals[0];
  } catch (const std::exception &e) {
    Errorf("CmdbManager::GetDeviceList %s", e.what());
    return false;
  }

  return true;
}

//获取指定测点状态
bool CmdbManager::GetSpotStatus(const string &resourceId,
                                const string &contentBody,
                                CJsonObject &spotStatusArray) {
  auto cli = cinatra::client_factory::instance().new_client();
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli->close(); }};

  string uri =
      "http://" + m_sXboardIp + ":" + std::to_string(m_iXboardPort) + "/value";
  auto res_data = cli->post(uri, contentBody);

  CJsonObject parser((std::string)res_data.resp_body);
  int spotCount = parser[XwebLabel::DATA][XwebLabel::SPOTS].GetArraySize();
  if (spotCount == 0) {
    Errorf("get value fail spotCount = 0");
    // return false;
  }

  for (int i = 0; i < spotCount; i++) {
    uint64 time;
    string value;
    string spot_id;
    int status;
    uint64 data_time;
    int quality;
    uint64 substitute_time;
    std::string substitute_value;
    uint64 reason;

    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::TIME, time);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::VALUE, value);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::RESOURCE_ID,
                                                     spot_id);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get(XwebLabel::STATUS, status);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get("time_ms", data_time);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get("quality", quality);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get("substitute_time", substitute_time);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get("substitute_value", substitute_value);
    parser[XwebLabel::DATA][XwebLabel::SPOTS][i].Get("reason", reason);
    CJsonObject obj;
    obj.Set(XwebLabel::TIMESTAMP, time);
    obj.Set(XwebLabel::REAL_VALUE, value);
    obj.Set(XwebLabel::STATUS, status);
    obj.Set(XwebLabel::RESOURCE_ID, spot_id);
    obj.Set("time_ms", data_time);
    obj.Set("quality", quality);
    obj.Set("substitute_time", substitute_time);
    obj.Set("substitute_value", substitute_value);
    obj.Set("reason", reason);

    string value_type;
    //根据0_101_1，获取到的id 1，查找对应测点spot_id 1_1_2
    std::vector<string> vctSpotId = String::Split(spot_id, "_");
    if (vctSpotId.size() != 3) {
      Errorf("spot id size wrong:%d", vctSpotId.size());

      return false;
    }
    //计算spot id的最后一位数字
    // int id = String::DecStringToInt(vctSpotId[2]);
    spotStatusArray.Add(obj);
  }
  malloc_trim(0);

  return true;
}

bool CmdbManager::RefreshXnorth() {
  Debugf("start RefreshXnorth");
  auto toNorth = [&]() {
    std::list<S_Device> devices;
    GetDeviceList(devices);

    // POST To xbroker
    string msgToXbroker;
    // int device_cnt = devices.size();
    for (auto &device : devices) {
      string tmp;
      GetLocalResourceByDevice(device, tmp);
      msgToXbroker += tmp;
    }
    writeXnorthShm(msgToXbroker);
  };
  thread t(toNorth);
  t.detach();
  return true;
}
