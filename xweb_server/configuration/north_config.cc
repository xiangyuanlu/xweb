#include <fstream>
#include <nlohmann/json.hpp>

#include "default_config.h"
#include "server_config.h"
using namespace handy;
void northConfigHandler(const HttpConnPtr& con) {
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
  con.getResponse().body = Slice(respJS.dump(4));
}