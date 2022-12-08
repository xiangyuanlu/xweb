"use strict";

require([
    "i18n!page/north_interface_SNMP/nls/vars",
    "jquery",
    "validationEngineLang",
    "validationEngine",
    "simple_dialog",
    "/api/v2/system/info/env.js",
    "renderTree",
    "util",
    "ajax_service",
    "pointSort",
    "loading",
    "alert_dialog",
], function(
    vars,
    $,
    validationEngineLang_cn,
    validationEngine,
    SimpleDialog,
    env,
    renderTree,
    Util,
    ajaxService,
    pointSort,
    loading,
    alertDialog
) {
    var ITEM_URL = "/api/v2/configs/xbroker/xnorth:list?protocol=snmp"; // 获取北向配置的url
    var NEW_URL = "/api/v2/configs/xbroker/xnorth"; //新建或者修改北向的url
    var EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol="; // 导出点表
    var UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol="; // 上传点表
    var id, ip;
    $.validationEngineLanguage.allRules["id"] = {
        regex: /^[0-9a-zA-Z-]+$/,
        alertText: vars.letter_number,
    };
    Vue.use(ELEMENT);
    var vm = new Vue({
        el: ".SNMP-Main",
        data: {
            i18n: vars,
            disabledButton: false,
            interfaceInfo: {
                // method: "1",
                target: "",
                id: "",
                name: "",
                guid: "",
                protocol: "", // snmpV1、snmpV2或snmpV3
                breakPoint: 0,
                continueTime: 3,
                timingPush: 0,
                pushInterval: 15,
                snmpVersion: "v2c", // snmp版本 1: v1, 2: v2c, 3: v3
                snmpPort: "161",
                readGroupWord: "public",
                writeGroupWord: "private",
                v3Info: {
                    username: "",
                    authProtocol: 0, //0:SHA 1:MD5
                    authPassword: "",
                    confirmAuthPassword: "",
                    privateProtocol: 0, //0:AES 1:DES
                    privatePassword: "",
                    confirmPrivatePassword: "",
                },
                radioOID: 1, //1:默认OID,-1:自定义OID
                uploadFile: null, //上传自定义OID
                isStandard: true,
                // saveDate: 5
            },
            showInformation: true, // 用于标识是否显示tab中的北向配置信息
            allStates: {
                update: false,
                resource: false,
            }, // 判断请求状态
            info: {
                ID: "",
                payload: "",
                name: "-",
                template_uri: "xbroker/xnorth/xnorth_xbt",
            },
            formData: {},
            schema: {},
            customRule: null,
            formProps: {
                labelPosition: "right",
                labelWidth: "160px",
            },
            uploadFaildFlag: false // 上传自定义点表失败标志
        },
        watch: {
            interfaceInfo: function interfaceInfo() {
                interfaceInfo.snmpPort = interfaceInfo.snmpPort.replace(/\D/gi, "");
            },
        },
        computed: {
            disabledButtonStyle: function disabledButtonStyle() {
                return !(this.formData.name && !this.disabledButton);
            },
        },

        // compiled: function compiled() {
        //     getInterfaceInfo(this);
        // },
        methods: {
            formMountedFun: function formMountedFun(formRef, data) {
                getInterfaceInfo(this);
                document
                    .querySelectorAll(".el-select-dropdown__item")
                    .forEach((item) => {
                        item.addEventListener("click", function() {
                            vm.disabledButton = false;
                            vm.uploadFaildFlag = false;
                        });
                    });
            },
            inputPort: function inputPort() {
                vm.interfaceInfo.snmpPort = vm.interfaceInfo.snmpPort.replace(
                    /\D/gi,
                    ""
                );
            },
            confirmSave: function confirmSave() {
                if (vm.interfaceInfo.snmpVersion === "v3" || vm.disabledButtonStyle) {
                    return;
                }
                if ($('.formItemErrorBox').length > 0) {
                    return;
                }
                if (vm.uploadFaildFlag) {
                    return;
                }
                // if ($('#interfaceForm').validationEngine('validate')) {
                saveInterfaceInfo();
                // }
            },
            changeInterface: function changeInterface() {
                //修改原有的北向配置信息会触发保存按钮变蓝可点击
                this.disabledButton = false;
                this.uploadFaildFlag = false;
            },
            downloadOID: function downloadOID() {
                if (vm.interfaceInfo.id) {
                    // 先查进度
                    parent.vm.getStatus(
                        "/api/v3/xboard/export:progress?app=xnorth&protocol=" +
                        vm.interfaceInfo.protocol +
                        "&table=" + (+vm.formData.oidRule === 1 ? "default" : "diy")
                    ).then(function(data) {
                        if (data) {
                            //下载点表文件
                            // parent.vm.loadingInstance.init();
                            parent.vm.progressError = false;
                            var url =
                                EXPORT_URL +
                                vm.interfaceInfo.protocol +
                                "&table=" +
                                (+vm.formData.oidRule === 1 ? "default" : "diy");
                            var xhr = new XMLHttpRequest();
                            xhr.open("GET", url, true);
                            // xhr.timeout = 10000;
                            // xhr.ontimeout = function () {
                            //     SimpleDialog.error(vars.timeout);
                            //     parent.vm.loadingInstance.stopLoading();
                            // };
                            xhr.responseType = "blob";
                            xhr.onload = function() {
                                if (this.readyState === 4) {
                                    if (this.status === 200) {
                                        var blob = this.response;
                                        const blobUrl = window.URL.createObjectURL(blob);
                                        var filename = "metric_map.xlsx";
                                        const a = document.createElement("a");
                                        a.href = blobUrl;
                                        a.style.display = "none";
                                        a.setAttribute("download", filename);
                                        document.body.appendChild(a);
                                        a.click();
                                        a.remove();
                                        // parent.vm.loadingInstance.stopLoading();
                                    } else {
                                        parent.vm.progressError = true;
                                        SimpleDialog.error(vars.downloadFail + this.status);
                                        // parent.vm.loadingInstance.stopLoading();
                                    }
                                }
                            };
                            xhr.send();
                        }
                    });
                }
            },
            uploadOID: function uploadOID() {
                // console.log(this.$els.upload_oid);
                this.$refs.upload_oid.click();
                this.$refs.upload_oid.value = null;
            },
            fileChange: function fileChange(e) {
                parent.vm.loadingInstance.init();
                this.interfaceInfo.uploadFile = e.target.files[0];
                var reader = new FileReader();
                reader.readAsArrayBuffer(e.target.files[0]);
                reader.onloadend = function(e) {
                    $.ajax({
                        url: UPLOAD_URL + vm.interfaceInfo.protocol,
                        type: "post",
                        contentType: "application/octet-stream",
                        data: e.target.result,
                        async: true,
                        processData: false,
                        success: function success(data) {
                            if (data.error_code === "00") {
                                SimpleDialog.success(vars.uploadSuccess);
                                vm.uploadFaildFlag = false;
                            } else {
                                SimpleDialog.error(data.error_msg);
                                vm.uploadFaildFlag = true;
                            }
                            parent.vm.loadingInstance.stopLoading();
                        },
                        error: function error(error) {
                            parent.vm.loadingInstance.stopLoading();
                            SimpleDialog.error(vars.uploadFail);
                            vm.uploadFaildFlag = true;
                        },
                    });
                };
            },
        },
        created: function created() {
            const currentItem = parent.vm.tabList.list.find(function(item) {
                return item.name === "SNMP北向";
            });
            this.schema = currentItem.schema || {};
            this.customRule = new Function(`return ${currentItem.customRule}`)();
            initValidation();
            id = getQueryString("id");
            ip = getQueryString("ip");
            this.disabledButton = true;
            $("#interfaceForm").validationEngine("attach", {
                // 保存时校验
                binded: false,
                scroll: true,
                validationEventTriggers: "keyup blur",
                inlineValidation: false,
                focusFirstField: true,
                promptPosition: "topRight: -20, 5",
                autoPositionUpdate: true,
                fadeDuration: 0.2,
            });
        },
        mounted: function mounted() {
            $(document).on("input", "#interfaceForm", function() {
                vm.disabledButton = false;
                vm.uploadFaildFlag = false;
            });
        },
    });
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
    //根据snmp版本返回相应的查询参数
    function getSnmpVersion(v) {
        switch (v) {
            case "v1":
                return "snmpV1";
            case "v2c":
                return "snmpV2";
            case "v3":
                return "snmpV3";
            case "snmpV1":
                return "v1";
            case "snmpV2":
                return "v2c";
            case "snmpV3":
                return "v3";
            default:
                return "";
        }
    }
    //根据protocol得到相对应的snmp北向配置
    function getInterfaceInfo(vm) {
        $.ajax({
            url: ITEM_URL,
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: true,
            processData: false,
            success: function success(data) {
                if (data.configs[0] && data.error_code === "00") {
                    var payload = "";
                    // var option = "";
                    vm.info.template_uri = "xbroker/xnorth/xnorth_xbt";
                    vm.interfaceInfo.id = data.configs[0].ID;
                    parent.vm.interfaceListSnmp.list[0].id = data.configs[0].ID;
                    payload = data.configs[0].payload;
                    var payloadObj = JSON.parse(payload);
                    var optionObj = JSON.parse(payloadObj.option);
                    // vm.interfaceInfo.name = payloadObj.name;
                    // vm.interfaceInfo.snmpVersion = getSnmpVersion(payloadObj.protocol);
                    // vm.interfaceInfo.snmpPort = optionObj.port;
                    // vm.interfaceInfo.readGroupWord = optionObj.readCommunityKey;
                    // vm.interfaceInfo.writeGroupWord = optionObj.writeCommunityKey;
                    // vm.interfaceInfo.radioOID = optionObj.oidRule;
                    // vm.interfaceInfo.protocol = payloadObj.protocol;
                    vm.formData.name = payloadObj.name;
                    vm.formData.protocol = payloadObj.protocol;
                    parent.vm.interfaceListSnmp.list[0].protocol = payloadObj.protocol;
                    vm.formData.port = optionObj.port + "";
                    vm.formData.readCommunityKey = optionObj.readCommunityKey;
                    vm.formData.writeCommunityKey = optionObj.writeCommunityKey;
                    vm.formData.oidRule = optionObj.oidRule;
                    vm.interfaceInfo.protocol = payloadObj.protocol;
                    vm.disabledButton = true;
                }
            },
            error: function error(_error) {
                SimpleDialog.showBox({
                    boxType: "error",
                    time: 2000,
                    text: vars.getFail,
                });
            },
        });
        $(".saveShow").attr("disabled", true);
    }

    //保存SNMP北向连接配置信息
    function saveInterfaceInfo() {
        // if (!vm.interfaceInfo.id) {
        //   parent.vm.getStatus(
        //     "/api/v2/configs/xbroker/xnorth:progress?protocol=" +
        //       vm.formData.protocol
        //   );
        // }
        parent.vm.loadingInstance.init();
        var data = getParam();
        vm.disabledButton = true;
        $.ajax({
            url: NEW_URL,
            type: vm.interfaceInfo.id ? "PATCH" : "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(data),
            async: true,
            processData: false,
            success: function success(data) {
                if (data && data.error_code == "00") {
                    SimpleDialog.success(vars.saveSuccess);
                    vm.disabledButton = true;
                    getInterfaceInfo(vm);
                } else {
                    parent.vm.renderDetailInfo({
                        main: vars.saveFail +
                            "  " +
                            vars.reason +
                            ": " +
                            vars.errorMsg[data.code],
                        more: data.error,
                    });
                    vm.disabledButton = false;
                }
                parent.vm.loadingInstance.stopLoading();
            },
            error: function error(_error3) {
                vm.disabledButton = false;
                parent.vm.loadingInstance.stopLoading();
                SimpleDialog.showBox({
                    boxType: "error",
                    time: 2000,
                    text: vars.saveFail,
                });
            },
        });
    }
    // 获取参数
    function getParam() {
        vm.formData.readCommunityKey = vm.formData.readCommunityKey.trim();
        vm.formData.writeCommunityKey = vm.formData.writeCommunityKey.trim();
        var param = JSON.parse(JSON.stringify(vm.formData));
        var snmpObj = {
            target: "", // 无关参数，后端设计
            id: vm.interfaceInfo.id,
            protocol: param.protocol,
            enable: true,
            name: param.name,
            guid: "", // 无关参数
            breakPoint: 0, // 无关参数
            continueTime: 3, // 无关参数
            timingPush: 0, // 无关参数
            pushInterval: 15, // 无关参数
            option: JSON.stringify({
                port: Number(param.port),
                oidRule: Number(param.oidRule),
                readCommunityKey: param.readCommunityKey,
                writeCommunityKey: param.writeCommunityKey,
            }),
        };
        vm.info.payload = JSON.stringify(snmpObj);
        return vm.info || {};
    }
    //初始化校验
    function initValidation() {
        $.validationEngineLanguage.allRules["systemName"] = {
            func: function func(field, rules, i, options) {
                var systemName = field.val();
                if (systemName) {
                    if (/^[ ]+$/.test(systemName)) {
                        return false;
                    } else {
                        return true;
                    }
                } else {
                    return false;
                }
            },
            alertText: vars.systemNameRequire,
        };
        $.validationEngineLanguage.allRules["notEmpty"] = {
            func: function func(field, rules, i, options) {
                var value = field.val();
                if (value) {
                    if (/^[ ]+$/.test(value)) {
                        return false;
                    } else {
                        return true;
                    }
                } else {
                    return false;
                }
            },
            alertText: vars.notEmpty,
        };
        $.validationEngineLanguage.allRules["notCN"] = {
            func: function func(field, rules, i, options) {
                var value = field.val();
                if (value) {
                    if (/[\u4e00-\u9fa5]+/g.test(value)) {
                        return false;
                    } else {
                        return true;
                    }
                } else {
                    return false;
                }
            },
            alertText: vars.notCN,
        };
        $.validationEngineLanguage.allRules["port"] = {
            func: function func(field, rules, i, options) {
                var port = field.val();
                if (port) {
                    if (Number(port) > 0 && Number(port) < 65536 && /^\d+$/.test(port)) {
                        return true;
                    } else {
                        return false;
                    }
                } else {
                    return false;
                }
            },
            alertText: vars.invalidatePort,
        };
        $.validationEngineLanguage.allRules["hasEmpty"] = {
            func: function func(field, rules, i, options) {
                var value = field.val();
                if (value) {
                    if (/\w[\s]+\w/g.test(value)) {
                        return false;
                    } else {
                        return true;
                    }
                } else {
                    return false;
                }
            },
            alertText: vars.hasEmpty,
        };
        $.validationEngineLanguage.allRules["authPasswordConfirm"] = {
            func: function func(field, rules, i, options) {
                var value = field.val();
                return value === vm.interfaceInfo.v3Info.authPassword;
            },
            alertText: vars.passwordConfirm,
        };
        $.validationEngineLanguage.allRules["privatePasswordConfirm"] = {
            func: function func(field, rules, i, options) {
                var value = field.val();
                return value === vm.interfaceInfo.v3Info.privatePassword;
            },
            alertText: vars.passwordConfirm,
        };
    }
});