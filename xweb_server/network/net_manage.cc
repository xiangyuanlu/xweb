#include "net_manage.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <fstream>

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
  vector<string> vctResult = String::Split(result, "\n");
  for (const auto &line : vctResult) {
    if (String::StartWith(line, "auto")) {
      gatewayEth = String::Strip(line, "auto ");
    }

    if (String::StartWith(line, "gateway")) {
      gateway = String::Strip(line, "gateway ");
      Infof("gateway:%s", gateway.c_str());
      break;
    }
  }

  // std::string gatewayConfig = "";
  // std::string gateway = "";
  // for (auto &result : vctResult) {
  //   auto str = String::Strip(result, "#gateway");
  //   if (str.find("gateway") != std::string::npos) {
  //     gatewayConfig = str;
  //     vector<std::string> vec = String::Split(gatewayConfig, "gateway ");
  //     if (!vec.empty()) {
  //       auto res = String::Strip(vec.back(), "\n");
  //       if (!res.empty())
  //         gateway = res;
  //       Infof("gateway:%s", gateway.c_str());
  //     }
  //   }
  // }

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
    // Errorf("name:%s   ip:%s", if_ni_temp->if_name, net_config.ip_.c_str());
    //子网掩码
    if (ioctl(sockfd, SIOCGIFNETMASK, &ifr) >= 0) {
      net_config.netmask_ = inet_ntoa(((struct sockaddr_in *)&ifr.ifr_netmask)->sin_addr);
    }
    //默认网关

    if (!gateway.empty() && gatewayEth == net_config.interface_name_) {
      net_config.gateway_ = gateway;
    }
    net_config.dhcp_ = "0";

    netconfig_map_.emplace(net_config.interface_name_, net_config);
  }
  if_freenameindex(if_ni);
  close(sockfd);

  if (netconfig_map_.size() < 2) {
    Errorf("SearchNetConfig: cannot parse net config");
  }
}

int NetManager::SetBond(NetConfig &net_config, int status) {
  SearchNetConfig();
  if (status == 0 && net_config.interface_name_ == "eth") {
    //关闭bond模式
    string temp = "";
    Shell::ExecCmdWithResultNoEndl(
        "cat /proc/net/bonding/bond0 | grep \"Currently Active Slave\" | awk "
        "-F ' ' '{print $4}'",
        temp);

    if (temp.find("eth0") != string::npos) {
      net_config.interface_name_ = "eth0";
      netconfig_map_["eth1"].ip_ = "192.168.88.249";
      netconfig_map_["eth1"].netmask_ = "255.255.255.0";

    } else {
      net_config.interface_name_ = "eth1";
      netconfig_map_["eth0"].ip_ = "192.168.5.249";
      netconfig_map_["eth0"].netmask_ = "255.255.255.0";
    }
    netconfig_map_[net_config.interface_name_].ip_ = net_config.ip_;

    netconfig_map_[net_config.interface_name_].netmask_ = net_config.netmask_;

    if (auto kv = netconfig_map_.find("bond0"); kv != netconfig_map_.end()) {
      netconfig_map_[net_config.interface_name_].gateway_ = netconfig_map_["bond0"].gateway_;
      netconfig_map_.erase("bond0");
    }
    Shell::ExecCmdWithoutResult("rm -rf /etc/init.d/S30bond");

    Errorf("netconfig_map_[net_config.interface_name_].gateway_:%s", netconfig_map_[net_config.interface_name_].gateway_.c_str());
  } else if (status == 1 && net_config.interface_name_ == "bond0") {
    //打开bond模式
    if (auto kv = netconfig_map_.find("bond0"); kv == netconfig_map_.end()) {
      NetConfig temp;
      netconfig_map_.emplace("bond0", temp);
    }

    netconfig_map_["bond0"].ip_ = net_config.ip_;
    netconfig_map_["bond0"].gateway_ = net_config.gateway_;
    netconfig_map_["bond0"].netmask_ = net_config.netmask_;

    if (auto it = netconfig_map_.find("eth0"); it != netconfig_map_.end()) {
      netconfig_map_["bond0"].mac_addr_ = netconfig_map_["eth0"].mac_addr_;
    } else if (auto it1 = netconfig_map_.find("eth1"); it1 != netconfig_map_.end()) {
      netconfig_map_["bond0"].mac_addr_ = netconfig_map_["eth1"].mac_addr_;
    } else {
      return -1;
    }

    if (netconfig_map_.find("eth0") != netconfig_map_.end()) {
      netconfig_map_.erase("eth0");
    }
    if (netconfig_map_.find("eth1") != netconfig_map_.end()) {
      netconfig_map_.erase("eth1");
    }
    //配置自启动参数
    if (System::GetMachineType() != "RBC02-PRO") {
      Shell::ExecCmdWithoutResult("echo \"" + S30bond + "\" > /etc/init.d/S30bond");
      Shell::ExecCmdWithoutResult("chmod 777 /etc/init.d/S30bond");
      Shell::ExecCmdWithoutResult("sh /etc/init.d/S30bond");
    }

  } else {
    return -2;
  }

  return WriteInterfacesFile("bond0");
  ;
}
//修改网卡参数
int NetManager::SetNetConfig(NetConfig &net_config, int status) {
  SearchNetConfig();
  //校验ip
  if (netconfig_map_.find(net_config.interface_name_) == netconfig_map_.end()) {
    return -3;
  }

  for (auto &cfg : netconfig_map_) {
    //不可有相同的ip
    if (net_config.interface_name_ != cfg.second.interface_name_ && net_config.ip_ == cfg.second.ip_) {
      return -4;
    }
  }
  netconfig_map_[net_config.interface_name_].ip_ = net_config.ip_;
  netconfig_map_[net_config.interface_name_].netmask_ = net_config.netmask_;
  netconfig_map_[net_config.interface_name_].gateway_ = net_config.gateway_;
  int res = 0;
  if (net_config.gateway_.size() >= 7) {
    //参数包含网关必须传递网关参数
    res = WriteInterfacesFile(net_config.interface_name_, net_config.gateway_);
  } else {
    res = WriteInterfacesFile(net_config.interface_name_);
  }
  // if (System::GetMachineType() == "RBC02-PRO") {
  //   Shell::ExecCmdWithoutResult("systemctl restart networking");
  // } else {
  //   Shell::ExecCmdWithoutResult("/etc/init.d/S40network restart");
  // }
  return res;
}

int NetManager::GetBondStatus() {
  string res = "";
  Shell::ExecCmdWithResultOriginal("cat /proc/net/bonding/bond0 | grep \"MII Status\" ", res);
  return res.find("up") != string::npos ? 1 : 0;
}

int NetManager::WriteInterfacesFile(std::string interface_id, std::string gateway) {
  //lo
  std::string content = "";
  content += EthConfigHead;

  bool has_set_gateway = false;
  for (auto &cfg : netconfig_map_) {
    if (cfg.second.interface_name_ == "lo") continue;
    if (cfg.second.ip_.size() < 7) continue;
    if (cfg.second.interface_name_ == "bond0" && cfg.second.ip_.size() >= 7) {
      std::string bond_cfg = "";
      if (System::GetMachineType() == "RBC02-PRO") {
        bond_cfg = BondConfig4Pro;
      } else {
        bond_cfg = BondConfig;
      }

      bond_cfg = String::Replace(bond_cfg, "{ip}", cfg.second.ip_);
      bond_cfg = String::Replace(bond_cfg, "{netmask}", cfg.second.netmask_);
      bond_cfg = String::Replace(bond_cfg, "{gateway}", "gateway " + cfg.second.gateway_);
      bond_cfg = String::Replace(bond_cfg, "{mac}", cfg.second.mac_addr_);

      content += bond_cfg;
      has_set_gateway = true;
      continue;
    }

    std::string ethr_cfg = EthConfigSingle;
    ethr_cfg = String::Replace(ethr_cfg, "{ethr}", cfg.second.interface_name_);
    ethr_cfg = String::Replace(ethr_cfg, "{ip}", cfg.second.ip_);
    ethr_cfg = String::Replace(ethr_cfg, "{netmask}", cfg.second.netmask_);

    if (has_set_gateway) {
      //bond状态下修改eth*参数   只有bond可以配网关
      ethr_cfg = String::Strip(ethr_cfg, "{gateway}");
    } else if (cfg.second.interface_name_ == interface_id && gateway.size() > 7) {
      //非bond状态下修改eth*网关,只能存在一个默认网关
      ethr_cfg = String::Replace(ethr_cfg, "{gateway}", "gateway " + gateway);
      has_set_gateway = true;
    } else if (gateway.size() < 7 && !has_set_gateway && cfg.second.gateway_.size() >= 7) {
      //非bond状态下修改eth*参数,网关使用原来的设置
      ethr_cfg = String::Replace(ethr_cfg, "{gateway}", "gateway " + cfg.second.gateway_);
      has_set_gateway = true;
    } else {
      ethr_cfg = String::Strip(ethr_cfg, "{gateway}");
    }

    content += ethr_cfg;
  }
  Shell::ExecCmdWithoutResult("echo \"" + content + "\" > /etc/network/interfaces");

  auto rebootHandler = [&]() {
    std::this_thread::sleep_for(
        std::chrono::seconds(2));  // 等待2s，足够回复resp给网页的时间
    system("reboot");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.detach();

  return 0;
}
