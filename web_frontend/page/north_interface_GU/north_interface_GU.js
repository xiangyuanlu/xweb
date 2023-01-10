'use strict';

require(['i18n!page/north_interface_GU/nls/vars',
    'vue',
    'jquery',
    'validationEngineLang',
    'validationEngine',
    'simple_dialog',
    '/api/v2/system/info/env.js',
    'renderTree',
    'util',
    'ajax_service',
    'pointSort',
    'loading',
    'alert_dialog'], function (vars, Vue, $, validationEngineLang_cn, validationEngine, SimpleDialog, env, renderTree, Util, ajaxService, pointSort, loading, alertDialog) {
        var ITEM_URL = "/api/v2/configs/xbroker/xnorth/"; // 单项配置的url
        const MAX_TIME = 20 * 24 * 60 * 60 * 1000; // 时间最大值（20天）
        var id, ip;
        $.validationEngineLanguage.allRules["id"] = {
            'regex': /^[0-9a-zA-Z-]+$/,
            'alertText': vars.letter_number
        };
        var vm = new Vue({
            el: ".GU-Main",
            data: {
                i18n: vars,
                disabledButton: false,
                interfaceInfo: {
                    // method: "1",
                    target: "",
                    id: "",
                    name: "",
                    guid: "",
                    breakPoint: 0,
                    continueTime: 3,
                    timingPush: 0,
                    pushInterval: 15,
                    isStandard: true,
                    // saveDate: 5
                },
                showInformation: true, // 用于标识是否显示tab中的北向配置信息
                allStates: {
                    update: false,
                    resource: false
                }, // 判断请求状态
                info: {
                    ID: "",
                    payload: "",
                    name: "-",
                    template_uri: "xbroker/xnorth/xnorth_xbt"
                }
            },
            computed: {
                disabledButtonStyle: function disabledButtonStyle() {
                    return !(!this.disabledButton && this.interfaceInfo.target.length > 0 && this.interfaceInfo.name.length > 0);
                },


            },

            compiled: function compiled() {
                var info = env.PRODUCT;
                var hardware = env.HARDWARE;
                // if (info == "au") {
                //     this.historyValueFlag = true;
                //     this.historyPostType.choice = 1;
                //     if (/rainbow/g.test(hardware)) {
                //         this.rainbow = true;
                //     }
                // }
                var self = this;
                $(document).on('change', 'input[type="checkbox"]', function (ev) {
                    if (ev.target.id && ev.target.id == "link_tree") {
                        self.customDisabledButton = false;
                    } else {
                        self.disabledButton = false;
                    }
                });
            },
            methods: {
                confirmSave: function confirmSave() {
                    if (!$("#interfaceForm").validationEngine("validate")) {
                        return;
                    }
                    if (this.interfaceInfo.id) {
                        setInterfaceInfo(this.interfaceInfo.id);
                    } else {
                        newInterfaceInfo();
                    }
                },
                changeInterface: function changeInterface() {
                    //修改原有的北向配置信息会触发保存按钮变蓝可点击
                    this.disabledButton = false;
                },
                changePushInterval(value) {
                    vm.disabledButton = false;
                },
                changeContinueTime(value) {
                    vm.disabledButton = false;
                }
            },
            ready: function ready() {
                initValidation();
                id = getQueryString("id");
                ip = getQueryString("ip");
                if (id) {
                    getInterfaceInfo(id, this);
                    this.disabledButton = true;
                } else {
                    this.enabledFlag = false; // 新增情况默认推送连接树
                    this.originalEnabledFlag = false;
                }
                $("#interfaceForm").validationEngine('attach', {
                    scroll: true,
                    validationEventTriggers: "keyup blur",
                    inlineValidation: false,
                    focusFirstField: true,
                    promptPosition: "topRight: -20, 5",
                    autoPositionUpdate: true,
                    fadeDuration: 0.2
                });
            }
        });
        // vm.$watch('interfaceInfo.saveDate', (val,oldVal) => {
        //     // 编辑状态 改变断点续传的时间 触发保存按钮变蓝可点击
        //     if (vm.interfaceInfo.id && (val != oldVal)) {
        //         vm.disabledButton = false;
        //     }
        // });
        /**
         * 根据键值key，查找对应的QueryString
         */
        function getQueryString(key) {
            var reValue = "";
            var url = document.URL;
            var ind = url.indexOf("?");

            if (ind > 0) {
                var tmp = url.substr(ind + 1).split("&");
                //遍历分解后的键值对
                for (var i = 0; i < tmp.length; i++) {
                    //分解一个键值对
                    var param = tmp[i].split("=");
                    if (param[0] == key && param[1] != "") {
                        //找到匹配的的键,且值不为空
                        reValue = param[1];
                        break;
                    }
                }
            }

            return reValue;
        }

        //根据ip得到相对应的北向配置
        function getInterfaceInfo(id, vm) {
            $.ajax({
                url: ITEM_URL + id,
                type: "GET",
                contentType: "*/*;charset=UTF-8",
                async: true,
                processData: false,
                success: function success(data) {
                    if (data) {
                        vm.info = data;
                        vm.info.template_uri = "xbroker/xnorth/xnorth_xbt";

                        vm.interfaceInfo = JSON.parse(data.payload);
                        vm.interfaceInfo.id = data.ID;
                        data = JSON.parse(data.payload);

                        vm.interfaceInfo.breakPoint = data.breakPoint;
                        vm.interfaceInfo.continueTime = data.continueTime;
                        vm.interfaceInfo.timingPush = data.timingPush;
                        vm.interfaceInfo.pushInterval = data.pushInterval || 15;
                        vm.interfaceInfo.isStandard = data.isStandard;
                        // vm.interfaceInfo.saveDate= data.saveDate;
                        // TODO:

                        vm.disabledButton = true;
                    }
                }, error: function error(_error) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.getFail
                    });
                }
            });
            $(".saveShow").attr("disabled", true);
        }

        //修改北向配置
        function setInterfaceInfo(id) {
            //遍历已经存在的北向连接信息，如果ip地址和系统名称均相同的连接已经存在，则不能原有的北向配置
            var interfaceLists = parent.vm.interfaceList.list;
            for (var i = 0; i < interfaceLists.length; i++) {
                // 不输入端口号时，后端会默认一个端口号，所以只输入 ip 也要检测是否已存在
                if (i != parent.vm.interfaceList.current &&
                    ((interfaceLists[i].target == vm.interfaceInfo.target && vm.interfaceInfo.target.indexOf(':') > -1) ||
                        vm.interfaceInfo.target.indexOf(':') === -1 && interfaceLists[i].target.indexOf(vm.interfaceInfo.target) > -1
                    )
                ) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.saveConfigFail
                    });
                    return;
                }
            }
            parent.vm.loadingInstance.init();
            vm.disabledButton = true;
            var data = getParam();
            $.ajax({
                url: ITEM_URL + id,
                type: "PATCH",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: true,
                processData: false,
                success: function success(data) {
                    parent.vm.loadingInstance.stopLoading();
                    if (data && data.error_code == "00") {
                        SimpleDialog.showBox({
                            boxType: 'ok',
                            time: 3000,
                            text: vars.saveSuccess
                        });
                        ip = vm.interfaceInfo.target;
                        let config = JSON.parse(data.payload);
                        vm.interfaceInfo.breakPoint = config.breakPoint;
                        vm.interfaceInfo.continueTime = config.continueTime;
                        vm.interfaceInfo.timingPush = config.timingPush;
                        vm.interfaceInfo.pushInterval = config.pushInterval;
                        vm.interfaceInfo.isStandard = config.isStandard;
                        parent.vm.interfaceList.list.splice(parent.vm.interfaceList.current, 1, JSON.parse(JSON.stringify(vm.interfaceInfo)));
                        vm.disabledButton = true;
                        $(".saveShow").attr("disabled", true);
                    } else {
                        // parent.vm.renderDetailInfo({
                        //     main: vars.saveFail + '  ' + vars.reason + ": "+vars.errorMsg[data.code],
                        //     more: data.error
                        // });
                        SimpleDialog.error(vars.saveFail + '  ' + vars.reason + ": " + vars.errorMsg[data.code] + ":" + data.error, MAX_TIME);
                        $(".saveShow").attr("disabled", false);
                        vm.disabledButton = false;
                    }
                }, error: function error(_error2) {
                    vm.disabledButton = false;
                    parent.vm.loadingInstance.stopLoading();
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.saveFail
                    });
                }
            });
        }

        //新增北向连接配置信息
        function newInterfaceInfo() {
            //遍历已经存在的北向连接信息，如果ip地址和系统名称均相同的连接已经存在，则不能新建
            var interfaceLists = parent.vm.interfaceList.list;
            for (var i = 0; i < interfaceLists.length; i++) {
                // 不输入端口号时，后端会默认一个端口号，所以只输入 ip 也要检测是否已存在
                if ((interfaceLists[i].target == vm.interfaceInfo.target && vm.interfaceInfo.target.indexOf(':') > -1) ||
                    vm.interfaceInfo.target.indexOf(':') === -1 && interfaceLists[i].target.indexOf(vm.interfaceInfo.target) > -1
                ) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.saveConfigFail
                    });
                    return;
                }
            }
            parent.vm.loadingInstance.init();
            var data = getParam();
            vm.disabledButton = true;
            $.ajax({
                url: ITEM_URL.slice(0, ITEM_URL.length - 1),
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: true,
                processData: false,
                success: function success(data) {
                    if (data && data.error_code == "00") {
                        SimpleDialog.success(vars.addSuccess);
                        vm.interfaceInfo.id = data.ID;
                        let config = JSON.parse(data.payload);
                        vm.interfaceInfo.breakPoint = config.breakPoint;
                        vm.interfaceInfo.continueTime = config.continueTime;
                        vm.interfaceInfo.timingPush = config.timingPush;
                        vm.interfaceInfo.pushInterval = config.pushInterval;
                        vm.interfaceInfo.guid = config.guid;
                        vm.interfaceInfo.isStandard = config.isStandard;
                        parent.vm.interfaceList.list.push(JSON.parse(JSON.stringify(vm.interfaceInfo)));
                        if (parent.vm.interfaceList.list.length >= 5) {
                            parent.vm.addInterfaceShow = false;
                        } else {
                            parent.vm.addInterfaceShow = true;
                        }
                        parent.vm.interfaceList.current = parent.vm.interfaceList.list.length - 1;
                        vm.disabledButton = true;
                        $(".saveShow").attr("disabled", true);

                    } else {
                        parent.vm.renderDetailInfo({
                            main: vars.addFail + '  ' + vars.reason + ": " + vars.errorMsg[data.code],
                            more: data.error
                        });
                        $(".saveShow").attr("disabled", false);
                        vm.disabledButton = false;
                    }
                    parent.vm.loadingInstance.stopLoading();
                }, error: function error(_error3) {
                    vm.disabledButton = false;
                    parent.vm.loadingInstance.stopLoading();
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.addFail
                    });
                }
            });
        }
        // 获取参数
        function getParam() {
            vm.interfaceInfo.breakPoint = vm.interfaceInfo.breakPoint ? 1 : 0;
            vm.interfaceInfo.timingPush = vm.interfaceInfo.timingPush ? 1 : 0;
            if (vm.interfaceInfo.pushInterval) {
                vm.interfaceInfo.pushInterval = parseInt(vm.interfaceInfo.pushInterval, 10);
            }
            vm.interfaceInfo.continueTime = Number(vm.interfaceInfo.continueTime);
            vm.interfaceInfo.isStandard = !!vm.interfaceInfo.isStandard;
            var param = JSON.parse(JSON.stringify(vm.interfaceInfo));
            vm.info.payload = JSON.stringify(param);
            return vm.info || {};

        }
        //初始化校验
        function initValidation() {
            $.validationEngineLanguage.allRules["ipaddr"] = {
                "func": function func(field, rules, i, options) {
                    var ip = field.val();
                    if (ip && ip.split('.').length == 4) {
                        var ip_one = ip.split('.')[0];
                        var ip_end = ip.split('.')[3];
                        if (Number(ip_one) == 0 || Number(ip_one) == 127 || Number(ip_one) == 255 || Number(ip_end) == 0 || Number(ip_end) == 255) {
                            return false;
                        } else {
                            return true;
                        }
                    } else if (ip.split(':').length > 3) {
                        return true;
                    } else {
                        return false;
                    }

                },
                "alertText": vars.invalidateIp
            };
        }
    });

