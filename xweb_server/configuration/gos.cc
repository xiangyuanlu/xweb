#include <algorithm>
#include <iostream>
#include <thread>
#include <stdlib.h>

#include "server_config.h"

void loginsso(const HttpConnPtr &con) {
    Errorf("%s", __FUNCTION__);
    string resp_str;
    ReadFile("/home/tower/gos/loginsso.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void CountHostNetcardConnection(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/CountHostNetcardConnection.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void CountMeterVolume(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/CountMeterVolume.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void CountResource(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/CountResource.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void NodeResource(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/NodeResource.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void PoolStatistics(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/PoolStatistics.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void InstanceStatistics(const HttpConnPtr &con) {
    string resp_str;
    ReadFile("/home/tower/gos/InstanceStatistics.json", resp_str);
    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}

void TopSample(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    Errorf("content:%s", content.c_str());
    CJsonObject reqObj;
    bool ret = reqObj.Parse(content);
    if (!ret) {
        Errorf("parse fail");
    }
    string resourceType, meter;
    ret = reqObj.Get("resourceType", resourceType);
    if (!ret) {
        Errorf("Get resourceType fail");
    }

    reqObj.Get("meter", meter);
    if (!ret) {
        Errorf("Get meter fail");
    }
    Errorf("resourceType:%s, meter:%s", resourceType.c_str(), meter.c_str());

    string resp_str;
    if (resourceType == "host" && meter == "host.cpu_load_1min") {
        ReadFile("/home/tower/gos/host.cpu_load_1min.json", resp_str);
    } else if (resourceType == "host" && meter == "host.cpu_util") {
        ReadFile("/home/tower/gos/host.cpu_util.json", resp_str);
    } else if (resourceType == "host" && meter == "host.memory_util") {
        ReadFile("/home/tower/gos/host.memory_util.json", resp_str);
    } else if (resourceType == "vm" && meter == "vm.cpu_util") {
        ReadFile("/home/tower/gos/vm.cpu_util.json", resp_str);
    } else if (resourceType == "vm" && meter == "vm.memory_util") {
        ReadFile("/home/tower/gos/vm.memory_util.json", resp_str);
    }

    CJsonObject respObj(resp_str);
    con.getResponse().body = Slice(respObj.ToString());
}
