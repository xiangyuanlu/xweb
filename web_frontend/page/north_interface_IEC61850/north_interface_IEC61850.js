'use strict';

require(['i18n!page/north_interface_IEC61850/nls/vars',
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
        var ITEM_URL = "/api/v2/configs/xbroker/xnorth:list?protocol=snmp"; // 获取北向配置的url
        var NEW_URL = "/api/v2/configs/xbroker/xnorth" //新建或者修改北向的url
        var EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol=" // 导出点表
        var UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol=" // 上传点表
        var id, ip;
        $.validationEngineLanguage.allRules["id"] = {
            'regex': /^[0-9a-zA-Z-]+$/,
            'alertText': vars.letter_number
        };
        var vm = new Vue({
            el: ".SNMP-Main",
            data: {
                i18n: vars,
                disabledButton: false,
                interfaceInfo: {
                    target: "",
                    id: "",
                    name: "",
                    port: '161',
                    uploadFile: null,   //上传点表文件
                    uploadModelFile: null //上传模型文件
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
            watch: {
                interfaceInfo: function interfaceInfo() {
                    interfaceInfo.port = interfaceInfo.port.replace(/\D/gi,'');
                }
            },
            computed: {
                disabledButtonStyle: function disabledButtonStyle() {
                    return !(this.interfaceInfo.name.length > 0 && !this.disabledButton)
                },


            },

            compiled: function compiled() {
                // getInterfaceInfo(this);
            },
            methods: {
                inputPort: function inputPort() {
                    vm.interfaceInfo.snmpPort = vm.interfaceInfo.snmpPort.replace(/\D/gi,'');
                },
                confirmSave: function confirmSave() {
                    if (!$("#interfaceForm").validationEngine("validate")) {
                        return;
                    }
                    if (vm.interfaceInfo.snmpVersion === 'v3' || vm.disabledButtonStyle) {
                        return
                    }
                    saveInterfaceInfo();
                },
                changeInterface: function changeInterface() {
                    //修改原有的北向配置信息会触发保存按钮变蓝可点击
                    this.disabledButton = false;
                },
                downloadOID: function downloadOID() {
                    //下载点表文件
                    parent.vm.loadingInstance.init();
                    var url = EXPORT_URL + getSnmpVersion(vm.interfaceInfo.snmpVersion) + '&table=' + (vm.interfaceInfo.radioOID === 1 ? 'default' : 'diy');
                    var xhr = new XMLHttpRequest();
                    xhr.open('GET',url, true);
                    xhr.timeout = 10000;
                    xhr.ontimeout = function () {
                        SimpleDialog.error(vars.timeout);
                    };
                    xhr.responseType = 'blob';
                    xhr.onload = function () {
                        if(this.readyState === 4) {
                            if(this.status === 200) {
                                var blob = this.response;
                                const blobUrl = window.URL.createObjectURL(blob);
                                var filename = 'metric_map.xlsx'
                                const a  = document.createElement('a');
                                a.href = blobUrl;
                                a.style.display = 'none';
                                a.setAttribute('download',filename);
                                document.body.appendChild(a);
                                a.click();
                                a.remove();
                                parent.vm.loadingInstance.stopLoading();
                            } else {
                                SimpleDialog.error(vars.downloadFail + this.status)
                            }
                        }
                    }
                    xhr.send();
                },
                uploadOID: function uploadOID() {
                    console.log(this.$els.upload_oid);
                    this.$els.upload_oid.click();
                    this.$els.upload_oid.value = null;
                },
                fileChange: function fileChange(e) {
                    debugger
                    parent.vm.loadingInstance.init();
                    this.interfaceInfo.uploadFile = e.target.files[0];
                    var reader = new FileReader();
                    reader.readAsArrayBuffer(e.target.files[0]);
                    reader.onloadend = function (e){
                        $.ajax({
                            url: UPLOAD_URL + getSnmpVersion(vm.interfaceInfo.snmpVersion),
                            type: 'post',
                            contentType: "application/octet-stream",
                            data: e.target.result,
                            async: true,
                            processData: false,
                            success: function success(data) {
                                if (data.error_code === '00') {
                                    SimpleDialog.success(vars.uploadSuccess);
                                } else {
                                    SimpleDialog.error(data.error_msg);
                                }
                                parent.vm.loadingInstance.stopLoading();
                            },
                            error: function error(error) {
                                parent.vm.loadingInstance.stopLoading();
                                SimpleDialog.error(vars.uploadFail);
                            }
                        })
                    }
                }
            },
            ready: function ready() {
                initValidation();
                id = getQueryString("id");
                ip = getQueryString("ip");
                this.disabledButton = true;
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
        //根据protocol得到相对应的北向配置
        function getInterfaceInfo(vm) {
            $.ajax({
                url: ITEM_URL,
                type: "GET",
                contentType: "*/*;charset=UTF-8",
                async: true,
                processData: false,
                success: function success(data) {
                    if (data && data.error_code === "00") {
                        var payload = "";
                        var option = "";
                        vm.info.template_uri = "xbroker/xnorth/xnorth_xbt";
                        vm.interfaceInfo.id = data.configs[0].ID;
                        payload = data.configs[0].payload;
                        option = payload.substring(payload.indexOf('"option"'),payload.indexOf('}",')+3);
                        payload = payload.replace(option,"");
                        var payloadObj = JSON.parse(payload);
                        var optionObj = JSON.parse(JSON.parse(option.substring(option.indexOf('"{'),option.indexOf('}"')+2)));
                        vm.interfaceInfo.name = payloadObj.name;
                        vm.interfaceInfo.snmpVersion = getSnmpVersion(payloadObj.protocol);
                        vm.interfaceInfo.snmpPort = optionObj.port;
                        vm.interfaceInfo.readGroupWord = optionObj.readCommunityKey;
                        vm.interfaceInfo.writeGroupWord = optionObj.writeCommunityKey;
                        vm.interfaceInfo.radioOID = optionObj.oidRule;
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

        //保存SNMP北向连接配置信息
        function saveInterfaceInfo() {
            parent.vm.loadingInstance.init();
            var data = getParam();
            vm.disabledButton = true;
            $.ajax({
                url: NEW_URL,
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: true,
                processData: false,
                success: function success(data) {
                    if (data && data.error_code == "00") {
                        SimpleDialog.success(vars.saveSuccess);
                        vm.disabledButton = true;

                    } else {
                        parent.vm.renderDetailInfo({
                            main: vars.saveFail + '  ' + vars.reason + ": " + vars.errorMsg[data.code],
                            more: data.error
                        });
                        vm.disabledButton = false;
                    }
                    parent.vm.loadingInstance.stopLoading();
                }, error: function error(_error3) {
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
        // 获取参数
        function getParam() {
            vm.interfaceInfo.readGroupWord = vm.interfaceInfo.readGroupWord.trim();
            vm.interfaceInfo.writeGroupWord = vm.interfaceInfo.writeGroupWord.trim();
            var param = JSON.parse(JSON.stringify(vm.interfaceInfo));
            var snmpObj = {
                "target": param.target,
                "id": param.id,
                "protocol": getSnmpVersion(param.snmpVersion),
                "name": param.name,
                "guid": param.guid,
                "breakPoint": param.breakPoint,
                "continueTime": param.continueTime,
                "timingPush": param.timingPush,
                "pushInterval": param.pushInterval,
                "option": JSON.stringify({
                    port: Number(param.snmpPort),
                    oidRule: Number(param.radioOID),
                    readCommunityKey: param.readGroupWord,
                    writeCommunityKey: param.writeGroupWord
                })
            }
            vm.info.payload = JSON.stringify(snmpObj);
            return vm.info || {};
        }
        //初始化校验
        function initValidation() {
            $.validationEngineLanguage.allRules["systemName"] = {
                "func": function func(field, rules, i, options) {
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
                "alertText": vars.systemNameRequire
            };
            $.validationEngineLanguage.allRules["notEmpty"] = {
                "func": function func(field, rules, i, options) {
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
                "alertText": vars.notEmpty
            };
            $.validationEngineLanguage.allRules["notCN"] = {
                "func": function func(field, rules, i, options) {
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
                "alertText": vars.notCN
            };
            $.validationEngineLanguage.allRules["port"] = {
                "func": function func(field, rules, i, options) {
                    var port = field.val();
                    if (port) {
                        if (Number(port) > 0 && Number(port)< 65536 && /^\d+$/.test(port) ) {
                            return true;
                        } else {
                            return false;
                        }
                    } else {
                        return false;
                    }
                },
                "alertText": vars.invalidatePort
            };
            $.validationEngineLanguage.allRules["hasEmpty"] = {
                "func": function func(field, rules, i, options) {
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
                "alertText": vars.hasEmpty
            };
            $.validationEngineLanguage.allRules["authPasswordConfirm"] = {
                "func": function func(field, rules, i, options) {
                    var value = field.val();
                    return value === vm.interfaceInfo.v3Info.authPassword
                },
                "alertText": vars.passwordConfirm
            };
            $.validationEngineLanguage.allRules["privatePasswordConfirm"] = {
                "func": function func(field, rules, i, options) {
                    var value = field.val();
                    return value === vm.interfaceInfo.v3Info.privatePassword
                },
                "alertText": vars.passwordConfirm
            };
        }
    });

