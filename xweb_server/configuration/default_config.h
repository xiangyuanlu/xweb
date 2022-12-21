#pragma once
#include <string>
//默认的北向插件配置，只有标准北向
std::string northConfigDefault =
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
                            "url": "/api/v3/xboard/export"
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