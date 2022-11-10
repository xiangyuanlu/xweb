#pragma once
#include <string>
#include <vector>
const std::string northPageDefault = R"(
{
    "title": "northType",
    "type": "object",
    "properties": {
        "mqttNorth": {
            "type": "object",
            "title": "\u6807\u51c6\u5317\u5411",
            "properties": {
                "params": {
                    "type": "object",
                    "title": "\u8fde\u63a5\u53c2\u6570",
                    "properties": {
                        "northAddr": {
                            "type": "string",
                            "title": "\u5317\u5411\u5730\u5740",
                            "default": "Chuck"
                        },
                        "systemName": {
                            "type": "string",
                            "title": "\u7cfb\u7edf\u540d\u79f0"
                        },
                        "systemID": {
                            "type": "string",
                            "title": "\u7cfb\u7edf\u6807\u8bc6"
                        },
                        "breakCache": {
                            "type": "object",
                            "title": "\u65ad\u70b9\u7eed\u4f20",
                            "properties": {
                                "startOption": {
                                    "type": "boolean",
                                    "title": "\u5f00\u542f",
                                    "default": false
                                },
                                "cachePeriod": {
                                    "type": "string",
                                    "enum": [
                                        "\u0031\u0032\u5c0f\u65f6",
                                        "\u0031\u5929",
                                        "\u0033\u5929",
                                        "\u0035\u5929",
                                        "\u0037\u5929"
                                    ],
                                    "default": "\u0033\u5929"
                                }
                            }
                        },
                        "timingPush": {
                            "type": "object",
                            "title": "\u5b9a\u65f6\u63a8\u9001",
                            "properties": {
                                "startOption": {
                                    "type": "boolean",
                                    "title": "\u5f00\u542f",
                                    "default": false
                                },
                                "pushInterval": {
                                    "type": "string",
                                    "enum": [
                                        "\u0035\u5206\u949f",
                                        "\u0031\u0030\u5206\u949f",
                                        "\u0031\u0035\u5206\u949f",
                                        "\u0032\u0030\u5206\u949f"
                                    ],
                                    "default": "\u0031\u0035\u5206\u949f"
                                }
                            }
                        },
                        "standardProtocol": {
                            "type": "boolean",
                            "title": "\u5f00\u542f",
                            "default": true
                        }
                    }
                }
            }
        },
        "snmpNorth": {
            "type": "object",
            "title": "String formats",
            "properties": {
                "startOption": {
                    "type": "boolean",
                    "title": "\u542f\u7528\u0053\u004e\u004d\u0050\u5317\u5411",
                    "default": false
                },
                "systemName": {
                    "type": "string",
                    "title": "\u7cfb\u7edf\u540d\u79f0"
                },
                "snmpVersion": {
                    "type": "string",
                    "title": "SNMP\u7248\u672c",
                    "enum": [
                        "v1",
                        "v2c"
                    ],
                    "default": "v2c"
                },
                "port": {
                    "type": "string",
                    "title": "\u0053\u004e\u004d\u0050\u7aef\u53e3"
                },
                "readCommunityKey": {
                    "type": "string",
                    "title": "\u8bfb\u56e2\u4f53\u5b57"
                },
                "writeCommunityKey": {
                    "type": "string",
                    "title": "\u5199\u56e2\u4f53\u5b57"
                },
                "oidRule": {
                    "type": "string",
                    "title": "OID\u89c4\u5219",
                    "enum": [
                        "\u9ed8\u8ba4OID",
                        "\u81ea\u5b9a\u4e49OID"
                    ],
                    "default": "\u9ed8\u8ba4OID"
                }
            }
        }
    }
}

)";

const std::string schemaDefault = R"(

{
    "base_info_schema": {
        "schema": {
            "type": "object",
            "required": [
                "limit_interval",
                "name"
            ],
            "properties": {
                "device_type": {
                    "type": "string",
                    "title": "板卡类型",
                    "default": "",
                    "ui:options": {
                        "readonly": true
                    }
                },
                "desc": {
                    "type": "string",
                    "title": "设备描述",
                    "default": "",
                    "ui:options": {
                        "readonly": true
                    }
                },
                "name": {
                    "type": "string",
                    "title": "设备名称",
                    "default": "",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "limit_interval": {
                    "pattern": "^[0-9]+$",
                    "type": "string",
                    "title": "采集间隔(ms) ",
                    "default": "1000",
                    "err:pattern": "请输入整数，最小值为0",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "protocol": {
                    "enum": [
                        "virtual"
                    ],
                    "enumNames": [
                        "虚拟设备"
                    ],
                    "type": "string",
                    "title": "协议类型",
                    "default": ""
                }
            },
            "title": "基本信息",
            "type": "object"
        }
    },
    "transfer_schema": {
        "schema": {
            "title": "通信参数",
            "required": [
                "transfer_items"
            ],
            "properties": {
                "transfer_items": {
                    "anyOfSelect": {
                        "ui:title": "通信方式："
                    },
                    "anyOf": []
                }
            }
        }
    },
    "statu_rules_schema": {
        "schema": {
            "title": "通信中断逻辑",
            "properties": {
                "rule_items": {
                    "type": "object",
                    "oneOfSelect": {
                        "ui:title": "判断依据："
                    },
                    "oneOf": [
                        {
                            "properties": {
                                "status_rule": {
                                    "type": "string",
                                    "title": "判断依据",
                                    "description": "判断依据",
                                    "const": "1",
                                    "default": "1",
                                    "ui:hidden": true
                                },
                                "param": {
                                    "pattern": "^([1-9]\\d?|100)$",
                                    "type": "string",
                                    "title": "参数值(次) ",
                                    "description": "参数值",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                }
                            },
                            "type": "object",
                            "title": "连续通信异常次数"
                        },
                        {
                            "properties": {
                                "status_rule": {
                                    "type": "string",
                                    "title": "判断依据",
                                    "description": "判断依据",
                                    "const": "2",
                                    "default": "2",
                                    "ui:hidden": true
                                },
                                "param": {
                                    "pattern": "^([1-9]\\d?|100)$",
                                    "type": "string",
                                    "title": "参数值(次) ",
                                    "description": "参数值",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                }
                            },
                            "type": "object",
                            "title": "连续不回包次数"
                        },
                        {
                            "properties": {
                                "status_rule": {
                                    "type": "string",
                                    "title": "判断依据",
                                    "description": "判断依据",
                                    "const": "3",
                                    "default": "3",
                                    "ui:hidden": true
                                },
                                "param": {
                                    "pattern": "^([1-9]\\d?|100)$",
                                    "type": "string",
                                    "title": "参数值(%) ",
                                    "description": "参数值",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                }
                            },
                            "type": "object",
                            "title": "通信异常测点占比"
                        }
                    ]
                }
            },
            "type": "object"
        }
    },
    "transfers": {
        "tcp_schema": {
            "required": [
                "ip",
                "port",
                "timeout"
            ],
            "properties": {
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "const": "TcpTransfer",
                    "default": "TcpTransfer",
                    "ui:hidden": true
                },
                "ip": {
                    "pattern": "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type": "string",
                    "title": "IP地址",
                    "description": "设备IP地址",
                    "default": "",
                    "err:pattern": "非法的IP地址",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "port": {
                    "pattern": "^([0-9]|[1-9]\\d{1,3}|[1-5]\\d{4}|6[0-4]\\d{4}|65[0-4]\\d{2}|655[0-2]\\d|6553[0-5])$",
                    "type": "string",
                    "title": "端口",
                    "description": "设备端口",
                    "default": "",
                    "err:pattern": "必须为0到65535之间的数字",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "timeout": {
                    "pattern": "^[1-9][0-9]{1,}$",
                    "type": "string",
                    "title": "超时时间(ms) ",
                    "description": "超时时间，单位毫秒",
                    "default": "5000",
                    "err:pattern": "超时时间最小为10",
                    "err:options": {
                        "required": "不能为空"
                    }
                }
            },
            "title": "TCP客户端",
            "type": "object"
        },
        "com_schema": {
            "properties": {
                "required": [
                    "timeout"
                ],
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "description": "通信器",
                    "const": "ComTransfer",
                    "default": "ComTransfer",
                    "ui:hidden": true
                },
                "com": {
                    "enum": [],
                    "enumNames": [],
                    "title": "串口地址"
                },
                "baudrate": {
                    "enum": [
                        "1200",
                        "2400",
                        "4800",
                        "9600",
                        "19200",
                        "38400",
                        "57600",
                        "115200"
                    ],
                    "enumNames": [
                        "1200",
                        "2400",
                        "4800",
                        "9600",
                        "19200",
                        "38400",
                        "57600",
                        "115200"
                    ],
                    "title": "波特率",
                    "default": "9600"
                },
                "parity": {
                    "enum": [
                        "None",
                        "Even",
                        "Odd",
                        "Mark",
                        "Space"
                    ],
                    "enumNames": [
                        "无校验",
                        "偶校验",
                        "奇校验",
                        "1校验",
                        "0校验"
                    ],
                    "title": "校验方式",
                    "default": "None"
                },
                "databits": {
                    "enum": [
                        "5",
                        "6",
                        "7",
                        "8"
                    ],
                    "enumNames": [
                        "5",
                        "6",
                        "7",
                        "8"
                    ],
                    "title": "数据位",
                    "default": "8"
                },
                "stopbits": {
                    "enum": [
                        "1",
                        "1.5",
                        "2"
                    ],
                    "enumNames": [
                        "1",
                        "1.5",
                        "2"
                    ],
                    "title": "停止位",
                    "default": "1"
                },
                "flow_control": {
                    "enum": [
                        "None",
                        "RTS/CTS",
                        "XON/XOFF",
                        "DTR/DSR"
                    ],
                    "enumNames": [
                        "None",
                        "RTS/CTS",
                        "XON/XOFF",
                        "DTR/DSR"
                    ],
                    "title": "流控",
                    "default": "None"
                },
                "timeout": {
                    "pattern": "^[1-9][0-9]{1,}$",
                    "type": "string",
                    "title": "超时时间(ms) ",
                    "description": "超时时间，单位毫秒",
                    "default": "5000",
                    "err:pattern": "超时时间最小为10"
                }
            },
            "type": "object",
            "title": "串口"
        },
        "default_schema": {
            "properties": {
                "required": [],
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "description": "通信器",
                    "const": "DefaultTransfer",
                    "default": "DefaultTransfer",
                    "ui:hidden": true
                }
            },
            "type": "object",
            "title": "板载IO"
        },
        "double_tcp_schema": {
            "required": [
                "ip1",
                "ip2",
                "port",
                "timeout"
            ],
            "properties": {
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "const": "DoubleTcpTransfer",
                    "default": "DoubleTcpTransfer",
                    "ui:hidden": true
                },
                "ip1": {
                    "pattern": "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type": "string",
                    "title": "IP地址1",
                    "description": "设备IP地址",
                    "default": "",
                    "err:pattern": "非法的IP地址",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "ip2": {
                    "pattern": "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type": "string",
                    "title": "IP地址2",
                    "description": "设备IP地址",
                    "default": "",
                    "err:pattern": "非法的IP地址",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "port": {
                    "pattern": "^([1-5]\\d{0,4}|[7-9]\\d{0,3}|[6][0-5]?[0-5]?[0-3]?[0-5]?)$",
                    "type": "string",
                    "title": "端口",
                    "description": "设备端口",
                    "default": "102",
                    "err:pattern": "必须为1到65535之间的数字",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "timeout": {
                    "pattern": "^[1-9][0-9]{1,}$",
                    "type": "string",
                    "title": "超时时间(ms) ",
                    "description": "超时时间，单位毫秒",
                    "default": "5000",
                    "err:pattern": "超时时间最小为10",
                    "err:options": {
                        "required": "不能为空"
                    }
                }
            },
            "title": "双网TCP客户端",
            "type": "object"
        },
        "virtual_schema": {
            "properties": {
                "required": [
                    "com"
                ],
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "description": "通信器",
                    "const": "VirtualTransfer",
                    "default": "VirtualTransfer",
                    "ui:hidden": true
                }
            },
            "type": "object",
            "title": "虚拟客户端"
        },
        "udp_schema": {
            "required": [
                "ip",
                "port",
                "timeout"
            ],
            "properties": {
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "const": "UdpTransfer",
                    "default": "UdpTransfer",
                    "ui:hidden": true
                },
                "ip": {
                    "pattern": "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type": "string",
                    "title": "IP地址",
                    "description": "设备IP地址",
                    "default": "",
                    "err:pattern": "非法的IP地址",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "port": {
                    "pattern": "^([1-5]\\d{0,4}|[7-9]\\d{0,3}|[6][0-5]?[0-5]?[0-3]?[0-5]?)$",
                    "type": "string",
                    "title": "端口",
                    "description": "设备端口",
                    "default": "161",
                    "err:pattern": "必须为1到65535之间的数字",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "timeout": {
                    "pattern": "^[1-9][0-9]{1,}$",
                    "type": "string",
                    "title": "超时时间(ms) ",
                    "description": "超时时间，单位毫秒",
                    "default": "5000",
                    "err:pattern": "超时时间最小为10",
                    "err:options": {
                        "required": "不能为空"
                    }
                }
            },
            "title": "UDP客户端",
            "type": "object"
        },
        "udp_server_schema": {
            "required": [
                "port",
                "timeout"
            ],
            "properties": {
                "transfer": {
                    "type": "string",
                    "title": "通信器",
                    "const": "UdpServerTransfer",
                    "default": "UdpServerTransfer",
                    "ui:hidden": true
                },
                "port": {
                    "pattern": "^([1-5]\\d{0,4}|[7-9]\\d{0,3}|[6][0-5]?[0-5]?[0-3]?[0-5]?)$",
                    "type": "string",
                    "title": "端口",
                    "description": "设备端口",
                    "default": "162",
                    "err:pattern": "必须为1到65535之间的数字",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "timeout": {
                    "pattern": "^[1-9][0-9]{1,}$",
                    "type": "string",
                    "title": "超时时间(ms) ",
                    "description": "超时时间，单位毫秒",
                    "default": "5000",
                    "err:pattern": "超时时间最小为10",
                    "err:options": {
                        "required": "不能为空"
                    }
                }
            },
            "title": "UDP服务端",
            "type": "object"
        }
    }
}

)";