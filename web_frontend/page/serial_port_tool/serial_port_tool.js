/**
 * created by hb
 */
require(['jquery', 'table', 'alert_dialog', 'i18n!page/serial_port_tool/nls/vars', 'vue', 'simple_dialog', 'validationEngine'], function ($, table, alert_dialog, vars, Vue, simpleDialog, validation) {
    var comTransfer;
    var stringCheck = {};
    var comData;
    var vm = new Vue({
        el: '#serial-port',
        data: {
            i18n: vars,
            com: "",
            stopShow: false,
            basicData: {  //基本数据
                "com": "",
                "baudrate": "",
                "databits": "",
                "stopbits": "",
                "parity": "",
                "flow_control": "",
                "timeout": "",
                "send_code_type": "0",
                "ignore_space": true,
                "recv_code_type": "0",
                "msg": "",
            },
            checkData: {  //校验方式
                "type": "0",
                "start_byte": "1",
                "end_mark": "",
                "parameters": [
                    {},
                    {"code_type": "0", "byte_order": "0"},
                    {"code_type": "0", "byte_order": "0", "byte": "0"},
                    {},
                    {}]
            }
        },
        methods: {
            alertClose: function () {  //关闭窗口
                $("#serial-port-tool-alert").css("display", "none");
            }
            ,
            showAlert: function () {  //显示弹窗
                $("#serial-port-tool-alert").css("display", "block");
            }
            ,
            saveChange: function () {  //保存校验方式
                $("#serial-port-basic-chenck-type").val($(".changeType").find("option:selected").text());
                $("#serial-port-tool-alert").css("display", "none");
            },
            dataSend: function () {  //发送
                if (!$("#content").validationEngine("validate")) {
                    return;
                }
                $("#serial-port-btn-input-send").attr("disabled", "disabled");
                var flag = false;
                for (var i in comData.value) {
                    if (comData.value[i] == this.com) {
                        this.basicData.com = comData.key[i];
                        flag = true;
                        break;
                    }
                }
                if (!flag) {
                    this.basicData.com = this.com;
                }
                var check = {
                    check: {}
                };
                check.check.type = this.checkData.type;
                check.check.start_byte = this.checkData.start_byte;
                check.check.end_mark = this.checkData.end_mark;
                check.check.parameters = this.checkData.parameters[check.check.type];
                var data = $.extend({}, this.basicData, check);
                data = JSON.stringify(data);
                $.ajax({
                    url: "/api/v2/tools/com/msg",
                    type: "POST",
                    contentType: "**/*//*;charset=UTF-8",
                    data: data,
                    async: true,
                    processData: false,
                    success: function (mdata) {  //接收显示
                        if (mdata.error_code == "00") {
                            if (vm.stopShow) {
                                $("#serial-port-btn-input-send").removeAttr("disabled");
                                return;
                            }
                            var html = '';
                            html += mdata.data.send_msg ? '<span style="color: #1fbf14;display: block">' + mdata.data.send_msg + '</span>' : "";
                            html += mdata.data.tips ? '<span style="display: block">' + mdata.data.tips + '</span>' : "";
                            html += mdata.data.recv_msg ? '<span style="color: #118DF1;display: block">' + mdata.data.recv_msg + '</span>' : "";
                            html += '<span style="color: #118DF1;display: block;height: 20px;width: 10px"></span>';
                            $("#serial-port-output-content").append(html);
                            $("#serial-port-output-content").scrollTop(10000);
                            $("#serial-port-btn-input-send").removeAttr("disabled");
                        }
                    },
                    error: function (data) {
                        simpleDialog.showBox({
                            boxType: 'error',
                            time: 2000,
                            text: JSON.parse(data.responseText).error_msg ? JSON.parse(data.responseText).error_msg : vm.i18n.czcw
                        });
                        $("#serial-port-btn-input-send").removeAttr("disabled");
                    }
                });
            },
            clearContent: function () {
                $("#serial-port-output-content").empty();
            }
        }
    });
    fillForm(ComTransfer());
    function ComTransfer() {   //得到串口数据
        var result = []
        $.ajax({
            url: ctx + "/device_template/config_ui.json",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (data) {
                if (data.groups) {
                    for (var i in data.groups) {
                        for (var j in data.groups[i].dialogs) {
                            if (data.groups[i].dialogs[j].id == "ComTransfer") {
                                for (var k in data.groups[i].dialogs[j].params) {
                                    if (data.groups[i].dialogs[j].params[k].key != "transfer" && data.groups[i].dialogs[j].params[k].key != "transfer") {
                                        result.push(data.groups[i].dialogs[j].params[k])
                                    }
                                }
                            }
                        }
                    }
                }
            },
            error: function (data) {
                //console.log(data);
            }
        });
        return result;
    }

    function configSysCom() {  //com映射
        var result;
        $.ajax({
            url: ctx + "/api/v2/system/comlist",  //comlist文件被人修改了，此处改为原来
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (res) {
                if (res.error_code == "00") {
                    var data = res.data;
                    result = data;$.ajax({
                        url: ctx + "/api/v2/system/comlist",  //comlist文件被人修改了，此处改为原来
                        type: "GET",
                        contentType: "*/*;charset=UTF-8",
                        async: false,
                        processData: false,
                        success: function (res) {
                            if (res.error_code == "00") {
                                var data = res.data;
                                result = data;
                                comTransfer = data;
                                comData = splitObject(comTransfer);
                            }
                        },
                        error: function (data) {
                            console.error(data);
                        }
                    });
                    comTransfer = data;
                    comData = splitObject(comTransfer);
                }
            },
            error: function (data) {
                console.error(data);
            }
        });
        return result;
    }

    function splitObject(obj) {
        var key = [];
        var value = [];
        for (var i in obj) {
            key.push(i);
            value.push(obj[i]);
        }
        return {
            "key": key,
            "value": value
        }
    }

    function splitString(str) {
        var key = [];
        var value = [];
        var arr = str.split(",");
        for (var i = 0; i < arr.length; i++) {
            key.push(arr[i].split(":")[0]);
            value.push(arr[i].split(":")[1]);
        }
        return {
            "key": key,
            "value": value
        }
    }

    function fillForm(data) {  //填充表格
        $("#serial-port-basic-chenck-type").val(vm.i18n.wjyfs);
        for (var i in data) {
            if (data[i].key == "baudrate") {
                var html = "";
                var arr = data[i].value.split(",");
                for (var j = 0; j < arr.length; j++) {
                    html += '<option value="' + arr[j] + '">' + arr[j] + '</option>';
                }
                $("#baudrate").append(html);
                stringCheck.baudrate = {};
                stringCheck.baudrate.validate = data[i].validate;
                stringCheck.baudrate.validate_info = data[i].validate_info;
                vm.basicData.baudrate = data[i].default;
            } else if (data[i].key == "parity") {
                var html = "";
                var obj = splitString(data[i].value);
                for (var j = 0; j < obj.key.length; j++) {
                    html += '<option value="' + obj.key[j] + '">' + obj.value[j] + '</option>';
                }
                $("#parity").append(html);
                vm.basicData.parity = data[i].default;
            } else if (data[i].key == "databits") {
                var html = "";
                var arr = data[i].value.split(",");
                for (var j = 0; j < arr.length; j++) {
                    html += '<option value="' + arr[j] + '">' + arr[j] + '</option>';
                }
                $("#databits").append(html);
                vm.basicData.databits = data[i].default;
            } else if (data[i].key == "stopbits") {
                var html = "";
                var arr = data[i].value.split(",");
                for (var j = 0; j < arr.length; j++) {
                    html += '<option value="' + arr[j] + '">' + arr[j] + '</option>';
                }
                $("#stopbits").append(html);
                vm.basicData.stopbits = data[i].default;
            } else if (data[i].key == "flow_control") {
                var html = "";
                var arr = data[i].value.split(",");
                for (var j = 0; j < arr.length; j++) {
                    html += '<option value="' + arr[j] + '">' + arr[j] + '</option>';
                }
                $("#flow_control").append(html);
                vm.basicData.flow_control = data[i].default;
            } else if (data[i].key == "com") {
                stringCheck.com = {};
                stringCheck.com.validate = data[i].validate;
                stringCheck.com.validate_info = data[i].validate_info;
            } else if (data[i].key == "timeout") {
                vm.basicData.timeout = data[i].default;
                stringCheck.timeout = {};
                stringCheck.timeout.validate = data[i].validate;
                stringCheck.timeout.validate_info = data[i].validate_info;
            }
        }
        var html = "";
        var obj = splitObject(configSysCom());
        for (var j = 0; j < obj.key.length; j++) {
            html += '<option value="' + obj.value[j] + '">' + obj.value[j] + '</option>';
        }
        $("#com").append(html);
        if (obj.value && obj.value[0]) {
            vm.com = obj.value[0];
        }
    }

    initValidation();
    /* 初始化校验*/
    function initValidation() {
        $.validationEngineLanguage.allRules["com"] = {
            'regex': stringCheck.com.validate,
            'alertText': stringCheck.com.validate_info
        };
        $.validationEngineLanguage.allRules["baudrate"] = {
            'regex': stringCheck.baudrate.validate,
            'alertText': stringCheck.baudrate.validate_info
        };
        $.validationEngineLanguage.allRules["timeout"] = {
            'regex': stringCheck.timeout.validate,
            'alertText': stringCheck.timeout.validate_info
        };

        $("#content").validationEngine({
            'validationEventTrigger': 'keyup blur',
            'scroll': false,
            'focusFirstField': false,
        });
    }

    $("#serial-port-output-content").height($(window).height() - 670);
    $("#serial-port-output-content").css("max-height", $("#serial-port-output-content").height());
})
;