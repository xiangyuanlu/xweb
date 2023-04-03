#ifndef XWEB_CMDB_H
#define XWEB_CMDB_H

// #include "lib/http_client/http_client.h"
#include "oplog/oplog.h"
#include "proto/bizmod.v1/resource.pb.h"
#include "proto/bizmod.v1/xbt_resource.pb.h"
#include "template/loadManage.h"
#include "utils.h"
#include "xshm.h"

using namespace std;
typedef struct DeviceSpot {
  int id;
  string resource_id;
  string name;
  string map_ids;
  string spot_type;
  string ci_type;
  string value_type;
  string unit;
} S_DeviceSpot;

typedef struct ID {
  int id;
  string resource_id;
} S_ID;

typedef struct Device {
  int m_iId;
  string m_sName;
  string m_sResourceId;
  string m_sDeviceId;  //设备编码，设备唯一，为了对外提供可更改的唯一key
  string m_sDeviceType;
  int m_iIsCollect;  // 0-stop, 1-start
  string m_sProtocol;
  string m_sTransfer;
  string m_sAttributes;
  int m_iVersion;
  int m_iDeleted;
  int m_iLimitInterval;
  int m_iReadSpotCnt;

  //以下不保存到数据库
  int m_nTimeStamp;
  string m_sRealValue;
  string m_sStatusRule;
} S_Device;

typedef struct Driver {
  string m_sDeviceType;
  string m_sDeviceInfo;
  string m_sProtocol;
  int m_iUpTime;
  string m_sFileName;
  int m_iStatus;
  int m_iReadSpotCnt;
  string m_sAttributes;
  int m_iDeleted;
} S_Driver;

typedef struct DriverSpot {
  string m_sDeviceType;
  string m_sSpotId;
  string m_sExtern;
  int m_iUpdatedAt;
  int m_iDeleted;
} S_DriverSpot;

typedef struct Page {
  int number;  //页码
  int size;    //单页大小
  int total;
} S_Page;
typedef struct Proto {
  string m_sName;
  string m_sDesc;
  string m_sAgent;
  string m_sVersion;
  int m_iUpdatedAt;
  int m_iBuiltin;
} S_Proto;

class CmdbManager {
 public:
  CmdbManager(const CmdbManager &) = delete;

  CmdbManager &operator=(const CmdbManager &) = delete;

  static CmdbManager *Instance() {
    if (m_pCmdb != nullptr) {
      return m_pCmdb;
    }
    m_pCmdb = new CmdbManager();
    return m_pCmdb;
  }

  bool InitDb(const string &dbFile);

  bool SetXboardAddr(const string &param);

  bool SetXnorthAddr(const string &param);

  bool SetXbrokerAddr(const string &param);

  void SetCmdbDir(const string &dir);

  string GetCmdbJsonDriverPath(const string &device_type);

  /*------------------------------------设备相关--------------------------------------------*/
  //获取一批默认设备编码，在新建设备时使用
  bool GetDefaultDeviceID(int size, std::list<std::string> &device_ids);

  bool NewDevices(const string &req_content, CJsonObject &device_array,
                  string &err_msg);

  bool DeleteDevices(const std::vector<string> &vctDeviceId);

  bool UpdateDevices(const string &req_content, string &err_msg);

  bool UpdateDevicesStatus(const std::vector<string> &vctResourceId,
                           int is_collect);

  bool UpdateTransfer(const S_Device &reqDevice, S_Device &oldDevice);
  /*设备列表*/
  bool GetDeviceByResourceId(const string &resourceId, S_Device &device);
  bool GetDeviceListByResourceId(const std::vector<string> &vctResourceId,
                                 std::list<S_Device> &devices);

  bool GetDeviceListByDeviceType(const string &deviceType,
                                 std::list<S_Device> &devices);

  bool GetDeviceListByTransfer(const string &transfer,
                               std::list<S_Device> &devices);

  bool GetDeviceListByPage(S_Page &page, std::list<S_Device> &devices);

  bool GetDeviceList(std::list<S_Device> &devices);

  bool GetDeviceCount(int &n);

  bool DeviceConnectionTest(const string &resourceId, string &dataString);

  bool GetLocalResourceByDevice(const S_Device &device, string &result,
                                int deleted = -1);
  bool GetResourceByDeviceList(const std::list<S_Device> &devices,
                               string &result);

  bool GetLocalResourceDataByDevice(const S_Device &device,
                                    bizmod::ResourceBundle &result,
                                    int deleted = -1);

  bool GetLocalResource(string &result, bool isAsync, string token = "");

  bool GetLocalResource(string &result);

  bool GetReadSpotCntByDeviceTypeFromDriverTable(
      std::map<string, int> &readSpotCnts);

  bool RefreshXnorth();

  bool WriteDeviceAndSpot(const S_Device &device, int &msgsize,
                          std::string token = "");

  /*测点相关*/
  bool GetDeviceReadSpotList(const string &resourceId, string &path);

  bool GetDeviceSpotsStatus(const string &resourceId,
                            CJsonObject &spotStatusArray);

  bool ControlSpotStatus(const string &resourceId, const string &value,
                         string &errCode, string &errorMsg);

  bool FindDeviceTypeByResourceId(const string &resource_id,
                                  string &device_type);

  /*------------------------------------驱动相关--------------------------------------------*/
  bool UpdateDriversToDb(std::list<S_Driver> &drivers);

  bool GetDrivers(const string &query, S_Page &page,
                  std::list<S_Driver> &drivers);

  bool GetDrivers(std::list<S_Driver> &drivers);

  bool GetDriversByDeviceType(string &deviceType, std::list<S_Driver> &drivers);

  bool RemoveDriver(string &deviceType);

  /*------------------------------------驱动测点相关----------------------------------------*/
  bool UpdateDriverSpotsToJsonFile(const string &deviceType,
                                   int &readSpotCount);
  bool UpdateDriverSpotsToJsonFile(const string &deviceType,
                                   shared_ptr<xbrother::templateManage> x,
                                   int &readSpotCount);

  bool GetDriverSpotsCJsonObject(const string &deviceType, string &path);

  //获取指定测点状态 guanty
  bool GetSpotStatus(const string &resourceId, const string &contentBody,
                     CJsonObject &spotStatusArray);

  bool GetSpotValueType(const string &deviceType, const string &standardId,
                        string &valueType);

  //协议描述文件管理

  void UpgradeProtocolFiles(const string &protocolFileDir,
                            const string &configUIFilePath);

  bool InitProtocolsJsonFile(const string &protoDir,
                             const string &protoFileName);

  bool DelProtocolsJsonFile(const string &protoFileName,
                            const string &protoName);

  //采集插件管理
  bool DelAgentsJsonFile(const string &agentsFileName, const string &agentName,
                         string &delName);

  bool RemovePluginFile(const string &pluginFilePath, const string &delName);

  bool DealConfigUiJson(const string &tmpConfigUiFileName,
                        const string &dstConfigUiFileName,
                        const string &dealName);

 public:
  //获取IP+Port
  std::string GetXboardIP();

 private:
  /*------------------------------------设备相关--------------------------------------------*/
  int uniqueCheckInDB(const std::vector<std::string> &values,
                      const std::string &field,
                      const std::string &table = "devices");
  int uniqueCheckInDB(const std::vector<S_Device> &devices,
                      const std::string &field,
                      const std::string &table = "devices");
  //检查device_id并申请数据库空间,错误时返回index
  int askDevicesWithDeviceID(const std::vector<std::string> &device_ids,
                             std::list<S_Device> &devices);

  // bool newID(int n, std::list<S_ID> &idPairs);

  // bool askForDbIdList(int reqDeviceCnt, std::list<int> &ids);

  // bool askForDbDeviceList(int reqDeviceCnt, std::list<S_Device> &devices);

  bool updateDevicesToDB(std::list<S_Device> &rs);

  bool deleteDevicesInDB(std::list<S_Device> &devices);

  bool getValueType(const string &resource_id, int id, string &value_type);

  bool getDeviceIsCollect(const string &resource_id, int &is_collect);

  /*------------------------------------驱动相关--------------------------------------------*/
  bool initDB();

  bool initDrivers();

  //通知采集进程
  void notifyToXboard(HTTP_METHOD method, const string &uri,
                      const string &data);

  // void notifyToXbroker(HTTP_METHOD method, const string &uri,
  //                      const string &data);

  // void notifyToXnorth(HTTP_METHOD method, const string &uri,
  //                     const string &data);

  void initXnorthShm();

  void writeXnorthShm(const string &data, string token = "");

 private:
  bool rebuildProtocolJson(CJsonObject &protoFileObj,
                           CJsonObject &configParamsObj, CJsonObject &result);
  bool rebuildProtocolJson(CJsonObject &protoFileObj, CJsonObject &result);

  bool checkUpgrade();

  void sortSpotByMappId(CJsonObject &array, CJsonObject &newArray);

 private:
  CmdbManager();

  ~CmdbManager();

  static CmdbManager *m_pCmdb;
  string m_dbFile;
  string m_sCmdbDir;
  string m_sDriverJsonDir;

  string m_sXboardIp;
  unsigned int m_iXboardPort;

  string m_sXbrokerIp;
  unsigned int m_iXbrokerPort;

  string m_sXnorthIp;
  unsigned int m_iXnorthPort;

  IShm *m_pShm;
  string m_sShmNameXnorth;
  std::mutex m_mt;
};

#endif
