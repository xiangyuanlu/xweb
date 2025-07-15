/**
 * Created by caijinguo on 2016/5/5.
 */
require(['jquery','tab','i18n!page/link_edit_AU/nls/vars','vue','alert_dialog','simple_dialog'], function($,tab,vars, Vue, alertDialog, simpleDialog){
    var url = decodeURIComponent(window.location.href);//父窗口地址
    var resource_id = getQueryString(url,"resource_id");
    var hasDelete = getQueryString(url, 'hasDelete');
    var is_collect = getQueryString(url, "is_collect");
    var DELETE_DEVICE_URL = "/api/v3/project/device/delete?resource_id=";
    /*解析url获取对应的参数*/
    function getQueryString(url,key) {
        var reValue = "";
        var ind = url.indexOf("?");
        if (ind > -1) {
            var tmp = url.substr(ind + 1).split("&");
            //遍历分解后的键值对
            for (var i = 0; i < tmp.length; i++) {
                //分解一个键值对
                var param = tmp[i].split("=");
                if ((param[0] == key) && (param[1] != "")) {
                    //找到匹配的的键,且值不为空
                    reValue = param[1];
                    break;
                }
            }
        }
        return reValue;
    }
    
    var vm = new Vue({
        el:'.pointButton',
        data:{
            i18n: vars,
            showExportBtn: false,
            showStartCaptureBtn: false,
            showStopCaptureBtn: false,
            showDownloadPackets:false,
            dataCaptrueConfig: {},
            // 采集状态
            is_collect:1,
            showDeleteDeviceBtn : false,
            showSuspend: false,
            suspend: 0,
            activeTabName: vars.ssz,
            disabledExport: false,
            disabledDownload:false,
        },
        ready: function () {
            // if(resource_id && resource_id.indexOf("0_") == 0){
            //     this.getDataCaptrueStatus(resource_id);
            // }
            this.showDeleteDeviceBtn = Boolean(hasDelete) ;
            window.addEventListener('message', (e) => {
                if (vm.activeTabName === vars.sjzb) {
                    const { status, showExportBtn } = JSON.parse(e.data);
                    if (status === 1) {
                        vm.showStartCaptureBtn = false;
                        vm.showStopCaptureBtn = true;
                    } else if (status === 0) {
                        vm.showStartCaptureBtn = true;
                        vm.showStopCaptureBtn = false;
                    }
                    vm.showExportBtn = showExportBtn;
                } else {
                    vm.showStartCaptureBtn = false;
                    vm.showStopCaptureBtn = false;
                    vm.showExportBtn = false;
                    vm.showDownloadPackets = false;
                }
            });
        },
        methods: {
            getCItem: function (resource_id) {
                if(!resource_id){
                    return;
                }
                var _self = this;
                var data = {
                    "where": [{
                        "terms": [{
                            "field": "resource_id",
                            "operator": "eq",
                            "value": resource_id
                        }]
                    }]
                };
                $.ajax({
                    url: "/api/v2/cmdb/resources/items",
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(data),
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            _self.is_collect = data.data.resources[0].attributes.is_collect;
                        }
                    },
                    error: function (err) {
                        simpleDialog.showBox({
                            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                            time: 2000,
                            text: vars.qqcc
                        });
                    }
                });
            },
            // getDataCaptrueStatus: function (resource_id) {
            //     if(!resource_id){
            //         return;
            //     }
            //     var _self = this;
            //     $.ajax({
            //         url: '/api/v2/driver/task?resource_id='+resource_id,
            //         type: "GET",
            //         contentType: "*/*;charset=UTF-8",
            //         async: false,
            //         processData: false,
            //         success: function (data) {
            //             if (data.error_code == "00") {
            //                 _self.dataCaptrueConfig = data.data;
            //             }else{
            //                 simpleDialog.showBox({
            //                     boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
            //                     time: 2000,
            //                     text: data.error_msg
            //                 });
            //             }
            //         },
            //         error: function (err) {
            //             simpleDialog.showBox({
            //                 boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
            //                 time: 2000,
            //                 text: vars.qqcc
            //             });
            //         }
            //     });
            // },
            startDataCaptrue: function () {
                window.frames[0]?.vm.handleStart();
            },
            stopDataCaptrue: function () {
                window.frames[0]?.vm.handleStart();
            },
            exportDataCaptrue: function () {
                // 导出操作
                let _this = this;
                this.disabledExport = true;
                $.ajax({
                    url: "/api/v2/driver/task/export?resource_id="+ resource_id,
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: true,
                    processData: false,
                    success: function (data) {
                        _this.disabledExport = false;
                        if (data.error_code == "00") {
                            window.open(data.data.filename);
                        }else{
                            simpleDialog.showBox({
                                boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                time: 2000,
                                text: data.error_msg
                            });
                        }
                    },
                    error: function (err) {
                        _this.disabledExport = false;
                        simpleDialog.showBox({
                            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                            time: 2000,
                            text: vars.qqcc
                        });
                    }
                });
            },
            deleteDeviceEvent: function(){
                var _self = this;
                alertDialog.confirmBox({
                    title: vars.warning,
                    detail: vars.deletePromt,
                    confirm: vars.comfirm,
                    cancel: vars.cancel,
                    confirmFn: function () {
                        _self.deleteDevice();
                    },
                    cancelFn: function () {
                    
                    }
                });
                

            },
            deleteDevice:function(){
                $.ajax({
                    url: DELETE_DEVICE_URL + resource_id,
                    type: "DELETE",
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            simpleDialog.success(vars.deleteSucceeded);
                            parent.parent &&  parent.parent.vm && parent.vm.refreshLinkTreeNodes();
                        }else{
                            simpleDialog.error(data.error_msg);
                        }
                    },
                    error: function () {
                        simpleDialog.error(vars.operateFailed);
                    }
                });
            },
            // 设置设备状态
            setDeviceStatus: function (e) {
                $.ajax({
                    url: "/api/v3/device/private",
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify({
                        resource_id: resource_id,
                        operate: 'set_error',
                        data: {
                        status: Number(e.target.value) // 0-中断，1-正常
                        }
                    }),
                    success: function (json) {
                        if (json.error_code === "00") {
                            if (json && json.data) {
                                
                            }
                        }
                    }
                })
            },
            // 下载异常收发包
            downloadAbnormalPackets: function() {
                vm.disabledDownload = true;
                let _vm = vm;
                $.ajax({
                    url: '/api/v3/project/device/communication/export',
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: true,
                    processData: false,
                    success: function (data) {
                        _vm.disabledDownload = false;
                        if (data.error_code == "00" && data?.data && data?.data?.filename) {
                            // window.open不能识别下载txt等文件 
                            // 该方法跨域的情况依旧是浏览文件 download失效
                            let a = document.createElement('a');
                            a.style = 'display:none';
                            const urlParts = data.data.filename.split('/');
                            const name = urlParts.pop();
                            a.setAttribute("download", name);
                            a.href = data.data.filename;
                            a.click();
                            document.body.removeChild(a);
                        }else{
                            simpleDialog.error(vars.downloadFailed + data.error_msg);
                        }
                    },
                    error: function (err) {
                        _vm.disabledDownload = false;
                        simpleDialog.error(vars.downloadFailed);
                    }
                });
            }
        }
    });
    //创建tab
    if(resource_id && resource_id.indexOf("0_") == 0){
        //以0_打头的是本系统连接，本系统连接tag为连接参数、实时值、调试连接
        var param = {
            tabNames : [vars.ssz,vars.ljcs,vars.tslj,vars.sjzb, vars.txzltj, vars.gjsz],
            tabContent : [
                {
                    contentType : "url",
                    content :'../link_spot_AU/link_spot.html?resource_id='+resource_id + "&is_collect=" + is_collect
                },
                {
                    contentType : "url",
                    content :'../link_basic_AU/link_basic.html?isEdit=true&isLinkEdit=true&resource_id='+resource_id
                },
                {
                    contentType : "url",
                    content : '../link_test_AU/link_test.html?resource_id='+resource_id
                },
                {
                    contentType : "url",
                    content : '../link_capture_AU/link_capture.html?resource_id='+resource_id
                },
                // 当/page/tools/tools.html配置展示该页面时出现此页面
                {
                    contentType : "url",
                    content : '../link_communicate_quality_AU/link_communicate_quality.html?resource_id='+resource_id
                },
                { // 当 link_basic_AU/link_basic.html 中 协议类型为 虚拟设备时， 此页面出现
                    contentType : "url",
                    content : '../link_advanced/link_advanced.html?resource_id='+resource_id
                }
            ],
            parentsDiv :".p-tab-box",//必填
            tabDirection : "cross" //标签方向，cross横向（默认），column纵
            //tabSkin: ,//皮肤
        };
    }else{
        //非0_打头的为子系统导入的空间，连接，只显示实时值tag
        if(resource_id.indexOf('_') < 0){
            var param = {
                tabNames : [vars.ljcs, vars.ssz],
                tabContent : [
                    {
                        contentType : "url",
                        content :'../link_edit_info/link_edit_info.html?resource_id='+resource_id
                    },
                    {
                        contentType : "url",
                        content :'../link_spot_AU/link_spot.html?resource_id='+resource_id
                    }
                ],
                parentsDiv :".p-tab-box",//必填
                tabDirection : "cross" //标签方向，cross横向（默认），column纵
                //tabSkin: ,//皮肤
            };
        }else{
            var param = {
                tabNames : [vars.ssz],
                tabContent : [
                    {
                        contentType : "url",
                        content :'../link_spot_AU/link_spot.html?resource_id='+resource_id
                    }
                ],
                parentsDiv :".p-tab-box",//必填
                tabDirection : "cross" //标签方向，cross横向（默认），column纵
                //tabSkin: ,//皮肤
            };
        }
    }
    new tab(param);
    $(".pointButton").appendTo($(".c-tab__title"));
    $(".c-tab__title").css("height","50px");
    $(".contShowClass").css("height", "calc(100% - 50px)");

    $(".toTop").click(function(){
        parent.vm.prevLinkTreeNode(resource_id);
    });

    $(".toBottom").click(function(){
        parent.vm.nextLinkTreeNode(resource_id);
    });
    $(".tabName").click(function () {
        vm.activeTabName = $(this).text();
        vm.showExportBtn = false;
        vm.showStopCaptureBtn = false;
        vm.showStartCaptureBtn = false;
        vm.showDownloadPackets = false;
        if(vm.activeTabName === vars.txzltj) {
            vm.showDownloadPackets = true;
        }
    });

    // 暴露给 link_base.js 虚拟设备和link_communicate_quality.html通信质量统计页面显隐控制使用 
    window.togglePrivateDevice = function  (show, number) {
        const index = (number === undefined ? 5 : number);
        let item = $('.tabName').get(index);
        if (show) {
            $(item).show();
        } else {
            $(item).hide();
        }
    }
    window.togglePrivateDevice(false);
    // 复用逻辑
    window.togglePrivateDevice(false, 4);
    var GET_DEVICE_STATUS_URL = "/api/v3/project/device/status?resource_id="; // 获取设备状态
    // 获取当前设备的状态
    function getDeviceStatus() {
        $.ajax({
            url: GET_DEVICE_STATUS_URL + resource_id,
            type: "GET",
            success: function (json) {
                if (json.error_code === "00") {
                    if (json && json.data) {
                        let res = JSON.parse(JSON.stringify(json.data));
                        var status = res&&res[0]&&res[0].status;
                        vm.suspend = status;
                    }
                }
            }
        })
    }
    getDeviceStatus();

    var GET_DEVICE_INFO_URL = "/api/v3/project/device/info?resource_id="; // 获取设备信息
    // 获取当前设备的信息
    function getDeviceInfo() {
        $.ajax({
            url: GET_DEVICE_INFO_URL + resource_id,
            type: "GET",
            success: function (json) {
                if (json.error_code === "00") {
                    if (json && json.data) {
                        let res = JSON.parse(JSON.stringify(json.data));
                        var protocol = getQueryString('?'+res.protocol.replace(';', '&'), 'protocol');
                        // console.log(protocol);
                        window.togglePrivateDevice(protocol === 'virtual');
                        vm.showSuspend = protocol === 'virtual';
                    }
                }
            }
        })
    }
    getDeviceInfo();

    // 获取通信质量统计页面显隐配置
    const CHECK_COMMUNICATION_STATUS = '/api/v3/communication/status' //检测设备是否有正在进行的操作
    function getCommuncateConfig() {
        $.ajax({
            url: CHECK_COMMUNICATION_STATUS,
            type: "GET",
            success: function (data) {
                try {
                    if (data.error_code === "00") {
                        if (data?.status !== undefined) {
                            window.togglePrivateDevice(Boolean(data.status), 4);
                        } else {
                            window.togglePrivateDevice(true, 4);
                        }
                    }
                } catch(err) {
                    console.error(err);
                    window.togglePrivateDevice(true, 4);
                }
            },
            error: function (err) {
                console.error(err);
                window.togglePrivateDevice(true, 4);
            }
        })
    }
    getCommuncateConfig();
});