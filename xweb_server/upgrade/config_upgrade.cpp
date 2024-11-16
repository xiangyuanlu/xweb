#include "config_upgrade.h"

#include <unistd.h>

#include "common/CJsonObject.h"
#include "configuration/default_config.h"

using namespace std;

namespace xbrother {
namespace upgrade {
string device_id_schema = R"(
{
    "pattern": "^[\u4e00-\u9fa5\\w\\s\\.,\\(\\)#\\$\\*-]+$",
    "type": "string",
    "title": "设备编码",
    "default": "",
    "err:pattern": "不能含有特殊字符",
    "err:options": {
        "required": "不能为空"
    }
}
)";

//如果没有device_id，添加device_id
void SchemaUpgrade(const std::string& filePath) {
  auto pos = filePath.find_last_of("/");
  std::string path = filePath.substr(0, pos + 1);
  std::string file = filePath.substr(pos + 1);
  std::string newSchema = path + "schema_new.json";
  if (access(newSchema.c_str(), F_OK) == 0) {
    std::string strCmd = "mv " + newSchema + " " + filePath;
    putenv("LD_LIBRARY_PATH=/lib");
    std::system(strCmd.c_str());
    putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
  }

  CJsonObject schemaJson;
  if (!schemaJson.ParseFile(filePath)) schemaJson.Parse(schemaDefault);
  CJsonObject& baseInfoSchema = schemaJson["base_info_schema"]["schema"];
  CJsonObject& baseInfoRequired = baseInfoSchema["required"];
  for (int i = 0, n = baseInfoRequired.GetArraySize(); i < n; i++) {
    string requiredName;
    if (baseInfoRequired.Get(i, requiredName) && requiredName == "device_id")
      return;
  }
  baseInfoRequired.Add("device_id");
  CJsonObject deviceIdSchema(device_id_schema);
  baseInfoSchema["properties"].Add("device_id", deviceIdSchema);
  schemaJson.SaveFile(filePath);
}

}  // namespace upgrade
}  // namespace xbrother