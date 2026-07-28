#pragma once
#include <string>
//默认的北向插件配置，只有标准北向
// ps:默认的文件在north_schema.json，由xweb维护
const std::string northConfigDefault =
    R"(
{
    "norths": [{
        "title": "标准北向",
        "northName": "MqttNorth",
        "protocolName": "mqtt",
        "leftModel": "list",
        "heatbeat": true,
        "version": "1.0.0",
        "detail": false,
        "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"target\",\n validator(value, rootFormData) {\n if (!/^((25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))\\.){3}(25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))(?:[]|\\:([0-9]|[1-9]\\d{1,3}|[1-5]\\d{4}|6[0-5]{2}[0-3][0-5]))?$/.test(value)) {\n return \"请输入有效ip\";\n }\n },\n },\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[~`!@$%\\^&*=+{}\\[\\]:;\"\"<>,\\?|\\/\\\\]+$/.test(value)) {\n return \"不能包含特殊字符\"\n }\n },\n },\n {\n rule: \"guid\",\n validator(value, rootFormData) {\n if (value.length > 64) {\n return \"字符长度不能超过64位\";\n }\n },\n }\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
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
                "protocol": {
                    "default": "mqtt",
                    "ui:hidden": true,
                    "type": "string"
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
                "keepAlive": {
                    "default": 10,
                    "enum": [
                        2,
                        5,
                        10,
                        15
                    ],
                    "enumNames": [
                        "2秒",
                        "5秒",
                        "10秒",
                        "15秒"
                    ],
                    "title": "心跳间隔",
                    "type": "number",
                    "ui:options": {
                        "width": "85%"
                    },
                    "ui:widget": "SelectWidget"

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
                "protocol",
                "guid",
                "continueTimeObj",
                "pushIntervalObj",
                "isStandard",
                "keepAlive"
            ]
        }
    }]
}
)";

const std::string schemaDefault = R"(

{
    "base_info_schema": {
        "schema": {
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
                    "pattern": "^[\u4e00-\u9fa5\\w\\s\\.,\\(\\)#\\$\\*-]+$",
                    "type": "string",
                    "title": "设备编码",
                    "default": "X_DEBUG",
                    "err:pattern": "不能含有特殊字符",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "limit_interval": {
                    "type": "integer",
                    "title": "采集间隔(ms) ",
                    "default": "1000",
                    "exclusiveMinimum": 49,
                    "err:options": {
                        "required": "不能为空",
                        "type": "请输入整数",
                        "exclusiveMinimum": "最小值为50"
                    },
                    "ui:options": {
                        "attrs": {
                            "controls":false
                        }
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
                    "oneOf": [{
                            "required": [
                                "param",
                                "abnormal_value",
                                "spot_count"
                            ],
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
                                    "description": "采集失败的命令次数量或测点数量达到参数值，将推送设备中断状态",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "value_rule": {
                                    "type": "string",
                                    "title": "异常值判断",
                                    "description": "开启异常值判断",
                                    "ui:widget": "el-checkbox",
                                    "ui:options": {
                                        "label": "是否启用",
                                        "true-label": "1",
                                        "false-label": "0"
                                    }
                                },
                                "abnormal_value": {
                                    "pattern": "^(-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)(,-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)*$",
                                    "type": "string",
                                    "title": "异常值",
                                    "description": "采集到的测点值为此处配置的异常值时，将推送设备中断状态",
                                    "default": "-99998",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个或多个数字，数字间用英文逗号隔开",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "spot_count": {
                                    "pattern": "^([1-9]|[1-9]\\d*)$",
                                    "type": "string",
                                    "title": "测点数 ",
                                    "description": "采集到异常值的测点数量达到配置的数据，将推送设备中断状态",
                                    "default": "1",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个正整数",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                }
                            },
                            "type": "object",
                            "title": "连续通信异常次数"
                        },
                        {
                            "required": [
                                "param",
                                "abnormal_value",
                                "spot_count"
                            ],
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
                                    "description": "采集失败的命令次数量或测点数量达到参数值，将推送设备中断状态",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "value_rule": {
                                    "type": "string",
                                    "title": "异常值判断",
                                    "description": "开启异常值判断",
                                    "ui:widget": "el-checkbox",
                                    "ui:options": {
                                        "label": "是否启用",
                                        "true-label": "1",
                                        "false-label": "0"
                                    }
                                },
                                "abnormal_value": {
                                    "pattern": "^(-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)(,-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)*$",
                                    "type": "string",
                                    "title": "异常值",
                                    "description": "采集到的测点值为此处配置的异常值时，将推送设备中断状态",
                                    "default": "-99998",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个或多个数字，数字间用英文逗号隔开",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "spot_count": {
                                    "pattern": "^([1-9]|[1-9]\\d*)$",
                                    "type": "string",
                                    "title": "测点数 ",
                                    "description": "采集到异常值的测点数量达到配置的数据，将推送设备中断状态",
                                    "default": "1",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个正整数",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                }
                            },
                            "type": "object",
                            "title": "连续不回包次数"
                        },
                        {
                            "required": [
                                "param",
                                "abnormal_value",
                                "spot_count"
                            ],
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
                                    "description": "采集失败的命令次数量或测点数量达到参数值，将推送设备中断状态",
                                    "default": "5",
                                    "err:pattern": "必须为一个整数，且在1~100之间",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "value_rule": {
                                    "type": "string",
                                    "title": "异常值判断",
                                    "description": "开启异常值判断",
                                    "ui:widget": "el-checkbox",
                                    "ui:options": {
                                        "label": "是否启用",
                                        "true-label": "1",
                                        "false-label": "0"
                                    }
                                },
                                "abnormal_value": {
                                    "pattern": "^(-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)(,-?(0|[1-9]\\d*)(\\.\\d{0,3}[1-9])?)*$",
                                    "type": "string",
                                    "title": "异常值",
                                    "description": "采集到的测点值为此处配置的异常值时，将推送设备中断状态",
                                    "default": "-99998",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个或多个数字，数字间用英文逗号隔开",
                                    "err:options": {
                                        "required": "不能为空"
                                    }
                                },
                                "spot_count": {
                                    "pattern": "^([1-9]|[1-9]\\d*)$",
                                    "type": "string",
                                    "title": "测点数 ",
                                    "description": "采集到异常值的测点数量达到配置的数据，将推送设备中断状态",
                                    "default": "1",
                                    "ui:hidden": "{{ parentFormData.value_rule === '0' }}",
                                    "err:pattern": "必须为一个正整数",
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
                "timeout",
                "retry_times"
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
                  "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "default" : "", 
                    "err:pattern" : 
                    "非法的IP地址", 
                    "err:options" : {
                        "required" : "不能为空"
                    }
                },
                "port": {
                    "pattern": "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type": "string",
                    "title": "端口",
                    "default": "",
                    "err:pattern": "必须为1到65535之间的数字",
                    "err:options": {
                        "required": "不能为空"
                    }
                },
                "timeout": {
                  "pattern" : "^[1-9][0-9]{1,4}$",
                              "type" : "string",
                                       "title" : "超时时间(ms) ",
                                                 "default" : "5000",
                                                             "err:pattern" : "超时时间可设置范围为10-99999",
                                                                             "err:options" : {
                    "required" : "不能为空"
                  }
                },
                "retry_times": {
                    "pattern": "^[1-9][0-9]{0,2}$",
                              "type" : "string",
                                       "title" : "重试次数 ",
                                                 "default" : "3",
                                                                "description": "通信失败重试次数，excel协议点表中的retry_times字段，如果retry_times在点表和界面均配置，取最大的那个值生效",
                                                             "err:pattern" : "重试次数可设置范围为1-100",
                                                                             "err:options" : {
                    "required" : ""
                  }
                }
            },
            "title": "TCP客户端",
            "type": "object"
        }
        , "tcp_server_schema" : {
          "required" : [ "ip", "port", "timeout" ],
          "properties" : {
            "transfer" : {
              "type" : "string",
              "title" : "通信器",
              "const" : "TcpServerTransfer",
              "default" : "TcpServerTransfer",
              "ui:hidden" : true
            },
            "ip" : {
              "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
              "type" : "string",
              "title" : "IP地址",
              "default" : "",
              "err:pattern" : "非法的IP地址",
              "err:options" : {"required" : "不能为空"}
            },
            "port" : {
              "pattern" : "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
              "type" : "string",
              "title" : "端口",
              "default" : "",
              "err:pattern" : "必须为1到65535之间的数字",
              "err:options" : {"required" : "不能为空"}
            },
            "timeout" : {
              "pattern" : "^[1-9][0-9]{1,}$",
              "type" : "string",
              "title" : "超时时间(ms) ",
              "description" : "超时时间，单位毫秒",
              "default" : "5000",
              "err:pattern" : "超时时间最小为10",
              "err:options" : {"required" : "不能为空"}
            }
          },
          "title" : "TCP服务端",
          "type" : "object"
        },
                                "com_schema"
            : {
              "required" : ["timeout", "retry_times"],
              "properties" : {
                "transfer" : {
                  "type" : "string",
                  "title" : "通信器",
                  "description" : "通信器",
                  "const" : "ComTransfer",
                  "default" : "ComTransfer",
                  "ui:hidden" : true
                },
                "com" : {"enum" : [], "enumNames" : [], "title" : "串口地址"},
                "baudrate" : {
                  "enum" : [ "1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200" ],
                  "enumNames" : [ "1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200" ],
                  "title" : "波特率",
                  "default" : "9600"
                },
                "parity" : {
                  "enum" : [ "None", "Even", "Odd", "Mark", "Space" ],
                  "enumNames" : [ "无校验", "偶校验", "奇校验", "1校验", "0校验" ],
                  "title" : "校验方式",
                  "default" : "None"
                },
                "databits" : {
                  "enum" : [ "5", "6", "7", "8" ],
                  "enumNames" : [ "5", "6", "7", "8" ],
                  "title" : "数据位",
                  "default" : "8"
                },
                "stopbits" : {
                  "enum" : [ "1", "1.5", "2" ],
                  "enumNames" : [ "1", "1.5", "2" ],
                  "title" : "停止位",
                  "default" : "1"
                },
                "flow_control" : {
                  "enum" : [ "None", "RTS/CTS", "XON/XOFF", "DTR/DSR" ],
                  "enumNames" : [ "None", "RTS/CTS", "XON/XOFF", "DTR/DSR" ],
                  "title" : "流控",
                  "default" : "None"
                },
                "timeout" : {
                  "pattern" : "^[1-9][0-9]{1,4}$",
                  "type" : "string",
                  "title" : "超时时间(ms) ",
                  "default" : "5000",
                  "err:pattern" : "超时时间可设置范围为10-99999",
                  "err:options" : {"required" : "不能为空"}
                },
                "retry_times": {
                    "pattern": "^[1-9][0-9]{0,2}$",
                              "type" : "string",
                                       "title" : "重试次数 ",
                                                 "default" : "3",
                                                 "description": "通信失败重试次数，excel协议点表中的retry_times字段，如果retry_times在点表和界面均配置，取最大的那个值生效",
                                                             "err:pattern" : "重试次数可设置范围为1-100",
                                                                             "err:options" : {
                    "required" : ""
                  }
                }
              },
              "type" : "object",
              "title" : "串口"
            },
              "default_schema" : {
                "properties" : {
                  "required" : [],
                  "transfer" : {
                    "type" : "string",
                    "title" : "通信器",
                    "description" : "通信器",
                    "const" : "DefaultTransfer",
                    "default" : "DefaultTransfer",
                    "ui:hidden" : true
                  }
                },
                "type" : "object",
                "title" : "板载IO"
              },
                                 "double_tcp_schema"
            : {
              "required" : [ "ip1", "ip2", "port" ],
              "properties" : {
                "transfer" : {
                  "type" : "string",
                  "title" : "通信器",
                  "const" : "DoubleTcpTransfer",
                  "default" : "DoubleTcpTransfer",
                  "ui:hidden" : true
                },
                "ip1" : {
                  "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                  "type" : "string",
                  "title" : "IP地址1",
                  "default" : "",
                  "err:pattern" : "非法的IP地址",
                  "err:options" : {"required" : "不能为空"}
                },
                "ip2" : {
                  "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                  "type" : "string",
                  "title" : "IP地址2",
                  "default" : "0.0.0.0",
                  "err:pattern" : "非法的IP地址",
                  "err:options" : {"required" : "不能为空"}
                },
                "port" : {
                  "pattern" :
                      "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                  "type" : "string",
                  "title" : "端口",
                  "default" : "102",
                  "err:pattern" : "必须为1到65535之间的数字",
                  "err:options" : {"required" : "不能为空"}
                }
              },
              "title" : "双网TCP客户端",
              "type" : "object"
            },
              "virtual_schema" : {
                "properties" : {
                  "required" : ["com"],
                  "transfer" : {
                    "type" : "string",
                    "title" : "通信器",
                    "description" : "通信器",
                    "const" : "VirtualTransfer",
                    "default" : "VirtualTransfer",
                    "ui:hidden" : true
                  }
                },
                "type" : "object",
                "title" : "虚拟客户端"
              },
             "udp_schema": 
             {
              "required" : [ "ip", "port", "timeout", "retry_times" ],
              "properties" : {
                "transfer" : {
                  "type" : "string",
                  "title" : "通信器",
                  "const" : "UdpTransfer",
                  "default" : "UdpTransfer",
                  "ui:hidden" : true
                },
                "ip" : {
                  "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                  "type" : "string",
                  "title" : "IP地址",
                  "default" : "",
                  "err:pattern" : "非法的IP地址",
                  "err:options" : {"required" : "不能为空"}
                },
                "port" : {
                  "pattern" :
                      "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                  "type" : "string",
                  "title" : "端口",
                  "default" : "161",
                  "err:pattern" : "必须为1到65535之间的数字",
                  "err:options" : {"required" : "不能为空"}
                },
                "timeout" : {
                  "pattern" : "^[1-9][0-9]{1,4}$",
                  "type" : "string",
                  "title" : "超时时间(ms) ",
                  "default" : "5000",
                  "err:pattern" : "超时时间可设置范围为10-99999",
                  "err:options" : {"required" : "不能为空"}
                },
                "retry_times": {
                    "pattern": "^[1-9][0-9]{0,2}$",
                              "type" : "string",
                                       "title" : "重试次数 ",
                                                 "default" : "3",
                                                 "description": "通信失败重试次数，excel协议点表中的retry_times字段，如果retry_times在点表和界面均配置，取最大的那个值生效",
                                                             "err:pattern" : "重试次数可设置范围为1-100",
                                                                             "err:options" : {
                    "required" : ""
                  }
                }
              },
              "title" : "UDP客户端",
              "type" : "object"
            },
            "udp_server_schema" : {
                "required" : [ "port", "timeout" ],
                "properties" : {
                  "transfer" : {
                    "type" : "string",
                    "title" : "通信器",
                    "const" : "UdpServerTransfer",
                    "default" : "UdpServerTransfer",
                    "ui:hidden" : true
                  },
                  "port" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口",
                    "default" : "162",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "timeout" : {
                    "pattern" : "^[1-9][0-9]{1,4}$",
                    "type" : "string",
                    "title" : "超时时间(ms) ",
                    "default" : "5000",
                    "err:pattern" : "超时时间可设置范围为10-99999",
                    "err:options" : {"required" : "不能为空"}
                  }
                },
                "title" : "UDP服务端",
                "type" : "object"
              },
            "lua_udp_server_schema" : {
                "required" : [ "source_ip", "port", "timeout" ],
                "properties" : {
                  "transfer" : {
                    "type" : "string",
                    "title" : "通信器",
                    "const" : "LuaUdpServerTransfer",
                    "default" : "LuaUdpServerTransfer",
                    "ui:hidden" : true
                  },
                  "source_ip" : {
                    "pattern" :
                        "^((2[0-4][0-9]|25[0-5]|[01]?[0-9][0-9]?)\\.){3}(2[0-4][0-9]|25[0-5]|[01]?[0-9][0-9]?)$",
                    "type" : "string",
                    "title" : "发送端源IP地址",
                    "description" :
                        "UDP报文发送端的源IP地址，用于同一监听端口下区分并路由不同设备",
                    "default" : "",
                    "err:pattern" : "非法的IP地址"
                  },
                  "port" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口",
                    "default" : "162",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "timeout" : {
                    "pattern" : "^[1-9][0-9]{1,4}$",
                    "type" : "string",
                    "title" : "超时时间(ms) ",
                    "default" : "5000",
                    "err:pattern" : "超时时间可设置范围为10-99999",
                    "err:options" : {"required" : "不能为空"}
                  }
                },
                "title" : "UDP服务端",
                "type" : "object"
              },
          "iec104_tcp_schema" : {
          "required"
              : [ "ip1", "port1", "addr1", "ip2", "port2", "addr2", "ip3", "port3", "addr3", "ip4", "port4", "addr4" ],
                "properties" : {
                  "transfer" : {
                    "type" : "string",
                    "title" : "通信器",
                    "const" : "IEC104Transfer",
                    "default" : "IEC104Transfer",
                    "ui:hidden" : true
                  },
                  "ip1" : {
                    "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type" : "string",
                    "title" : "IP地址1",
                    "default" : "",
                    "err:pattern" : "非法的IP地址",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "port1" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口1",
                    "default" : "2404",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "addr1" : {
                    "pattern" : "^[0-9]{1,}$",
                    "type" : "string",
                    "title" : "设备1地址",
                    "default" : "1",
                    "err:pattern" : "设备地址必须为10进制数",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "ip2" : {
                    "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type" : "string",
                    "title" : "IP地址2",
                    "default" : "0.0.0.0",
                    "err:pattern" : "非法的IP地址",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "port2" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口2",
                    "default" : "2404",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "addr2" : {
                    "pattern" : "^[0-9]{1,}$",
                    "type" : "string",
                    "title" : "设备2地址",
                    "default" : "1",
                    "err:pattern" : "设备地址必须为10进制数",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "ip3" : {
                    "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type" : "string",
                    "title" : "IP地址3",
                    "default" : "0.0.0.0",
                    "err:pattern" : "非法的IP地址",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "port3" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口3",
                    "default" : "2404",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "addr3" : {
                    "pattern" : "^[0-9]{1,}$",
                    "type" : "string",
                    "title" : "设备3地址",
                    "default" : "1",
                    "err:pattern" : "设备地址必须为10进制数",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "ip4" : {
                    "pattern" : "^((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)$",
                    "type" : "string",
                    "title" : "IP地址4",
                    "default" : "0.0.0.0",
                    "err:pattern" : "非法的IP地址",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "port4" : {
                    "pattern" :
                        "^([1-9][0-9]{0,3}|[1-5][0-9]{4}|6[0-4][0-9]{3}|65[0-4][0-9]{2}|655[0-2][0-9]|6553[0-5])$",
                    "type" : "string",
                    "title" : "端口4",
                    "default" : "2404",
                    "err:pattern" : "必须为1到65535之间的数字",
                    "err:options" : {"required" : "不能为空"}
                  },
                  "addr4" : {
                    "pattern" : "^[0-9]{1,}$",
                    "type" : "string",
                    "title" : "设备4地址",
                    "default" : "1",
                    "err:pattern" : "设备地址必须为10进制数",
                    "err:options" : {"required" : "不能为空"}
                  }
                },
             "title" : "IEC104TCP客户端",
             "type" : "object"
        }
    }
}

)";

const std::string ComIoSelect = R"(
    {
        "AI1": "0",
        "AI2": "0",
        "AI3": "0",
        "AI4": "0",
        "COM1": "1",
        "COM2": "1"
    }
)";

const std::string ConfigSysCom = R"(
    {
    "data": {
        "/dev/ttyS1": "COM1",
        "/dev/ttyS2": "COM2",
        "/dev/ttyS3": "COM3",
        "/dev/ttyS4": "COM4",
        "/dev/ttyS5": "COM5",
        "/dev/ttyS6": "COM6",
        "/dev/ttyS7": "COM7",
        "/dev/ttyS8": "COM8",
        "/dev/ttyS9": "COM9",
        "/dev/ttyS10": "COM10"
    },
    "error_code": "00",
    "error_msg": "Succeed"
}
)";
const std::string ConfigPassthrough = R"(
{
	"data": [
		{
			"com": "ttyS1",
			"port": 21001,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS2",
			"port": 21002,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS3",
			"port": 21003,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS4",
			"port": 21004,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS5",
			"port": 21005,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS6",
			"port": 21006,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS7",
			"port": 21007,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS8",
			"port": 21008,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS9",
			"port": 21009,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS10",
			"port": 21010,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS11",
			"port": 21011,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS12",
			"port": 21012,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS13",
			"port": 21013,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS14",
			"port": 21014,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS15",
			"port": 21015,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS16",
			"port": 21016,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS17",
			"port": 21017,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS18",
			"port": 21018,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS19",
			"port": 21019,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS20",
			"port": 21020,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS21",
			"port": 21021,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS22",
			"port": 21022,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS23",
			"port": 21023,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS24",
			"port": 21024,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS25",
			"port": 21025,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS26",
			"port": 21026,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS27",
			"port": 21027,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS28",
			"port": 21028,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS29",
			"port": 21029,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS30",
			"port": 21030,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS31",
			"port": 21031,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS32",
			"port": 21032,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS33",
			"port": 21033,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		},
		{
			"com": "ttyS34",
			"port": 21034,
			"count": 5,
			"baudrate": 9600,
			"databits": 8,
			"stopbits": 1,
			"timeout": 1000,
			"flow_control": "None",
			"parity": "None",
			"enabled": 0
		}
	],
	"error_code": "00",
	"error_msg": "Succeed"
}
)";
const std::string ConfigIOPassthrough = R"(
{
  "port": 5020,
  "client_count": 5,
  "enabled": 0,
  "connected_ips": [],
  "data": [
    {
      "name": "DI1",
      "modbus_address": 0
    },
    {
      "name": "DI2",
      "modbus_address": 1
    },
    {
      "name": "DI3",
      "modbus_address": 2
    },
    {
      "name": "DI4",
      "modbus_address": 3
    },
    {
      "name": "DI5",
      "modbus_address": 4
    },
    {
      "name": "DI6",
      "modbus_address": 5
    },
    {
      "name": "DI7",
      "modbus_address": 6
    },
    {
      "name": "DI8",
      "modbus_address": 7
    },
    {
      "name": "DO1",
      "modbus_address": 8
    },
    {
      "name": "DO2",
      "modbus_address": 9
    }
  ]
}
)";

const std::string SyncTime = R"(
#!/bin/sh

NTP_SERVER=
LAST_UPDATE=
UPDATE_STATUS=0
AUTO_UPDATE=0
/usr/bin/ntpdate -b $NTP_SERVER && hwclock -uw

)";
