#ifndef XWEB_SYSCONFIG_H
#define XWEB_SYSCONFIG_H

#include "utils.h"

/*------------------------------------system
 * configuration------------------------------------*/
void snHandler(const HttpConnPtr &con);
void licenseUploadHandler(const HttpConnPtr &con);
void loginHandler(const HttpConnPtr &con);
void logoutHandler(const HttpConnPtr &con);
void changePasswordHandler(const HttpConnPtr &con);

void whiteListHandler(const HttpConnPtr &con);

void sysVersionInfoHandler(const HttpConnPtr &con);

void recvUpgradeFileHandler(const HttpConnPtr &con);
void upgradeHandler(const HttpConnPtr &con);

void backupExportHandler(const HttpConnPtr &con);
void backupImportHandler(const HttpConnPtr &con);

void sysRebootHandler(const HttpConnPtr &con);

void getSysTimeHandler(const HttpConnPtr &con);
void setSysTimeHandler(const HttpConnPtr &con);
void syncSysTimeHandler(const HttpConnPtr &con);

void getNetworkInfoHandler(const HttpConnPtr &con);
void setNetworkInfoHandler(const HttpConnPtr &con);

void getHardwareConfigHandler(const HttpConnPtr &con);
void setHardwareConfigHandler(const HttpConnPtr &con);

void getComlistHandler(const HttpConnPtr &con);
void comMsgHandler(const HttpConnPtr &con);

void getOperateRecord(const HttpConnPtr &con);

void itemsHandler(const HttpConnPtr &con);
void versionHandler(const HttpConnPtr &con);

void systemInformationHandler(const HttpConnPtr &con);
void systemTimeSyncHandler(const HttpConnPtr &con);

void passThroughHandler(const HttpConnPtr &con);

/*------------------------------------device
 * configuration------------------------------------*/
void defaultDeviceIDHandler(
    const HttpConnPtr &con);  //获取即将新增设备的默认设备编码
void newDeviceHandler(const HttpConnPtr &con);
void deleteDeviceHandler(const HttpConnPtr &con);
void updateDeviceHandler(const HttpConnPtr &con);
void getDeviceListHandler(const HttpConnPtr &con);
void getDeviceListFromXboardHandler(const HttpConnPtr &con);

void getDeviceInfoHandler(const HttpConnPtr &con);  //获取设备信息

void getDevicesStatusHandler(const HttpConnPtr &con);  //获取设备当前状态
void updateDevicesStatusHandler(const HttpConnPtr &con);  //更新设备状态

void getDeviceListFromXboardHandler(const HttpConnPtr &con);
void getDeviceInfoFromXboardHandler(const HttpConnPtr &con);  //获取设备信息

void deviceDebugHandler(const HttpConnPtr &con);
///////spot
void getDeviceSpotListInfoHandler(const HttpConnPtr &con);  //获取设备测点信息
void getDeviceSpotListStatusHandler(const HttpConnPtr &con);  //获取设备测点状态
void getDeviceSpotStatusHandler(const HttpConnPtr &con);  //获取指定测点状态
void getSpotStatusValuesHandler(
    const HttpConnPtr &con);  //获取指定测点状态 guanty

void spotCtrlHandler(const HttpConnPtr &con);
void deviceConnectionTestHandler(const HttpConnPtr &con);
void getLocalResourcesHandler(const HttpConnPtr &con);
//获取cmdb中所有设备和测点信息
//本质上和上面这个接口作用相同,结果是未展开的,效率更高
void getCMDBResourcesHandler(const HttpConnPtr &con);
void xnorthRefreshHandler(const HttpConnPtr &con);
void deviceCountHandler(const HttpConnPtr &con);
void spotCountHandler(const HttpConnPtr &con);

/*------------------------------------driver
 * configuration------------------------------------*/
void driverQueryHandler(const HttpConnPtr &con);
void driverImportHandler(const HttpConnPtr &con);

void driverInfoHandler(const HttpConnPtr &con);
void groupHandler(const HttpConnPtr &con);
void driverDeleteHandler(const HttpConnPtr &con);

//协议文件描述管理
void protocolListHandler(const HttpConnPtr &con);    //获取协议列表
void protocolImportHandler(const HttpConnPtr &con);  //导入协议描述文件
void protocolDeleteHandler(const HttpConnPtr &con);  //删除协议描述文件

//采集组件管理
void pluginListHandler(const HttpConnPtr &con);    //获取采集组件列表
void pluginImportHandler(const HttpConnPtr &con);  //导入采集组件
void pluginDeleteHandler(const HttpConnPtr &con);  //删除拓展代理

void loginsso(const HttpConnPtr &con);
void CountHostNetcardConnection(const HttpConnPtr &con);
void CountMeterVolume(const HttpConnPtr &con);
void CountResource(const HttpConnPtr &con);
void NodeResource(const HttpConnPtr &con);
void PoolStatistics(const HttpConnPtr &con);
void InstanceStatistics(const HttpConnPtr &con);
void TopSample(const HttpConnPtr &con);

void passThroughGetHandler(const HttpConnPtr &con);
void passThroughPostHandler(const HttpConnPtr &con);

void comlistGetHandler(const HttpConnPtr &con);
//-------------xweb新前端-------------------------//
std::string mapStrToJsonStr(const std::string &mapStr);
std::string jsonStrToMapStr(const std::string &mapStr);

void newWebGetDeviceList(const HttpConnPtr &con);
void newWebUpdateDevice(const HttpConnPtr &con);
void newWebDeleteDevice(const HttpConnPtr &con);
void newWebGetDevice(const HttpConnPtr &con, std::string res_id);
void newWebDeviceEnable(const HttpConnPtr &con, std::string res_id);
void newWebDeviceDisable(const HttpConnPtr &con, std::string res_id);

void newWebBatchCreateDevice(const HttpConnPtr &con);
void newWebBatchUpdateDevice(const HttpConnPtr &con);
void newWebBatchDeleteDevice(const HttpConnPtr &con);
void newWebBatchDeviceEnable(const HttpConnPtr &con);
void newWebBatchDeviceDisable(const HttpConnPtr &con);
void newWebDeviceTest(const HttpConnPtr &con, std::string res_id);
void newWebDeviceWatch(const HttpConnPtr &con, std::string res_id);
void newWebDeviceProfile(const HttpConnPtr &con, std::string res_id);
/*------------------------------------north
 * configuration------------------------------------*/
void northConfigHandler(const HttpConnPtr &con);
void northConfigImportHandler(const HttpConnPtr &con);
void northConfigDeleteHandler(const HttpConnPtr &con);
#endif
