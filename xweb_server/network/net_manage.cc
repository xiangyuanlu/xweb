#include "net_manage.h"

#include "interfaces_content.h"

#include <absl/strings/str_replace.h>
#include <absl/strings/str_split.h>
#include <absl/strings/substitute.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <fstream>

#include "oplog/op_log_manage.h"

NetManager::NetManager() {
  hardware_name_map_["bond0"] = "bond0";
  hardware_name_map_["eth0"] = "LAN1";
  hardware_name_map_["eth1"] = "LAN2";
  //扩展
  hardware_name_map_["eth11"] = "LAN3";
  hardware_name_map_["eth12"] = "LAN4";
  hardware_name_map_["eth13"] = "LAN5";
  hardware_name_map_["eth14"] = "LAN6";
  hardware_name_map_["eth15"] = "LAN7";
  hardware_name_map_["eth16"] = "LAN8";

  netconfig_map_.clear();
}

NetManager::~NetManager() {}

std::map<std::string, NetConfig> NetManager::GetNetConfigs() {
  return netconfig_map_;
}

/*
auto lo
iface lo inet loopback

auto eth0
iface eth0 inet static
address 192.168.29.226
netmask 255.255.255.0
gateway 192.168.29.2

auto eth1
iface eth1 inet static
address 192.168.6.56
netmask 255.255.255.0
gateway 192.168.6.1
 */
void NetManager::SearchNetConfig() {
  if (!File::Exist("/etc/network/interfaces")) {
    Errorf("/etc/network/interfaces not exist");
    return;
  }
  netconfig_map_.clear();
  std::string result;
  std::string cmd = "cat /etc/network/interfaces |grep -v '-'|grep -v 'slaves'";
  Shell::ExecCmdWithResultOriginal(cmd, result);
  //将interface根据\n进行切割
  //Errorf("%s", result.c_str());
  std::string gatewayEth = "";
  std::string gateway = "";

  std::vector<std::string> vctResult = absl::StrSplit(result, absl::ByAnyChar("\n"));
  for (auto line : vctResult) {
    if (absl::StartsWith(line, "auto")) {
      absl::StrReplaceAll({{"auto ", ""}}, &line);
      gatewayEth = line;
    }

    if (absl::StartsWith(line, "gateway")) {
      absl::StrReplaceAll({{"gateway ", ""}}, &line);
      gateway = line;
      Infof("gateway:%s", gateway.c_str());
      break;
    }
  }

  struct if_nameindex *if_ni, *if_ni_temp;
  if_ni = if_nameindex();
  if (if_ni == nullptr) {
    Errorf("Error getting network interfaces");
    return;
  }
  //遍历所有网卡
  int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  for (if_ni_temp = if_ni; if_ni_temp->if_index != 0 || if_ni_temp->if_name != nullptr; if_ni_temp++) {
    NetConfig net_config;
    //网卡名称
    net_config.interface_name_ = if_ni_temp->if_name;
    //硬件口名称
    if (net_config.interface_name_ == "lo") continue;

    if (hardware_name_map_.find(if_ni_temp->if_name) == hardware_name_map_.end()) {
      net_config.hardware_name_ = if_ni_temp->if_name;
    } else {
      net_config.hardware_name_ = hardware_name_map_[if_ni_temp->if_name];
    }

    //ip
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, net_config.interface_name_.c_str(), IFNAMSIZ - 1);
    if (ioctl(sockfd, SIOCGIFADDR, &ifr) >= 0) {
      net_config.ip_ = inet_ntoa(((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr);
    }

    //mac
    if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) >= 0) {
      uint8_t *mac = (uint8_t *)ifr.ifr_hwaddr.sa_data;
      char mac_str[18];
      snprintf(mac_str, sizeof(mac_str), "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
      net_config.mac_addr_ = mac_str;
    }
    //子网掩码
    if (ioctl(sockfd, SIOCGIFNETMASK, &ifr) >= 0) {
      net_config.netmask_ = inet_ntoa(((struct sockaddr_in *)&ifr.ifr_netmask)->sin_addr);
    }
    //默认网关
    if (!gateway.empty() && gatewayEth == net_config.interface_name_) {
      net_config.gateway_ = gateway;
    }
    net_config.dhcp_ = "0";

    Errorf("SearchNetConfig: iface=%s ip=%s mask=%s mac=%s gw=%s",
          net_config.interface_name_.c_str(), net_config.ip_.c_str(),
          net_config.netmask_.c_str(), net_config.mac_addr_.c_str(),
          net_config.gateway_.c_str());
    netconfig_map_.emplace(net_config.interface_name_, net_config);
  }
  if_freenameindex(if_ni);
  close(sockfd);

  if (netconfig_map_.size() < 2) {
    Errorf("SearchNetConfig: cannot parse net config");
  }
}

int NetManager::SetBond(NetConfig &net_config, int status) {
  Errorf("SetBond: iface=%s ip=%s mask=%s gw=%s status=%d",
        net_config.interface_name_.c_str(), net_config.ip_.c_str(),
        net_config.netmask_.c_str(), net_config.gateway_.c_str(), status);
  SearchNetConfig();
  std::string write_interface_id;
  std::string write_gateway;

  if (status == 0 && (net_config.interface_name_ == "eth" || net_config.interface_name_ == "bond0")) {
    //关闭bond模式，用户配置始终分配给 eth0，eth1 使用默认 IP
    net_config.interface_name_ = "eth0";
    netconfig_map_["eth0"].ip_ = net_config.ip_;
    netconfig_map_["eth0"].netmask_ = net_config.netmask_;
    netconfig_map_["eth1"].ip_ = "192.168.88.249";
    netconfig_map_["eth1"].netmask_ = "255.255.255.0";

    // gateway 始终分配给 eth0，优先用户请求，其次从 bond0 继承
    if (net_config.gateway_.size() >= 7) {
      netconfig_map_["eth0"].gateway_ = net_config.gateway_;
    } else if (auto kv = netconfig_map_.find("bond0"); kv != netconfig_map_.end() &&
               kv->second.gateway_.size() >= 7) {
      netconfig_map_["eth0"].gateway_ = netconfig_map_["bond0"].gateway_;
    }
    netconfig_map_.erase("bond0");
    Shell::ExecCmdWithoutResult("rm -rf /etc/init.d/S30bond");

    write_interface_id = "eth0";
    write_gateway = netconfig_map_["eth0"].gateway_;
    Errorf("SetBond close: active=eth0 gw=%s", write_gateway.c_str());
  } else if (status == 1 && net_config.interface_name_ == "bond0") {
    //打开bond模式
    if (auto kv = netconfig_map_.find("bond0"); kv == netconfig_map_.end()) {
      NetConfig temp;
      temp.interface_name_ = "bond0";
      temp.hardware_name_ = "bond0";
      netconfig_map_.emplace("bond0", temp);
    }

    netconfig_map_["bond0"].interface_name_ = "bond0";
    netconfig_map_["bond0"].ip_ = net_config.ip_;
    netconfig_map_["bond0"].netmask_ = net_config.netmask_;

    // 优先使用用户请求中的 gateway，其次从原 eth 接口继承
    if (net_config.gateway_.size() >= 7) {
      netconfig_map_["bond0"].gateway_ = net_config.gateway_;
    } else {
      for (auto &cfg : netconfig_map_) {
        if (cfg.first != "bond0" && cfg.second.gateway_.size() >= 7) {
          netconfig_map_["bond0"].gateway_ = cfg.second.gateway_;
          break;
        }
      }
    }

    if (auto it = netconfig_map_.find("eth0"); it != netconfig_map_.end()) {
      netconfig_map_["bond0"].mac_addr_ = netconfig_map_["eth0"].mac_addr_;
    } else if (auto it1 = netconfig_map_.find("eth1"); it1 != netconfig_map_.end()) {
      netconfig_map_["bond0"].mac_addr_ = netconfig_map_["eth1"].mac_addr_;
    } else {
      return -1;
    }

    netconfig_map_.erase("eth0");
    netconfig_map_.erase("eth1");

    write_interface_id = "bond0";
    write_gateway = netconfig_map_["bond0"].gateway_;
    Errorf("SetBond open: gw=%s", write_gateway.c_str());
  } else {
    return -2;
  }

  return WriteInterfacesFile(write_interface_id, write_gateway);
}
//修改网卡参数
int NetManager::SetNetConfig(NetConfig &net_config, int status) {
  Errorf("SetNetConfig: iface=%s ip=%s mask=%s gw=%s status=%d",
        net_config.interface_name_.c_str(), net_config.ip_.c_str(),
        net_config.netmask_.c_str(), net_config.gateway_.c_str(), status);
  SearchNetConfig();
  //校验ip
  if (netconfig_map_.find(net_config.interface_name_) == netconfig_map_.end()) {
    Errorf("SetNetConfig: interface %s not found in netconfig_map_, return -3",
          net_config.interface_name_.c_str());
    return -3;
  }

  for (auto &cfg : netconfig_map_) {
    //不可有相同的ip
    if (net_config.interface_name_ != cfg.second.interface_name_ && net_config.ip_ == cfg.second.ip_) {
      Errorf("SetNetConfig: duplicate ip %s on %s, return -4",
            net_config.ip_.c_str(), cfg.second.interface_name_.c_str());
      return -4;
    }
  }

  // 根据当前配置的 bond 状态，过滤互斥的接口
  if (net_config.interface_name_ == "bond0") {
    // bond 模式下，slave 接口不应作为独立接口写入 interfaces 文件
    Errorf("SetNetConfig: bond mode, removing slave interfaces from map");
    netconfig_map_.erase("eth0");
    netconfig_map_.erase("eth1");
  } else {
    // 非 bond 模式下，内核残留的 bond0 不应写入 interfaces 文件
    if (netconfig_map_.count("bond0") && GetBondStatus() == 0) {
      Errorf("SetNetConfig: non-bond mode, removing stale bond0 from map");
      netconfig_map_.erase("bond0");
    }
  }

  netconfig_map_[net_config.interface_name_].ip_ = net_config.ip_;
  netconfig_map_[net_config.interface_name_].netmask_ = net_config.netmask_;
  netconfig_map_[net_config.interface_name_].gateway_ = net_config.gateway_;

  Errorf("SetNetConfig: updated map for %s -> ip=%s mask=%s gw=%s",
        net_config.interface_name_.c_str(),
        netconfig_map_[net_config.interface_name_].ip_.c_str(),
        netconfig_map_[net_config.interface_name_].netmask_.c_str(),
        netconfig_map_[net_config.interface_name_].gateway_.c_str());

  bool bond_ip_only = (net_config.interface_name_ == "bond0");
  int res = 0;
  if (net_config.gateway_.size() >= 7) {
    //参数包含网关必须传递网关参数
    res = WriteInterfacesFile(net_config.interface_name_, net_config.gateway_, bond_ip_only);
  } else {
    res = WriteInterfacesFile(net_config.interface_name_, "", bond_ip_only);
  }
  return res;
}

int NetManager::GetBondStatus() {
  string res = "";
  Shell::ExecCmdWithResultOriginal("grep 'auto bond0' /etc/network/interfaces 2>/dev/null", res);
  int status = res.find("auto bond0") != string::npos ? 1 : 0;
  Errorf("GetBondStatus: status=%d grep_result=%s", status, res.c_str());
  return status;
}

int NetManager::WriteInterfacesFile(std::string interface_id, std::string gateway, bool bond_ip_only) {
  Errorf("WriteInterfacesFile: interface_id=%s gateway=%s bond_ip_only=%d", interface_id.c_str(), gateway.c_str(), bond_ip_only);
  //lo
  std::string content = "";
  content += EthConfigHead;

  bool is_bond_mode = false;
  bool has_set_gateway = false;
  for (auto &cfg : netconfig_map_) {
    if (cfg.second.interface_name_ == "lo") continue;
    if (cfg.second.ip_.size() < 7) continue;
    Errorf("WriteInterfacesFile: processing iface=%s ip=%s mask=%s gw=%s mac=%s",
          cfg.second.interface_name_.c_str(), cfg.second.ip_.c_str(),
          cfg.second.netmask_.c_str(), cfg.second.gateway_.c_str(),
          cfg.second.mac_addr_.c_str());
    if (cfg.second.interface_name_ == "bond0" && cfg.second.ip_.size() >= 7) {
      std::string bond_cfg = "";
      if (System::GetMachineType() == "RBC02-PRO") {
        bond_cfg = BondConfig4Pro;
      } else {
        bond_cfg = BondConfig;
      }

      std::string gw_line = cfg.second.gateway_.size() >= 7 ? "gateway " + cfg.second.gateway_ : "";
      bond_cfg = absl::Substitute(bond_cfg, cfg.second.ip_, cfg.second.netmask_, gw_line, cfg.second.mac_addr_);
      content += bond_cfg;
      has_set_gateway = true;
      is_bond_mode = true;
      continue;
    }

    std::string ethr_cfg = EthConfigSingle;
    if (System::GetMachineType() == "RBC02-PRO") {
      ethr_cfg = EthConfigSingle4Pro;
    }
    if (has_set_gateway) {
      //bond状态下修改eth*参数   只有bond可以配网关
      ethr_cfg = absl::Substitute(ethr_cfg, cfg.second.interface_name_, cfg.second.ip_, cfg.second.netmask_, "");
    } else if (cfg.second.interface_name_ == interface_id && gateway.size() > 7) {
      //非bond状态下修改eth*网关,只能存在一个默认网关
      ethr_cfg = absl::Substitute(ethr_cfg, cfg.second.interface_name_, cfg.second.ip_, cfg.second.netmask_, "gateway " + gateway);
      has_set_gateway = true;
    } else if (gateway.size() < 7 && cfg.second.gateway_.size() >= 7) {
      //非bond状态下修改eth*参数,网关使用原来的设置
      ethr_cfg = absl::Substitute(ethr_cfg, cfg.second.interface_name_, cfg.second.ip_, cfg.second.netmask_, "gateway " + cfg.second.gateway_);
      has_set_gateway = true;
    } else {
      ethr_cfg = absl::Substitute(ethr_cfg, cfg.second.interface_name_, cfg.second.ip_, cfg.second.netmask_, "");
    }

    content += ethr_cfg;
  }
  const std::string filtered_content = StripAllowHotplugDirectives(content);
  if (filtered_content.size() != content.size()) {
    Errorf("WriteInterfacesFile: removed unsupported allow-hotplug directive");
  }
  content = filtered_content;

  Shell::ExecCmdWithoutResult("rm -f /etc/init.d/S30bond");
  Errorf("WriteInterfacesFile: writing interfaces file:\n%s", content.c_str());

  if (is_bond_mode && bond_ip_only) {
    // bond 已激活，仅修改 IP，直接 ifconfig 不拆解 bond
    Shell::ExecCmdWithoutResult("echo \"" + content + "\" > /etc/network/interfaces");
    auto &bond_cfg = netconfig_map_["bond0"];
    std::string cmd = "ifconfig bond0 " + bond_cfg.ip_ + " netmask " + bond_cfg.netmask_ + " up";
    std::string result;
    Shell::ExecCmdWithResultOriginal(cmd + " 2>&1", result);
    Errorf("WriteInterfacesFile: bond ifconfig cmd=%s result=%s", cmd.c_str(), result.c_str());

    if (!gateway.empty() && gateway.size() >= 7) {
      cmd = "ip route replace default via " + gateway + " dev bond0";
    } else if (bond_cfg.gateway_.size() >= 7) {
      cmd = "ip route replace default via " + bond_cfg.gateway_ + " dev bond0";
    } else {
      cmd = "";
    }
    if (!cmd.empty()) {
      result = "";
      Shell::ExecCmdWithResultOriginal(cmd + " 2>&1", result);
      Errorf("WriteInterfacesFile: bond route cmd=%s result=%s", cmd.c_str(), result.c_str());
    }
  } else if (is_bond_mode) {
    // 开启 bond：只写文件，由调用方 reboot 使其生效
    Shell::ExecCmdWithoutResult("echo \"" + content + "\" > /etc/network/interfaces");
    Errorf("WriteInterfacesFile: bond mode, file written, waiting for reboot");
  } else {
    // 非 bond 模式：先用旧文件 ifdown，再写新文件，再 ifup
    std::string ifdown_result, ifup_result;
    Shell::ExecCmdWithResultOriginal("ifdown -a 2>&1", ifdown_result);
    Errorf("WriteInterfacesFile: ifdown -a result=%s", ifdown_result.c_str());

    Shell::ExecCmdWithoutResult("echo \"" + content + "\" > /etc/network/interfaces");
    Shell::ExecCmdWithResultOriginal("ifup -a 2>&1", ifup_result);
    Errorf("WriteInterfacesFile: ifup -a result=%s", ifup_result.c_str());
  }
  return 0;
}

void NetManager::InitRouteConfigOnStartUp() {
  //配置自启动路由参数
  if ( System::GetMachineType() == "RBC02-PRO" 
             || System::GetMachineType() == "RBC02") {
    if (File::Exist("/etc/init.d/S51setroute")) {
      Shell::ExecCmdWithoutResult("sh /etc/init.d/S51setroute");
      return;
    }
  }
}

void NetManager::SerchRouteConfig() {
  SearchNetConfig();
  std::string route = "";
  Shell::ExecCmdWithResultOriginal("ip r", route);

  std::vector<std::string_view> cfgs = absl::StrSplit(route, absl::ByAnyChar("\n\r"), absl::SkipEmpty());

  for (const auto &cfg : cfgs) {
    //跳过系统自带路由
    if (cfg.find("default") != std::string_view::npos) continue;
    bool inside = false;

    for (const auto &net : netconfig_map_) {
      if (net.second.ip_.size() > 7 && cfg.find(net.second.ip_) != std::string_view::npos) inside = true;
    }
    if (inside) continue;

    std::vector<std::string_view>
        params = absl::StrSplit(cfg, absl::ByAnyChar(" "), absl::SkipEmpty());
    if (params.empty()) continue;

    RouteConfig r_cfg;
    for (size_t i = 0; i < params.size(); i++) {
      if (i == 0) {
        //解析target
        if (auto pos = params[0].find("/"); pos != std::string_view::npos) {
          //ip、mask
          r_cfg.target_ = params[0].substr(0, pos);
          int m = std::stoi((std::string)params[0].substr(pos + 1));
          uint32_t mask = htonl(~((1 << (32 - m)) - 1));
          struct in_addr addr;
          addr.s_addr = mask;
          r_cfg.netmask_ = std::string(inet_ntoa(addr));
        } else {
          r_cfg.target_ = params[0];
          r_cfg.netmask_ = "255.255.255.255";
        }
      }
      if (params[i] == "dev" && i + 1 < params.size()) {
        //ether device
        r_cfg.interface_ = params[i + 1];
      }

      if (params[i] == "via" && i + 1 < params.size()) {
        //跳转ip
        r_cfg.via_ = params[i + 1];
      }
    }

    if (!r_cfg.interface_.empty() && !r_cfg.target_.empty()) routeconfigs_.emplace(r_cfg.target_, r_cfg);
  }
}

int NetManager::SetRoutes(const std::vector<RouteConfig> &routeCfgs, std::vector<std::tuple<string, string>> &errList,const handy::HttpConnPtr &con) {
  int failedCount = 0;
  SearchNetConfig();
  SerchRouteConfig();
  auto routes = routeconfigs_;
  for (const auto &routeCfg : routeCfgs) {
    routeCfg.Print();

    for (const auto &net : netconfig_map_) {
      //路由 为 已有IP地址
      if (net.second.ip_.size() > 7 && routeCfg.via_.find(net.second.ip_) != std::string_view::npos) {
        failedCount++;
        errList.push_back(std::tuple<std::string, string>(routeCfg.target_, "网关为设备IP地址："+net.second.ip_));
        OpLog::Instance()->WriteOpLog("admin", "系统管理", "设置", getClientIp(con), "路由:"+routeCfg.target_, "失败", "");
        continue;
      }
    }

    if (auto it = routeconfigs_.find(routeCfg.target_); it != routeconfigs_.end()) {
      //已添加了的路由，可能修改参数，先删除再添加
      if (routeCfg != it->second) {
        DelRoutendWriteFile(it->second,con);
        failedCount += AddRouteAndWriteFile(routeCfg, errList,con);
      }
    } else {
      //未添加过的直接添加
      failedCount += AddRouteAndWriteFile(routeCfg, errList,con);
    }

    if (auto it = routes.find(routeCfg.target_); it != routes.end()) routes.erase(routeCfg.target_);
  }

  if (!routes.empty()) {
    //已添加的但在请求中没有找到的路由代表页面已删除
    for (const auto &route : routes) {
      DelRoutendWriteFile(route.second,con);
    }
  }

  return failedCount;
}

int NetManager::AddRouteAndWriteFile(const RouteConfig &routeCfg, std::vector<std::tuple<string, string>> &errList,const handy::HttpConnPtr &con) {
  std::string cmd, result = "";
  cmd += "ip route add " + routeCfg.target_;
  if (!routeCfg.netmask_.empty()) {
    cmd += "/" + routeCfg.netmask_;
  }
  if (!routeCfg.via_.empty()) {
    cmd += " via " + routeCfg.via_;
  }
  if (!routeCfg.interface_.empty()) {
    cmd += " dev " + routeCfg.interface_;
  }
  cmd += " 2>&1";
  Shell::ExecCmdWithResultOriginal(cmd, result);
  if (!result.empty()) {
    std::tuple<std::string, string> errMsg(routeCfg.target_, result);
    errList.push_back(errMsg);
    OpLog::Instance()->WriteOpLog("admin", "系统管理", "设置", getClientIp(con),
                                "路由", "失败", cmd);
    return 1;
  }
  std::string cmd2 = "cat /etc/init.d/S51setroute";
  Shell::ExecCmdWithResultOriginal(cmd2, result);
  if (result.find("#!") == std::string::npos) {
    cmd2 = "echo \"#!/bin/bash\" > /etc/init.d/S51setroute;echo " + cmd + " >> /etc/init.d/S51setroute;chmod 777 /etc/init.d/S51setroute";
    Shell::ExecCmdWithoutResult(cmd2);

  } else {
    cmd2 = "echo " + cmd + " >> /etc/init.d/S51setroute";
    Shell::ExecCmdWithoutResult(cmd2);
  }
  OpLog::Instance()->WriteOpLog("admin", "系统管理", "设置", getClientIp(con),
                                "路由", "成功", cmd);
  return 0;
}

void NetManager::DelRoutendWriteFile(const RouteConfig &routeCfg,const handy::HttpConnPtr &con) {
  std::string cmd, result = "";
  cmd += "ip route del " + routeCfg.target_;
  if (!routeCfg.netmask_.empty()) {
    cmd += "/" + routeCfg.netmask_;
  }
  if (!routeCfg.via_.empty()) {
    cmd += " via " + routeCfg.via_;
  }
  if (!routeCfg.interface_.empty()) {
    cmd += " dev " + routeCfg.interface_;
  }

  Shell::ExecCmdWithResultOriginal(cmd, result);
  if (!result.empty()) {
    cmd = "ip route del " + routeCfg.target_;
    Shell::ExecCmdWithoutResult(cmd);
  }

  OpLog::Instance()->WriteOpLog("admin", "系统管理", "删除", getClientIp(con),
                                "路由", "成功", cmd);

  //delete content in /etc/init.d/
  cmd = "sed -i '/" + routeCfg.target_ + "/d' /etc/init.d/S51setroute";
  Shell::ExecCmdWithoutResult(cmd);

}

std::unordered_map<std::string, RouteConfig> NetManager::GetRoutes() {
  SerchRouteConfig();
  return routeconfigs_;
}