#include <stdio.h>
#include <time.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <linux/uuid.h>

#include "utils.h"
#include "http/multipart_parser.h"

string getXwebVersion() {
    return "1.0.0";
}

string getXconfigVersion() {
    return "1.0.0";
}

string getXboardVersion() {
    return "1.0.0";
}

string getXnorthVersion() {
    return "1.0.0";
}

E_ERROR getUpgradeLogInfo(S_UpgradeLog &upgradeLog) {
    upgradeLog.time = GetSystemTime();
    upgradeLog.from_version = "1.0.0";
    upgradeLog.to_version = "1.0.1";

    return ERROR_NONE;
}

string getClientIp(const HttpConnPtr &con) {
    return splitString(con->str(), ":")[0];
}

E_ERROR savePostFile(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    resp.clear();
    if (req.method == "POST") { // 处理文件上传
        auto contentType = req.getHeader("content-type");
        string::size_type idx = contentType.find("boundary=");
        string boundary = contentType.substr((int) idx + strlen("boundary="));

        MultiPartParser multiPartParser(boundary);
        multiPartParser.bind(req.getBody().toString());
        for (int i = 0; i < multiPartParser.partCount(); i++) {
            PartParser *parser = multiPartParser.partParser(i);
            file::writeContent(parser->fileName(), parser->content());
        }
        return ERROR_NONE;
    }
    Errorf("savePostFile fail");
    return ERROR_WRITE_FAIL;
}

void setResponse(const HttpConnPtr &con, HTTPStatus status, const string &errString) {
    switch (status) {
        case HTTP_OK: //200
            con.getResponse().setStatus(status, "ok");
            break;
        case HTTP_ACCEPTED:
            con.getResponse().setStatus(status, "accepted");
            break;
        case HTTP_BAD_REQUEST: //400
            con.getResponse().setStatus(status, (errString.size() == 0) ? "bad request" : errString);
            break;
        case HTTP_UNAUTHORIZED: //401
            con.getResponse().setStatus(status, (errString.size() == 0) ? "unauthorized" : errString);
            break;
        case HTTP_FORBIDDEN: //403
            con.getResponse().setStatus(status, (errString.size() == 0) ? "forbidden" : errString);
            break;
        case HTTP_NOT_FOUND: //404
            con.getResponse().setStatus(status, (errString.size() == 0) ? "not found" : errString);
            break;
        case HTTP_INTERNAL_SERVER_ERROR: //500
            con.getResponse().setStatus(status, (errString.size() == 0) ? "internal server error" : errString);
            break;
        case HTTP_NOT_IMPLEMENTED: //501
            con.getResponse().setStatus(status, (errString.size() == 0) ? "not implemented" : errString);
            break;
        case HTTP_SERVICE_UNAVAILABLE: //503
            con.getResponse().setStatus(status, (errString.size() == 0) ? "service unavailable" : errString);
            break;
        case HTTP_INSUFFICIENT_STORAGE: //507
            con.getResponse().setStatus(status, (errString.size() == 0) ? "insufficient storage" : errString);
            break;
        default:
            con.getResponse().setStatus(HTTP_INTERNAL_SERVER_ERROR, (errString.size() == 0) ? "server error" : errString);
            break;
    }
    return;
}

void parseAddr(const string &addr, string &host, unsigned int &port) {
    auto vs = splitString(addr, ":");
    if (vs.size() == 1) {
        host = "127.0.0.1";
        port = 80;
        return;
    }
    if (vs.size() == 2) {
        host = vs.at(0);
        port = decStringToInt(vs.at(1));
    }
}

void genUUID(string &guid) {
    guid.clear();
    //typedef unsigned char uuid_t[16];
    unsigned char uu[16];
    int i;
    uuid_generate(uu);

    char buf[3] = {0};
    for (i = 0; i < 16; i++) {
        sprintf(buf, "%02x", uu[i]);
        guid.append(buf, 2);
    }
}

