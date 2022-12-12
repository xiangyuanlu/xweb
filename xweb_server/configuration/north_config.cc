#include <fstream>
#include <nlohmann/json.hpp>

#include "default_config.h"
#include "server_config.h"
using namespace handy;
void northConfigHandler(const handy::HttpConnPtr& con) {
  nlohmann::json respJS;
  std::string file = "/xbrother/app/xweb/config/global/north_page.json";

  if (File::Exist(file)) {
    std::ifstream ism(file);
    try {
      ism >> respJS;
    } catch (const std::exception& e) {
      Errorf("Parse file %s failed,error : %s", file.c_str(), e.what());
    }
  } else {
    //默认json
    try {
      respJS = nlohmann::json::parse(northPageDefault);
    } catch (const std::exception& e) {
      Errorf("Parse default json str northPageDefault failed,error : %s",
             e.what());
    }
  }
  con.getResponse().body = Slice(respJS.dump());
}

//导入北向插件包
void northConfigImportHandler(const handy::HttpConnPtr& con) {
  /*
      tar包：xxx.tar
      |-- alp-driver.json schema样式和议详细信息等
      |-- libxxx_driver.so 驱动脚本
      |-- xxx.json与其他文件：移动到north/xxx/文件夹中
  */

  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();
  CJsonObject respObj;
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

//删除北向插件包
void northConfigDeleteHandler(const handy::HttpConnPtr& con) {
  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();
  CJsonObject respObj;
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}