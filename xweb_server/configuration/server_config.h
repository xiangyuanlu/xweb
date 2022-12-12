#ifndef XWEB_SYSCONFIG_H
#define XWEB_SYSCONFIG_H

#include "utils.h"

/*------------------------------------system
 * configuration------------------------------------*/
void snHandler(const handy::HttpConnPtr &con);
void licenseUploadHandler(const handy::HttpConnPtr &con);
void loginHandler(const handy::HttpConnPtr &con);
void logoutHandler(const handy::HttpConnPtr &con);
void changePasswordHandler(const handy::HttpConnPtr &con);

void whiteListHandler(const handy::HttpConnPtr &con);

void sysVersionInfoHandler(const handy::HttpConnPtr &con);

void recvUpgradeFileHandler(const handy::HttpConnPtr &con);
void upgradeHandler(const handy::HttpConnPtr &con);

void backupExportHandler(const handy::HttpConnPtr &con);
void backupImportHandler(const handy::HttpConnPtr &con);

void sysRebootHandler(const handy::HttpConnPtr &con);

void getSysTimeHandler(const handy::HttpConnPtr &con);
void setSysTimeHandler(const handy::HttpConnPtr &con);
void syncSysTimeHandler(const handy::HttpConnPtr &con);

void getNetworkInfoHandler(const handy::HttpConnPtr &con);
void setNetworkInfoHandler(const handy::HttpConnPtr &con);

void getHardwareConfigHandler(const handy::HttpConnPtr &con);
void setHardwareConfigHandler(const handy::HttpConnPtr &con);

void getComlistHandler(const handy::HttpConnPtr &con);
void comMsgHandler(const handy::HttpConnPtr &con);

void getOperateRecord(const handy::HttpConnPtr &con);

void itemsHandler(const handy::HttpConnPtr &con);
void versionHandler(const handy::HttpConnPtr &con);

void systemInformationHandler(const handy::HttpConnPtr &con);
void systemTimeSyncHandler(const handy::HttpConnPtr &con);

void passThroughHandler(const handy::HttpConnPtr &con);

/*------------------------------------device
 * configuration------------------------------------*/
void defaultDeviceIDHandler(
    const handy::HttpConnPtr &con);  //获取即将新增设备的默认设备编码
void newDeviceHandler(const handy::HttpConnPtr &con);
void deleteDeviceHandler(const handy::HttpConnPtr &con);
void updateDeviceHandler(const handy::HttpConnPtr &con);
void getDeviceListHandler(const handy::HttpConnPtr &con);
void getDeviceListFromXboardHandler(const handy::HttpConnPtr &con);

void getDeviceInfoHandler(const handy::HttpConnPtr &con);  //获取设备信息

void getDevicesStatusHandler(const handy::HttpConnPtr &con);  //获取设备当前状态
void updateDevicesStatusHandler(const handy::HttpConnPtr &con);  //更新设备状态

void getDeviceListFromXboardHandler(const handy::HttpConnPtr &con);
void getDeviceInfoFromXboardHandler(const handy::HttpConnPtr &con);  //获取设备信息

void deviceDebugHandler(const handy::HttpConnPtr &con);
///////spot
void getDeviceSpotListInfoHandler(const handy::HttpConnPtr &con);  //获取设备测点信息
void getDeviceSpotListStatusHandler(const handy::HttpConnPtr &con);  //获取设备测点状态
void getDeviceSpotStatusHandler(const handy::HttpConnPtr &con);  //获取指定测点状态
void getSpotStatusValuesHandler(
    const handy::HttpConnPtr &con);  //获取指定测点状态 guanty

void spotCtrlHandler(const handy::HttpConnPtr &con);
void deviceConnectionTestHandler(const handy::HttpConnPtr &con);
void getLocalResourcesHandler(const handy::HttpConnPtr &con);
//获取cmdb中所有设备和测点信息
//本质上和上面这个接口作用相同,结果是未展开的,效率更高
void getCMDBResourcesHandler(const handy::HttpConnPtr &con);
void xnorthRefreshHandler(const handy::HttpConnPtr &con);
void deviceCountHandler(const handy::HttpConnPtr &con);
void spotCountHandler(const handy::HttpConnPtr &con);

/*------------------------------------driver
 * configuration------------------------------------*/
void driverQueryHandler(const handy::HttpConnPtr &con);
void driverImportHandler(const handy::HttpConnPtr &con);

void driverInfoHandler(const handy::HttpConnPtr &con);
void groupHandler(const handy::HttpConnPtr &con);
void driverDeleteHandler(const handy::HttpConnPtr &con);

//协议文件描述管理
void protocolListHandler(const handy::HttpConnPtr &con);    //获取协议列表
void protocolImportHandler(const handy::HttpConnPtr &con);  //导入协议描述文件
void protocolDeleteHandler(const handy::HttpConnPtr &con);  //删除协议描述文件

//采集组件管理
void pluginListHandler(const handy::HttpConnPtr &con);    //获取采集组件列表
void pluginImportHandler(const handy::HttpConnPtr &con);  //导入采集组件
void pluginDeleteHandler(const handy::HttpConnPtr &con);  //删除拓展代理

void loginsso(const handy::HttpConnPtr &con);
void CountHostNetcardConnection(const handy::HttpConnPtr &con);
void CountMeterVolume(const handy::HttpConnPtr &con);
void CountResource(const handy::HttpConnPtr &con);
void NodeResource(const handy::HttpConnPtr &con);
void PoolStatistics(const handy::HttpConnPtr &con);
void InstanceStatistics(const handy::HttpConnPtr &con);
void TopSample(const handy::HttpConnPtr &con);

void passThroughGetHandler(const handy::HttpConnPtr &con);
void passThroughPostHandler(const handy::HttpConnPtr &con);

void comlistGetHandler(const handy::HttpConnPtr &con);
//-------------xweb新前端-------------------------//
std::string mapStrToJsonStr(const std::string &mapStr);
std::string jsonStrToMapStr(const std::string &mapStr);

void newWebGetDeviceList(const handy::HttpConnPtr &con);
void newWebUpdateDevice(const handy::HttpConnPtr &con);
void newWebDeleteDevice(const handy::HttpConnPtr &con);
void newWebGetDevice(const handy::HttpConnPtr &con, std::string res_id);
void newWebDeviceEnable(const handy::HttpConnPtr &con, std::string res_id);
void newWebDeviceDisable(const handy::HttpConnPtr &con, std::string res_id);

void newWebBatchCreateDevice(const handy::HttpConnPtr &con);
void newWebBatchUpdateDevice(const handy::HttpConnPtr &con);
void newWebBatchDeleteDevice(const handy::HttpConnPtr &con);
void newWebBatchDeviceEnable(const handy::HttpConnPtr &con);
void newWebBatchDeviceDisable(const handy::HttpConnPtr &con);
void newWebDeviceTest(const handy::HttpConnPtr &con, std::string res_id);
void newWebDeviceWatch(const handy::HttpConnPtr &con, std::string res_id);
void newWebDeviceProfile(const handy::HttpConnPtr &con, std::string res_id);
/*------------------------------------north
 * configuration------------------------------------*/
void northConfigHandler(const handy::HttpConnPtr &con);
void northConfigImportHandler(const handy::HttpConnPtr &con);
void northConfigDeleteHandler(const handy::HttpConnPtr &con);
#endif
