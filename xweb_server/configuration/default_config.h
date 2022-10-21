#pragma once
#include <string>

std::string northPageDefault = R"(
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