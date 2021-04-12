#ifndef XWEB_UTIL_H
#define XWEB_UTIL_H
#include <stdio.h>
#include <iostream>
#include <thread>

#include <vector>
#include <list>
#include <mutex>
#include <unordered_map>
#include <map>
//#include <memory>

#include "handy/handy.h"
#include "common/log.h"
#include "common/string.h"
#include "common/shell.h"
#include "common/time.h"
#include "common/system.h"
#include "common/CJsonObject.h"
#include "common/json_config.h"
#include "common/algorithm.h"
#include "common/multipart_parser.h"

using namespace handy;
//using namespace xbrother;
using namespace std;

#define MAX_COM_RECV_LEN 100

enum CMDB_DELETED {
    DELETED_NO = 0,
    DELETED_YES
};

enum COLLECT_STATUS {
    COLLECT_STOPPED = 0,
    COLLECT_COLLECTING = 1,
};

enum HTTP_METHOD {
    HTTP_GET,
    HTTP_POST,
    HTTP_DELETE,
    HTTP_PUT
};

enum E_DRIVER_DELETE {
    DRIVER_NOT_DELETE,
    DRIVER_DELETE
};

enum HTTPStatus {
    HTTP_CONTINUE                        = 100,
    HTTP_SWITCHING_PROTOCOLS             = 101,
    HTTP_PROCESSING                      = 102,
    HTTP_OK                              = 200,
    HTTP_CREATED                         = 201,
    HTTP_ACCEPTED                        = 202,
    HTTP_NONAUTHORITATIVE                = 203,
    HTTP_NO_CONTENT                      = 204,
    HTTP_RESET_CONTENT                   = 205,
    HTTP_PARTIAL_CONTENT                 = 206,
    HTTP_MULTI_STATUS                    = 207,
    HTTP_ALREADY_REPORTED                = 208,
    HTTP_IM_USED                         = 226,
    HTTP_MULTIPLE_CHOICES                = 300,
    HTTP_MOVED_PERMANENTLY               = 301,
    HTTP_FOUND                           = 302,
    HTTP_SEE_OTHER                       = 303,
    HTTP_NOT_MODIFIED                    = 304,
    HTTP_USE_PROXY                       = 305,
    HTTP_USEPROXY                        = 305,
    // UNUSED: 306
    HTTP_TEMPORARY_REDIRECT              = 307,
    HTTP_PERMANENT_REDIRECT              = 308,
    HTTP_BAD_REQUEST                     = 400,
    HTTP_UNAUTHORIZED                    = 401,
    HTTP_PAYMENT_REQUIRED                = 402,
    HTTP_FORBIDDEN                       = 403,
    HTTP_NOT_FOUND                       = 404,
    HTTP_METHOD_NOT_ALLOWED              = 405,
    HTTP_NOT_ACCEPTABLE                  = 406,
    HTTP_PROXY_AUTHENTICATION_REQUIRED   = 407,
    HTTP_REQUEST_TIMEOUT                 = 408,
    HTTP_CONFLICT                        = 409,
    HTTP_GONE                            = 410,
    HTTP_LENGTH_REQUIRED                 = 411,
    HTTP_PRECONDITION_FAILED             = 412,
    HTTP_REQUEST_ENTITY_TOO_LARGE        = 413,
    HTTP_REQUESTENTITYTOOLARGE           = 413,
    HTTP_REQUEST_URI_TOO_LONG            = 414,
    HTTP_REQUESTURITOOLONG               = 414,
    HTTP_UNSUPPORTED_MEDIA_TYPE          = 415,
    HTTP_UNSUPPORTEDMEDIATYPE            = 415,
    HTTP_REQUESTED_RANGE_NOT_SATISFIABLE = 416,
    HTTP_EXPECTATION_FAILED              = 417,
    HTTP_IM_A_TEAPOT                     = 418,
    HTTP_ENCHANCE_YOUR_CALM              = 420,
    HTTP_MISDIRECTED_REQUEST             = 421,
    HTTP_UNPROCESSABLE_ENTITY            = 422,
    HTTP_LOCKED                          = 423,
    HTTP_FAILED_DEPENDENCY               = 424,
    HTTP_UPGRADE_REQUIRED                = 426,
    HTTP_PRECONDITION_REQUIRED           = 428,
    HTTP_TOO_MANY_REQUESTS               = 429,
    HTTP_REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
    HTTP_UNAVAILABLE_FOR_LEGAL_REASONS   = 451,
    HTTP_INTERNAL_SERVER_ERROR           = 500,
    HTTP_NOT_IMPLEMENTED                 = 501,
    HTTP_BAD_GATEWAY                     = 502,
    HTTP_SERVICE_UNAVAILABLE             = 503,
    HTTP_GATEWAY_TIMEOUT                 = 504,
    HTTP_VERSION_NOT_SUPPORTED           = 505,
    HTTP_VARIANT_ALSO_NEGOTIATES         = 506,
    HTTP_INSUFFICIENT_STORAGE            = 507,
    HTTP_LOOP_DETECTED                   = 508,
    HTTP_NOT_EXTENDED                    = 510,
    HTTP_NETWORK_AUTHENTICATION_REQUIRED = 511
};

struct S_UpgradeLog {
    string time;
    string from_version;
    string to_version;
};

struct S_NtpInfo {
    string time_server;
    bool auto_update;
    bool now_update;
};

class XwebLabel {
public:
    constexpr static const char *ACCESS    = "access";
    constexpr static const char *ACCOUNT    = "account";
    constexpr static const char *ATTRIBUTES = "attributes";
    constexpr static const char *BOARDS     = "boards";
    constexpr static const char *BOARD_TYPE = "board_type";
    constexpr static const char *CI_TYPE    = "ci_type";
    constexpr static const char *COUNT      = "count";
    constexpr static const char *DATA       = "data";
    constexpr static const char *DATA_SOURCE = "data_source";
    constexpr static const char *DELETED    = "deleted";
    constexpr static const char *DEBUG_STATUS = "debug_status";
    constexpr static const char *DESC       = "desc";
    constexpr static const char *AGENT      = "agent";
    constexpr static const char *AGENTS     = "agents";
    constexpr static const char *DESCRIPTION = "description";
    constexpr static const char *DEVICE_INFO = "device_info";
    constexpr static const char *VENDOR_INFO = "vendor_info";
    constexpr static const char *DEVICE_TYPE = "device_type";
    constexpr static const char *DEVICES    = "devices";
    constexpr static const char *DRIVERS    = "drivers";
    constexpr static const char *FILE_NAME  = "file_name";
    constexpr static const char *GROUPS     = "groups";
    constexpr static const char *DIALOGS    = "dialogs";
    constexpr static const char *HARDWARE   = "hardware";
    constexpr static const char *ID         = "id";
    constexpr static const char *TITLE      = "title";
    constexpr static const char *IS_COLLECT = "is_collect";
    constexpr static const char *LIMIT_INTERVAL = "limit_interval";
    constexpr static const char *MAP_IDS    = "map_ids";
    constexpr static const char *MAPPER     = "mapper";
    constexpr static const char *MD5        = "md5";
    constexpr static const char *NAME       = "name";
    constexpr static const char *NUMBER     = "number";
    constexpr static const char *PAGE       = "page";
    constexpr static const char *PARENT_ID  = "parent_id";
    constexpr static const char *PRECISION  = "precision";
    constexpr static const char *PROTOCOL   = "protocol";
    constexpr static const char *PROTOCOLS  = "protocols";
    constexpr static const char *PRODUCT    = "product";
    constexpr static const char *REAL_VALUE = "real_value";
    constexpr static const char *READ_SPOT_CNT = "read_spot_cnt";
    constexpr static const char *RESOURCES  = "resources";
    constexpr static const char *RESOURCE_ID = "resource_id";
    constexpr static const char *RESULT     = "result";
    constexpr static const char *SESSION    ="session";
    constexpr static const char *SIZE       = "size";
    constexpr static const char *SN         = "sn";
    constexpr static const char *SPOTS      = "spots";
    constexpr static const char *SPOT_ID    = "spot_id";
    constexpr static const char *SPOT_IDS   = "spot_ids";
    constexpr static const char *SPOT_TYPE  = "spot_type";
    constexpr static const char *SPOT_COUNT = "spot_count";
    constexpr static const char *STATUS     = "status";
    constexpr static const char *TASK_ID    = "task_id";
    constexpr static const char *TIME       = "time";
    constexpr static const char *TIMESTAMP  = "timestamp";
    constexpr static const char *TOTAL      = "total";
    constexpr static const char *TRANSFER   = "transfer";
    constexpr static const char *UPDATE_AT  = "updated_at";
    constexpr static const char *UP_TIME    = "up_time";
    constexpr static const char *UNIT       = "unit";
    constexpr static const char *VALUE      = "value";
    constexpr static const char *VALUE_TYPE = "value_type";
    constexpr static const char *VERSION    = "version";
    constexpr static const char *BUILTIN    = "builtin";
    constexpr static const char *PLUGIN     = "plugin";
    constexpr static const char *CONFIG_UI  = "config_ui";
    constexpr static const char *STATUS_RULE = "status_rule";
    constexpr static const char *APP        = "app";
    constexpr static const char *USED       = "used";
    constexpr static const char *AVAILABLE  = "available";
    constexpr static const char *PLATFORM   = "platform";
};

string getXwebVersion();
string getXconfigVersion();
string getXboardVersion();
string getXnorthVersion();
void getUpgradeLogInfo(S_UpgradeLog &upgradeLog);

string getLocalIp();
string getClientIp(const HttpConnPtr &con);

bool savePostFile(const HttpConnPtr &con);
void setResponse(const HttpConnPtr &con, HTTPStatus status, const string &errString = "");
void parseAddr(const string& addr, string &host, unsigned int &port);
void genUUID(string &guid);

#endif
