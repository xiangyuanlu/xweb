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
            dataCaptrueConfig: {},
            // 采集状态
            is_collect:1,
            showDeleteDeviceBtn : false,
            showSuspend: false,
            suspend: 0
        },
        ready: function () {
            // if(resource_id && resource_id.indexOf("0_") == 0){
            //     this.getDataCaptrueStatus(resource_id);
            // }
            this.showDeleteDeviceBtn = Boolean(hasDelete) ;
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
                // 获取采集状态
                this.getCItem(resource_id);
                if(this.is_collect == 1){
                    simpleDialog.showBox({
                        boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                        time: 2000,
                        text: vars.tzcjzt
                    });
                    return;
                }
                if(this.dataCaptrueConfig.status == 2){
                    alertDialog.confirmBox({
                        title: vars.warning,
                        detail: vars.startComfirm,
                        confirm: vars.comfirm,
                        cancel: vars.cancel,
                        confirmFn: function () {
                            restartDataCapture();
                        },
                        cancelFn: function () {

                        }
                    });
                } else{
                    restartDataCapture();
                }
                var _self = this;
                function restartDataCapture() {
                    var data = {
                        resource_id:resource_id,
                        file_size:"",
                        commands:"",
                        status:1
                    };
                    if(window.frames[0]){
                        data.file_size = Number(window.frames[0].vm.selectFileSize);
                        data.commands = window.frames[0].vm.tree.treeObj.getCheckedNodes().filter(function (item, index, array) {
                            return item.id != "root";
                        }).map(function (item, index, array) {
                            return item.id.split('_')[1];
                        }).toString();
                    }
                    if(!data.file_size || !data.commands){
                        simpleDialog.showBox({
                            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                            time: 2000,
                            text: vars.csbwz
                        });
                        return;
                    }
                    $.ajax({
                        url: "/api/v2/driver/task",
                        type: "POST",
                        contentType: "*/*;charset=UTF-8",
                        data: JSON.stringify(data),
                        async: true,
                        processData: false,
                        success: function (data) {
                            if (data.error_code == "00") {
                                simpleDialog.showBox({
                                    boxType: 'ok',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                    time: 2000,
                                    text: vars.qdcg
                                });
                                // 启动状态
                                _self.showStartCaptureBtn = false;
                                _self.showStopCaptureBtn = true;
                                _self.showExportBtn = false;
                            }else{
                                simpleDialog.showBox({
                                    boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                    time: 2000,
                                    text: data.error_msg
                                });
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
                }
            },
            stopDataCaptrue: function () {
                var data = {
                    resource_id:resource_id,
                    file_size:"",
                    commands:"",
                    status:0
                };
                if(window.frames[0]){
                    data.file_size = Number(window.frames[0].vm.selectFileSize);
                    data.commands = window.frames[0].vm.tree.treeObj.getCheckedNodes().filter(function (item, index, array) {
                        return item.id != "root";
                    }).map(function (item, index, array) {
                        return item.id.split('_')[1];
                    }).toString();
                }
                if(!data.file_size || !data.commands){
                    simpleDialog.showBox({
                        boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                        time: 2000,
                        text: vars.csbwz
                    });
                    return;
                }
                $.ajax({
                    url: "/api/v2/driver/task",
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(data),
                    async: true,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            simpleDialog.showBox({
                                boxType: 'ok',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                time: 2000,
                                text: vars.tzcg
                            });
                            vm.showStartCaptureBtn = true;
                            vm.showStopCaptureBtn = false;
                            vm.showExportBtn = true;
                        }else{
                            simpleDialog.showBox({
                                boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                time: 2000,
                                text: data.error_msg
                            });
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
            exportDataCaptrue: function () {
                // 导出操作
                $.ajax({
                    url: "/api/v2/driver/task/export?resource_id="+ resource_id,
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: true,
                    processData: false,
                    success: function (data) {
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
            }
        }
    });
    //创建tab
    if(resource_id && resource_id.indexOf("0_") == 0){
        //以0_打头的是本系统连接，本系统连接tag为连接参数、实时值、调试连接
        var param = {
            tabNames : [vars.ssz,vars.ljcs,vars.tslj,vars.sjzb, vars.gjsz],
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

    $(".toTop").click(function(){
        parent.vm.prevLinkTreeNode(resource_id);
    });

    $(".toBottom").click(function(){
        parent.vm.nextLinkTreeNode(resource_id);
    });
    $(".tabName").click(function () {
        vm.showExportBtn = false;
        vm.showStopCaptureBtn = false;
        vm.showStartCaptureBtn = false;
    });

    // 暴露给 link_base.js 虚拟设备使用 
    window.togglePrivateDevice = function  (show) {
        let item = $('.tabName').get(4);
        if (show) {
            $(item).show();
        } else {
            $(item).hide();
        }
    }
    window.togglePrivateDevice(false);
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
});