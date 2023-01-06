#pragma once
#include <string>
//默认的北向插件配置，只有标准北向
const std::string northConfigDefault =
    R"(
{
    "norths": [{
            "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"target\",\n validator(value, rootFormData) {\n if (!/^((25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))\\.){3}(25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))(?:[]|\\:([1-9]|[1-9]\\d|[1-9]\\d{2}|[1-9]\\d{3}|[1-5]\\d{4}|6[0-4]\\d{2}|655[0-2]\\d|6553[0-5]))?$/.test(value)) {\n return \"请输入有效ip\";\n }\n },\n },\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[~`!@$%\\^&*=+{}\\[\\]:;\"\"<>,\\?|\\/\\\\]+$/.test(value)) {\n return \"不能包含特殊字符\"\n }\n },\n },\n {\n rule: \"guid\",\n validator(value, rootFormData) {\n if (value.length > 64) {\n return \"字符长度不能超过64位\";\n }\n },\n }\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
            "title": "标准北向",
            "name": "mqtt",
            "leftModel": "list",
            "schema": {
                "properties": {
                    "continueTimeObj": {
                        "properties": {
                            "breakPoint": {
                                "default": false,
                                "type": "boolean",
                                "ui:options": {
                                    "label": "开启",
                                    "width": "15%"
                                },
                                "ui:widget": "el-checkbox"
                            },
                            "continueTime": {
                                "default": 3,
                                "enum": [
                                    0.5,
                                    1,
                                    3,
                                    5,
                                    7
                                ],
                                "enumNames": [
                                    "12小时",
                                    "1天",
                                    "3天",
                                    "5天",
                                    "7天"
                                ],
                                "title": "续传时间",
                                "type": "number",
                                "ui:options": {
                                    "width": "85%"
                                },
                                "ui:widget": "SelectWidget"
                            }
                        },
                        "title": "断点续传：",
                        "type": "object",
                        "ui:order": [
                            "breakPoint",
                            "continueTime"
                        ]
                    },
                    "guid": {
                        "title": "系统标识",
                        "type": "string",
                        "default": "",
                        "ui:options": {
                            "placeholder": "请输入系统标识，不填则自动生成"
                        }
                    },
                    "isStandard": {
                        "default": true,
                        "title": "标准协议",
                        "type": "boolean",
                        "ui:options": {
                            "label": "开启"
                        },
                        "ui:widget": "el-checkbox"
                    },
                    "name": {
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "系统名称",
                        "type": "string",
                        "default": "",
                        "ui:options": {
                            "placeholder": "请输入系统名称"
                        }
                    },
                    "pushIntervalObj": {
                        "properties": {
                            "pushInterval": {
                                "default": 15,
                                "enum": [
                                    5,
                                    10,
                                    15,
                                    20
                                ],
                                "enumNames": [
                                    "5分钟",
                                    "10分钟",
                                    "15分钟",
                                    "20分钟"
                                ],
                                "title": "推送间隔",
                                "type": "number",
                                "ui:options": {
                                    "width": "85%"
                                },
                                "ui:widget": "SelectWidget"
                            },
                            "timingPush": {
                                "default": false,
                                "type": "boolean",
                                "ui:options": {
                                    "label": "开启",
                                    "width": "15%"
                                },
                                "ui:widget": "el-checkbox"
                            }
                        },
                        "title": "定时推送：",
                        "type": "object",
                        "ui:order": [
                            "timingPush",
                            "pushInterval"
                        ]
                    },
                    "target": {
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "北向地址",
                        "type": "string",
                        "default": "",
                        "ui:options": {
                            "placeholder": "请输入上层地址（IP：端口），如：192.168.1.10:9001"
                        }
                    }
                },
                "required": [
                    "target",
                    "name"
                ],
                "type": "object",
                "ui:order": [
                    "target",
                    "name",
                    "guid",
                    "continueTimeObj",
                    "pushIntervalObj",
                    "isStandard"
                ]
            }
        },
        {
            "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n } else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n }\n },\n },\n {\n rule: \"port\",\n validator(value, rootFormData) {\n if (\n Number(value) < 1 ||\n Number(value) > 65535 ||\n /\\D+/.test(value)\n ) {\n return \"请输入1~65535之间的有效端口\";\n }\n },\n },\n {\n rule: \"readCommunityKey\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n }else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return \"不能为中文\";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return \"字符中间不能有空格\";\n } else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:'\",<.>/?]).)+/.test(value)) {\n return \"不能包含特殊字符\";\n }\n },\n },\n {\n rule: \"writeCommunityKey\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n }else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return \"不能为中文\";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return \"字符中间不能有空格\";\n }else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:'\",<.>/?]).)+/.test(value)) {\n return \"不能包含特殊字符\";\n }\n },\n },\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
            "title": "SNMP北向",
            "name": "snmp",
            "leftModel": "toggle",
            "schema": {
                "properties": {
                    "name": {
                        "default": "",
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "系统名称",
                        "type": "string",
                        "ui:options": {
                            "placeholder": "请输入系统名称"
                        }
                    },
                    "oidRule": {
                        "default": 1,
                        "enum": [
                            1, -1
                        ],
                        "enumNames": [
                            "默认OID",
                            "自定义OID"
                        ],
                        "title": "OID规则",
                        "type": "number",
                        "ui:widget": "RadioWidget"
                    },
                    "port": {
                        "default": "161",
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "SNMP端口",
                        "type": "string",
                        "ui:options": {
                            "placeholder": "（1~65535）"
                        }
                    },
                    "protocol": {
                        "default": "snmpV2",
                        "enum": [
                            "snmpV1",
                            "snmpV2"
                        ],
                        "enumNames": [
                            "v1",
                            "v2c"
                        ],
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "SNMP版本",
                        "type": "string"
                    },
                    "readCommunityKey": {
                        "default": "public",
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "读团体名",
                        "type": "string"
                    },
                    "writeCommunityKey": {
                        "default": "private",
                        "err:options": {
                            "required": "不能为空"
                        },
                        "title": "写团体名",
                        "type": "string"
                    },
                    "downloadButton": {
                        "title": "点表文件下载",
                        "type": "string",
                        "ui:widget": "schemaButton",
                        "ui:props": {
                            "type": "download",
                            "text": "下载",
                            "url": "/api/v3/xboard/export",
                            "withProcess":true
                        }
                    },
                    "uploadButton": {
                        "title": "点表文件上传",
                        "type": "string",
                        "ui:hidden": "{{rootFormData.oidRule === 1}}",
                        "ui:widget": "schemaButton",
                        "ui:props": {
                            "type": "upload",
                            "text": "上传",
                            "url": "/api/v3/xboard/import"
                        }
                    }
                },
                "required": [
                    "name",
                    "protocol",
                    "port",
                    "readCommunityKey",
                    "writeCommunityKey"
                ],
                "type": "object",
                "ui:order": [
                    "name",
                    "protocol",
                    "port",
                    "readCommunityKey",
                    "writeCommunityKey",
                    "oidRule",
                    "downloadButton",
                    "uploadButton"
                ]
            }
        }
    ]
}

)";

const std::string schemaDefault = R"(

{
    "base_info_schema": {
        "schema": {
            "type": "object",
            "required": [
                "limit_interval",
                "name",
                "device_id"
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
                "device_id": {
                    "type": "string",
                    "title": "设备编码",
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
                "port"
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
                    "default": "0.0.0.0",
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
