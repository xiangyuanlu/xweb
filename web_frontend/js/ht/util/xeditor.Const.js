/**
 * XEditor常量类
 *
 */
var xe = xe || {};
xe.Const = {
    /*根节点的resouce_id*/
    ROOT_PROJECT: "project_root",
    ROOT_LINK: "link_root",

    /* 设备空间type常量类 对应CI项的 type 属性*/
    CITYPE_PROJECT: 1, /*project_root*/
    CITYPE_DEVICE: 2, /*设备*/
    CITYPE_SPOT: 3, /*测点*/
    CITYPE_SPACE: 5, /*空间*/
    CITYPE_PAGE: 6, /*页面*/
    CITYPE_OPC: 7, /*连接*/
    CITYPE_TEMPLATE: 8, /*模板*/

    LINK_UPDATED: 2, /* 连接 是否已经加载完数据*/

    GROUP_AREA: 1, /* 区域 */
    GROUP_CENTER: 2, /* 数据中心 */
    GROUP_BUILDING: 3, /* 楼栋 */
    GROUP_FLOOR: 4, /* 楼层 */
    GROUP_ROOM: 5, /* 机房 */
    GROUP_ROW: 6, /* 机柜列 */
    GROUP_SITE: 7, /* 机柜位 */
    GROUP_RACK: 8, /* 机柜空间 */
    GROUP_U: 9, /* u位空间 */
    GROUP_BOX: 10, /* 刀箱空间 */
    GROUP_SLOT: 11, /* 插槽位 */
    GROUP_STOREROOM: 51, /* 库房 */

    //设备类型分类
    STYLE_UPS: "2.4.17", //UPS
    STYLE_AC: "2.5.1",  //空调
    STYLE_AC_COMMON: "2.5.12",  //普通空调
    STYLE_WSD: "2.5.14", //TH30温湿度
    STYLE_CABINET_1: "2.2.1", //机柜
    STYLE_CABINET: "2.2.2", //机柜
    STYLE_NET_CABINET: "2.2.3", //机柜
    STYLE_VOLTAMETER: "2.4.18",//电量仪
    STYLE_WKY: "2.4.19",//干式变压器温控仪
    STYLE_XDCZ: "2.4.15",//蓄电池组
    STYLE_CARBONDIOXIDE: "2.7.8",//二氧化碳
    STYLE_HYDROGEN: "2.7.9",//氢气
    STYLE_BATTERY: "2.4.9",//电池
    BATTERY_GROUP: "BatteryGroup", //电池组
    STYLE_DYJXG: "2.4.3", //低压进线柜
    STYLE_CANINETHEAD: "2.4.4",	//列头柜
    STYLE_ACOPTIMIZATION: "2.5.15",	//空调优化器
    STYLE_LOUSHUI: "2.5.13",	//漏水
    STYLE_DYNAMO: "2.4.7", //发电机
    STYLE_POWERSUPPLY: "2.4.14",  //电源
    STYLE_INFRARED: "2.7.4",//红外
    STYLE_CAMERA: "2.7.6",//摄像头
    STYLE_YANGAN: "2.7.2",//烟感
    STYLE_SwitchCabinet: "2.4.10",//开关柜
    STYLE_DistributionCabinet: "2.4.8",//配电柜
    STYLE_DistributionDCCabinet: "2.4.21",//高压直流柜
    STYLE_Transform: "2.4.11",//变压器
    STYLE_WSDCONST: "2.5.20",//恒温恒湿机
    STYLE_EXCHANGESCREEN: "2.4.14",//交流屏
    STYLE_Humidifier: "2.5.17",//加湿器

    //图元色系
    COLOR_LEVEL_1: "#C10000",
    COLOR_LEVEL_2: "#FF5500",
    COLOR_LEVEL_3: "#FFA63B",
    COLOR_LEVEL_4: "#FFDA00",
    COLOR_LEVEL_5: "#FFD392",
    COLOR_NORMAL: "#87C4E2",
    COLOR_NO_MONITOR: "#B2B2B2",

    COLOR_NORMAL_BLACK: "#064F70"
};