require(
    [
        'vue2',
        'ajax_service',
        'jquery',
        'input_select_box',
        'simple_dialog',
        'i18n!page/link_basic_AU/nls/vars',
        'alert_dialog',
        'validationEngineLang',
        'validationEngine',
        'underscore',
        'zTree'
    ],
    function (Vue, ajaxService, $, inputSelectBox, simpleDialog, i18n, alert_dialog, validationEngineLang_cn, validationEngine, _, zTree) {
        var CONFIG_UI_URL = "/device_template/config_ui.json";
        var GET_DEVICE_INFO_URL = "/api/v3/project/device/info?resource_id="; // 获取设备信息
        var UPDATE_DEVICE_URL = "/api/v3/project/device/update"; // 修改设备信息
        var GET_INFO_URL = "/api/v3/driver/info?device_type="; // 获取驱动模板信息
        var TEST_URL = "/api/v3/project/device/test?resource_id="; // 测试连接


        var newProtocol = function(protocol){
          return  {
                "default": "modbus",
                "encrypt": "false",
                "key": 'protocol',
                "mandatory": "true",
                "public": "true",
                "tip": "",
                "title": vm.i18n.protocolType,
                "validate": "",
                "validate_info": "",
                "value": protocol,
                "value_type": "const"
            }
        };
        var vm = new Vue({
            el: "#app",
            data: function data() {
                return {
                    i18n: i18n,
                    resourceId: "", // 当前设备的resource_id
                    currentInfo: {},
                    configInfo: null, //config_ui.json的配置信息
                    showProtocol: true, // 是否展示协议参数列表
                    connectMethod: {
                        current: "",
                        list: []
                    }, // 连接方式
                    driverTemplateInfo: {}, // 模板数据
                    isCollect: false, // 是否是采集状态
                    saveDisabled: true, // 用于标记保存按钮是否禁用
                    testDisabled: true, // 用于标记测试连接按钮是否禁用
                    ruleTitle: "", // 是否展示通信状态逻辑
                    rule: {
                        current: '',
                        list: []
                    } // 判断依据下拉列表数据
                };
            },
            // 存放驱动模板信息
            mounted: function mounted() {
                this.resourceId = this.getQueryString(decodeURIComponent(window.location.href), "resource_id");
                this.initValidation();
                this.getConfigInfo();
                var _this = this;
                $(document).on("input", "#linkInfo", function () {
                    _this.saveDisabled = false;
                });
                $(document).on('click', '.optionClass', function () {
                    _this.saveDisabled = false;
                });
                $(document).on("change", '.p-ul-result', function(e){
                    $(e.target).attr("data-val", $($(e.target).find("option")[e.target.selectedIndex]).attr("data-val"))
                });
                
                $('.link-add-basic_box').on('change', '[data-key="protocol"]', function () {
                    let protocol = this.dataset.val;
                    // console.log(protocol);
                    window.parent.togglePrivateDevice(protocol === 'virtual');
                });
            },
            watch: {
                isCollect:function isCollect(val){
                    if (val == '1') {
                        // $(".p-base-input").attr("disabled", true);
                        // $(".inputClass").attr("disabled", true);
                        // $(".p-ul-result").attr("disabled", true);
                        this.saveDisabled = true;
                        this.testDisabled = true;
                    } else {
                        // $(".p-base-input").removeAttr("disabled");
                        this.testDisabled = false;
                    }
                }
            },
            methods: {
                // 解析url获取对应的参数
                getQueryString: function getQueryString(url, key) {
                    var reValue = "";
                    var ind = url.indexOf("?");
                    if (ind > 0) {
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
                },
                // 获取配置文件信息
                getConfigInfo: function getConfigInfo() {
                    var _this5 = this;

                    ajaxService.get(CONFIG_UI_URL).then(function (json) {
                        if (json) {
                            _this5.configInfo = json;
                        }
                        _this5.getDeviceInfo();
                    })['catch'](function (err) {
                        simpleDialog.error(i18n.getDataFailed);
                    });
                },
                // 获取对应的驱动模板信息
                getTemplateInfo: function getTemplateInfo() {
                    var _this6 = this;

                    ajaxService.get(GET_INFO_URL + this.currentInfo.device_type).then(function (json) {
                        if (json.error_code === "00") {
                            if (json && json.data) {
                                _this6.driverTemplateInfo = json.data;
                                _this6.driverTemplateInfo.limit_interval = parseInt(_this6.currentInfo.limit_interval);
                                _this6.initDetailInfo();
                            }
                        } else {
                            simpleDialog.error(json.error_msg);
                        }
                    })['catch'](function (err) {
                        simpleDialog.error(i18n.getDataFailed);
                    });
                },
                // 获取当前设备的信息
                getDeviceInfo: function getDeviceInfo() {
                    var _this = this;

                    ajaxService.get(GET_DEVICE_INFO_URL + this.resourceId).then(function (json) {
                        if (json.error_code === "00") {
                            if (json && json.data) {
                                _this.currentInfo = JSON.parse(JSON.stringify(json.data));
                                var x ;
                                for(x=0; x<=30; x++) {
                                    if( _this.currentInfo.transfer.indexOf('/dev/ttyS'+x) > -1){
                                        let str = '/dev/ttyS'+x;
                                        let com = 'COM'+x;
                                        _this.currentInfo.transfer = _this.currentInfo.transfer.replace(str, com);
                                        break;
                                    }
                                }

                                _this.getTemplateInfo();
                            }
                        } else {
                            simpleDialog.error(json.error_msg);
                        }
                    })['catch'](function (err) {
                        simpleDialog.error(i18n.getDataFailed);
                    });
                },
                // 默认初始化第一个
                initDetailInfo: function initDetailInfo() {
                    var _this7 = this;

                    var _this = this;
                    _this.connectMethod.list = [];
                    // 渲染数据
                    var transferArr = this.currentInfo.transfer.split(";");
                    var transferList = formatData(transferArr);
                    // 解析通信参数
                    var transferIndex = _.findIndex(this.configInfo.groups, {
                        id: "transfer"
                    });
                    if (transferIndex > -1) {
                        var transferDialog = _this.configInfo.groups[transferIndex].dialogs;
                        this.driverTemplateInfo.transfer.forEach(function(i){
                                var _index = _.findIndex(transferDialog, {
                                    id: i
                                });
                                _index > -1 ? _this.connectMethod.list.push(transferDialog[_index]) : null;
                            });
                    }
                    if (this.connectMethod.list.length > 0) {
                        this.connectMethod.current = transferList.transfer[0];
                        //
                        var conIndex = _.findIndex(this.connectMethod.list,{
                            id: transferList.transfer[0]
                        });
                        if(conIndex > -1){
                            this.createParam(".connect_param", this.connectMethod.list[conIndex].params);
                            this.renderParam(".connect_param", transferList);
                        }
                        setTimeout(function () {
                            var _updateCurrentDeviceInfo = _this7.updateCurrentDeviceInfo();

                            var protocolParam = _updateCurrentDeviceInfo.protocolParam;
                            var transferParam = _updateCurrentDeviceInfo.transferParam;
                            var statusRuleParam = _updateCurrentDeviceInfo.statusRuleParam;

                            // 设置对应的参数
                            _this7.currentInfo.protocol = protocolParam;
                            _this7.currentInfo.transfer = transferParam;
                            _this7.currentInfo.status_rule = statusRuleParam;
                        }, 0);
                    } else {
                        this.connectMethod.current = '';
                    }
                    // 解析协议参数
                    var protocolIndex = _.findIndex(this.configInfo.groups, {
                        id: "protocol"
                    });
                    if (protocolIndex > -1) {
                        var dialogs = this.configInfo.groups[protocolIndex].dialogs;
                        // 找到对应的参数列表
                        var paramIndex = _.findIndex(dialogs, {
                            id: this.driverTemplateInfo.protocol
                        });
                        var params = paramIndex > -1 ? dialogs[paramIndex].params : [newProtocol(this.driverTemplateInfo.protocol)];
                    }else {
                        params = [newProtocol(this.driverTemplateInfo.protocol)];
                    }
                    if (params.length > 0) {
                        _this.createParam(".protocol-param", params);
                        this.showProtocol = true;
                    } else {
                        this.showProtocol = false;
                    }
                    // 渲染数据
                    var protocolList = formatData(this.currentInfo.protocol.split(";"));
                    this.renderParam(".protocol-param", protocolList);
                    this.isCollect =  this.currentInfo.is_collect;
                    this.saveDisabled = true;
                    function formatData(arr) {
                        var resultList = {};
                        arr.forEach(function (j) {
                            var _arr = j.split("=");
                            resultList[_arr[0]] = [_arr[1]];
                        });
                        return resultList;
                    }
                    // 渲染数据
                    var ruleList = this.currentInfo.status_rule && this.currentInfo.status_rule.length > 0 ? formatData(this.currentInfo.status_rule.split(";")) : [];
                    // 解析通信状态逻辑
                    this.ruleTitle = "";
                    this.rule.list = [];
                    var ruleIndex = _.findIndex(this.configInfo.groups, {
                        id: 'status_rule'
                    });
                    if (ruleIndex > -1) {
                        // 拼接判断依据下拉框的数据源
                        var ruleDialogs = this.configInfo.groups[ruleIndex].dialogs;
                        ruleDialogs.forEach(function (k) {
                            _this7.rule.list.push(k);
                        });
                        this.rule.list = this.configInfo.groups[ruleIndex].dialogs;
                        this.ruleTitle = this.configInfo.groups[ruleIndex].title; // header标题
                        if (this.rule.list.length > 0) {
                            var _index = 0; // 展示下拉列表的哪一项
                            // 数据回显，默认为第一次添加
                            if (ruleList.status_rule && ruleList.status_rule.length > 0) {
                                ruleIndex = _.findIndex(this.rule.list, {
                                    id: ruleList.status_rule[0]
                                });
                                _index = ruleIndex > -1 ? ruleIndex : 0;
                            }
                            this.rule.current = this.rule.list[_index].id; // 当前项的id
                            this.createParam(".status_rule", this.rule.list[_index].params); // 渲染页面
                            // 如果不是第一次添加，则回显数据
                            if(_index > -1){
                                this.renderParam(".status_rule", ruleList);
                            }
                        } else {
                            this.rule.current = '';
                            this.ruleTitle = '';
                        }
                    }
                },
                // 生成通信参数模块的展示项
                createParam: function createParam(el, params, data) {
                    $(el).html('');
                    var param_html = '';
                    var items = '';
                    var label = '';
                    var value_arr = [];
                    if (params && params[0].value != 'V6Interface') {
                        //调整设备地址的位置
                        if (params && params.length > 8) {
                            var middle = params[8];
                            for (var i = 7; i > 2; i--) {
                                params[i + 1] = params[i];
                            }
                            params[3] = middle;
                        }
                    }
                    for (var n = 0; n < params.length; n++) {
                        items = '';
                        label = '';
                        var _validate = this.validation(params[n].key, params[n].validate, params[n].validate_info, params[n].mandatory);
                        /*label*/
                        if (params[n].key != 'transfer') {
                            if (params[n].mandatory) {
                                //为true为必填
                                if (params[n].title == i18n.timeOutTime) {
                                    params[n].title += "(ms)";
                                }
                                label = '<span class="p-base-title">\
                               <i class="not-null">*</i>\
                               <label >' + params[n].title + '</label>\
                               <label class="colon">:</label>\
                           </span>';
                            } else {
                                label = '<span class="p-base-title">\
                                <label >' + params[n].title + '</label>\
                                <label class="colon">:</label>\
                            </span>';
                            }
                        }
                        /*内容框*/
                        if (params[n].value_type == 'const') {
                            if (params[n].key != 'transfer' && params[n].key != 'status_rule') {
                                items = '<span data-key="' + params[n].key + '" class="p-base-span" data-item="items">' + params[n].value + '</span>';
                            }
                        } else if (params[n].value_type == 'edit') {
                            if (params[n].title == i18n.subSystemId) {
                                items = '<input id="subSystemId" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                            } else if (params[n].title == i18n.equipLocation) {
                                items = '<input maxlength="16" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                            } else {
                                items = '<input maxlength="32" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                            }
                        } else if (params[n].value_type == 'map') {
                            if (params[n].value.indexOf("callback=") >= 0) {
                                var fileName = params[n].value.split("/");
                                var options = '';
                                $.ajax({
                                    url: "/device_template/" + fileName[fileName.length - 1],
                                    type: 'GET',
                                    async: false,
                                    contentType: "*/*;charset=UTF-8",
                                    processData: false,
                                    success: function success(data) {
                                        for (var k in data) {
                                            if (params[n]['default'] == data[k]) {
                                                options += '<option data-val="' + data[k] + '" class="select-li" selected="selected">' + data[k] + '</option>';
                                            } else {
                                                options += '<option data-val="' + data[k] + '" class="select-li" >' + data[k] + '</option>';
                                            }
                                        }
                                        items = '<select class="p-ul-result ' + _validate + '" data-val="' + params[n]['default'] + '" data-key="' + params[n].key + '" \
                                                 data-item="items" data-file="' + fileName[fileName.length - 1] + '" >' + options + '</select>';
                                    }
                                });
                            } else {
                                var values = params[n].value.split(",");
                                var options1 = '';
                                var target_value;
                                $.each(values, function (q, value) {
                                    target_value = value.split(":");
                                    if (params[n]['default'] == target_value) {
                                        options += '<option data-val="' + target_value[0] + '"  class="select-li" selected="selected">' + target_value[1] + '</option>';
                                    } else {
                                        options1 += '<option data-val="' + target_value[0] + '" class="select-li">' + target_value[1] + '</option>';
                                    }
                                });
                                items = '<select class="p-ul-result ' + _validate + '" data-key="' + params[n].key + '" \
                                          data-item="items" data-val="' + params[n]['default'] + '">' + options1 + '</select>';
                            }
                        } else if (params[n].value_type == 'list') {
                            var list_value = params[n].value.split(",");
                            var list_options = '';
                            $.each(list_value, function (q, value) {
                                if (params[n]['default'] == value) {
                                    list_options += '<option  class="select-li" data-val="' + value + '" selected="selected">' + value + '</option>';
                                } else {
                                    list_options += '<option  class="select-li" data-val="' + value + '">' + value + '</option>';
                                }
                            });
                            items = '<select class="p-ul-result ' + _validate + '" data-key="' + params[n].key + '" \
                                     data-item="items"  data-val="' + params[n]['default'] + '">' + list_options + '</select>';
                        } else if (params[n].value_type == 'map,edit') {
                            if (params[n].value.indexOf("callback=") >= 0) {
                                var map_fileName = params[n].value.split("/");
                                var inputSelect_map = [];
                                // 串口类型需要从接口动态获取
                                if (params[n].key == 'com') {
                                    $.ajax({
                                        url: "/api/v2/system/comlist",
                                        type: 'GET',
                                        async: false,
                                        contentType: "*/*;charset=UTF-8",
                                        processData: false,
                                        success: function success(data) {
                                            if (data.error_code == '00' && data.data) {
                                                data = data.data;
                                                for (var x in data) {
                                                    inputSelect_map.push({optionsName: data[x], optionsId: x});
                                                }
                                                var parentClass = "inputSelect" + n;
                                                var items1 = '<span class="inputSelect ' + parentClass + '"  data-item="items" data-key="' + params[n].key + '" data-file="' + map_fileName[map_fileName.length - 1] + '"></span>';
                                                var param_html1 = '<div class="p-base-item">' + label + items1 + '</div>';
                                                label = '';
                                                $(el).append(param_html1);
                                                var option_map_json = {
                                                    optionObjs: inputSelect_map,
                                                    parentsDiv: "." + parentClass
                                                };
                                                new inputSelectBox(option_map_json);
                                                $("." + parentClass).find(".inputClass").addClass(_validate);
                                            }
                                        }
                                    });
                                } else {
                                    $.ajax({
                                        url: "/device_template/" + map_fileName[map_fileName.length - 1],
                                        type: 'GET',
                                        async: false,
                                        contentType: "*/*;charset=UTF-8",
                                        processData: false,
                                        cache: false,
                                        success: function success(data) {
                                            for (var x in data) {
                                                inputSelect_map.push({optionsName: data[x], optionsId: x});
                                            }
                                            var parentClass = "inputSelect" + n;
                                            var items1 = '<span class="inputSelect ' + parentClass + '"  data-item="items" data-key="' + params[n].key + '" data-file="' + map_fileName[map_fileName.length - 1] + '"></span>';
                                            var param_html1 = '<div class="p-base-item">' + label + items1 + '</div>';
                                            label = '';
                                            $(el).append(param_html1);
                                            var option_map_json = {
                                                optionObjs: inputSelect_map,
                                                parentsDiv: "." + parentClass
                                            };
                                            new inputSelectBox(option_map_json);
                                            $("." + parentClass).find(".inputClass").addClass(_validate);
                                        }
                                    });
                                }
                            } else {
                                var map_values = params[n].value.split(",");
                                var list_obj = [];
                                $.each(map_values, function (q, value) {
                                    target_value = value.split(":");
                                    list_obj.push({optionsName: target_value[1], optionsId: target_value[0]});
                                });
                                var parentClass = "inputSelect" + n;
                                var items1 = '<span class="inputSelect ' + parentClass + ' "  data-item="items" data-key="' + params[n].key + '"></span>';
                                var param_html1 = '<div class="p-base-item">' + label + items1 + '</div>';
                                label = '';
                                $(el).append(param_html1);
                                var option_map = {
                                    optionObjs: list_obj,
                                    parentsDiv: "." + parentClass
                                };
                                new inputSelectBox(option_map);
                                $("." + parentClass).find(".inputClass").addClass(_validate);
                            }
                        } else if (params[n].value_type == 'list,edit') {
                            var list_value1 = params[n].value.split(",");
                            var list_options1 = [];
                            $.each(list_value1, function (q, value) {
                                list_options1.push({optionsName: value, optionsId: value});
                            });
                            var parentClass_list = "inputSelect" + n;
                            var items_list = '<span class="inputSelect ' + parentClass_list + ' "  data-item="items" data-key="' + params[n].key + '"></span>';
                            var param_html_list = '<div class="p-base-item">' + label + items_list + '</div>';
                            label = '';
                            $(el).append(param_html_list);
                            var option_list = {
                                optionObjs: list_options1,
                                parentsDiv: "." + parentClass_list
                            };
                            new inputSelectBox(option_list);
                            $("." + parentClass_list).find(".inputClass").addClass(_validate).attr({
                                "optionidlabel": params[n]['default'],
                                "value": params[n]['default']
                            });
                        }
                        if (label != '' && items != "" && label != 'undefined' && items != 'undefined') {
                            param_html += '<div class="p-base-item">' + label + items + '</div>';
                        }
                    }
                    $(el).append(param_html);
                    $("#linkInfo").validationEngine('attach', {
                        binded: false,
                        scroll: true,
                        validationEventTriggers: "keyup blur",
                        inlineValidation: false,
                        focusFirstField: true,
                        promptPosition: "topRight: -20, 5",
                        autoPositionUpdate: true,
                        fadeDuration: 0.2
                    });
                    $(el).on('change', 'select', function (e) {
                        $(e.target).attr("data-val", $(e.target).find("option:selected").attr("data-val"));
                    })
                },
                // 渲染已经设置的数据
                renderParam: function renderParam(el, params) {
                    if (params) {
                        var target = $(el).find("[data-item]");
                        var fileName, key, value, value1;
                        /*通信参数*/
                        for (var i = 0; i < target.length; i++) {
                            key = $(target[i]).attr("data-key");
                            fileName = $(target[i]).attr("data-file");
                            if ($(target[i]).hasClass('inputSelect') && params[key] != "undefined" && params[key] != "") {
                                //为下拉输入框
                                // $(target[i]).find(".trangleClass").trigger('click');
                                var optionEl = $(target[i]).find('[data-id="' + params[key] + '"]');
                                // if(optionEl.length > 0){
                                //     optionEl.trigger('click');
                                // }else{
                                    var inputEl = $(target[i]).find(".inputClass");
                                    if(inputEl.length > 0){
                                        inputEl[0].setAttribute('optionidlabel',  params[key]);
                                        inputEl[0].setAttribute('value',  params[key]);
                                        inputEl[0].optionidlabel = params[key];
                                        inputEl[0].value =  params[key];
                                    }
                                // }
                                // $(target[i]).find('[data-id="' + params[key] + '"]').trigger('click');
                            } else if ($(target[i]).hasClass('p-base-span')) {
                                //不可变值
                                $(target[i]).text(params[key]);
                            } else if ($(target[i]).hasClass('p-ul-result') && params[key] != "undefined" && params[key] != "") {
                                //下拉框
                                var options = $(target[i]).find("option");
                                for (var j = 0; j < options.length; j++) {
                                    if (params[key] == $(options[j]).attr("data-val")) {
                                        $(options[j]).attr("selected", "selected");
                                        $(target[i]).attr("data-val", $(options[j]).attr("data-val"));
                                    }
                                }
                            } else if ($(target[i]).hasClass('p-base-input')) {
                                //输入框
                                $(target[i]).attr("value", params[key]);
                            }
                        }
                    }
                },
                // 获取数据
                getFinalParam: function getFinalParam(el, data) {
                    var target = $(el).find("[data-item]");
                    var key, value;
                    var params_arr = [];
                    for (var i = 0; i < target.length; i++) {
                        key = $(target[i]).attr("data-key");
                        if ($(target[i]).hasClass('inputSelect')) {
                            //为下拉输入框
                            value = $(target[i]).find(".inputClass").attr("optionidlabel");
                        } else if ($(target[i]).hasClass('p-base-span')) {
                            //不可变值
                            value = $(target[i]).text();
                        } else if ($(target[i]).hasClass('p-ul-result')) {
                            //下拉框
                            value = $(target[i]).attr("data-val");
                        } else if ($(target[i]).hasClass('p-base-input')) {
                            //输入框
                            if ($(target[i]).attr("data-key") == "addr") {
                                value = parseInt($(target[i]).val());
                                if (value.length == 1) {
                                    value = "0" + value;
                                }
                            } else {
                                value = $(target[i]).val();
                            }
                        }
                        params_arr.push(key + '=' + value);
                    }
                    var result = data ? data + ";" : "";
                    return result + params_arr.join(";");
                },
                // 通信方式改变事件
                changeConnectMethod: function changeConnectMethod() {
                    // 解析通信参数
                    var _index = _.findIndex(this.connectMethod.list, {
                        id: this.connectMethod.current
                    });
                    _index > -1 ? this.createParam(".connect_param", this.connectMethod.list[_index].params) : null;
                },
                changeRule: function changeRule () {
                    // 解析通信参数
                    var _index = _.findIndex(this.rule.list, {
                        id: this.rule.current
                    });
                    _index > -1 ? this.createParam(".status_rule", this.rule.list[_index].params) : null;
                },
                /**
                 * 校验数据的必填项
                 * @param checkArr 被校验的数据的数组
                 * @param dialogs
                 * @returns {boolean}
                 */
                checkRequire: function checkRequire(checkArr, dialogs) {
                    if(!checkArr || checkArr.length == 0){
                        return true;
                    }
                    var result = true;
                    var firstParam = checkArr.shift();
                    // 找到对应的参数列表
                    var _index = _.findIndex(dialogs, {
                        id: firstParam.split("=")[1]
                    });
                    var params = _index > -1 ? dialogs[_index].params : [];
                    for (var i = 0; i < checkArr.length; i++) {
                        var item = checkArr[i];
                        if(item.trim().length == 0){
                            continue ;
                        }
                        var _item = item.split("=");
                        if (_item.length > 1 && _item[1].length == 0) {
                            var _index2 = _.findIndex(params, {
                                key: _item[0]
                            });
                            if (_index2 > -1 && params[_index2].mandatory == "true" && result) {
                                result = false;
                                simpleDialog.warning(i18n.btxbnwk);
                                return;
                            }
                        }
                    }
                    return result;
                },
                // 完成按钮的点击事件
                completeEvent: function completeEvent() {
                    var _this8 = this;

                    // 必填项校验
                    if ($('#linkInfo').validationEngine('validate')) {
                        // 解析协议参数
                        var protocolIndex = _.findIndex(this.configInfo.groups, {
                            id: "protocol"
                        });
                        // 解析通信参数
                        var transferIndex = _.findIndex(this.configInfo.groups, {
                            id: "transfer"
                        });
                        if (transferIndex == -1) {
                            simpleDialog.error(i18n.cjsb);
                            return;
                        }
                        var protocolDialogs = protocolIndex > -1 ? this.configInfo.groups[protocolIndex].dialogs : [{
                            id: this.driverTemplateInfo.protocol,
                            params: [newProtocol(this.driverTemplateInfo.protocol)]
                        }];
                        var transferDialogs = this.configInfo.groups[transferIndex].dialogs;
                        this.updateCurrentDeviceInfo();
                        var checkResult = _this8.checkRequire(_this8.currentInfo.protocol.split(";"), protocolDialogs) && _this8.checkRequire(_this8.currentInfo.transfer.split(";"), transferDialogs);
                        if (!checkResult) {
                            return;
                        }

                        // 拼接参数
                        _this8.currentInfo.resource_id = _this8.resourceId;
                        _this8.currentInfo.limit_interval = parseInt(_this8.currentInfo.limit_interval);
                       var devices = [_this8.currentInfo];
                        // if(_this8.connectMethod.current==="ComTransfer") {
                        //     var tree = parent.parent.vm.$data.linktree;
                        //     var selectedNodes = tree.getSelectedNodes()[0];
                        //     var childrenNodes = selectedNodes.getParentNode().children;
                        //     var transferStr = _this8.currentInfo.transfer;
                        //     var transferArr = transferStr.split(";");
                        //     transferArr.splice(0, 2);
                        //     // console.log(transferArr.join(";"));
                        //     for(var i=0,len=childrenNodes.length;i<len;i++){
                        //         if(childrenNodes[i].resource_id !== _this8.resourceId) {
                        //             devices.push({
                        //                 resource_id: childrenNodes[i].resource_id,
                        //                 transfer:transferArr.join(";")
                        //             })
                        //         }
                        //     }
                        // }

                        var param = {
                            devices: devices
                        };
                        parent && parent.parent && parent.parent.loading.init();
                        ajaxService.post(UPDATE_DEVICE_URL, param).then(function (json) {
                            if (json.error_code === "00") {
                                _this8.saveDisabled = true;
                                _this8.currentInfo.ci_type = 2;
                                parent.parent.vm.addLinkTreeNode(_this8.currentInfo);                             
                                $(window.parent.parent.document.querySelector(".c-alertBox__option-remove")).trigger("click");
                                _this8.getConfigInfo();
                            } else {
                                simpleDialog.error(json.error_msg);
                            }
                            parent && parent.parent && parent.parent.loading.stopLoading();
                        })['catch'](function (err) {
                            simpleDialog.error(i18n.saveFailed);
                            parent && parent.parent && parent.parent.loading.stopLoading();
                        });
                    }
                },
                // 初始化校验
                initValidation: function initValidation() {
                    var re = /^[^~`!@$%\^&*=+{}\[\]:;'"<>,\?|\\]*$/;
                    $.validationEngineLanguage.allRules["normal"] = {
                        'regex': re,
                        'alertText': i18n.tszf
                    };
                    $.validationEngineLanguage.allRules["onlyNumber"] = {
                        'regex': /^[0-9]\d*$/,
                        'alertText': i18n.onlyNumber
                    };
                    // $.validationEngineLanguage.allRules["tszf"] = {
                    //     'regex': /^[^~`!@$%\^&=+{}\[\]:;'"<>,\?|\\]*$/,
                    //     'alertText': i18n.tszf
                    // }
                    $.validationEngineLanguage.allRules["tszf"] = {
                        "func": function func(field, rules, i, options) {
                            var value = field.val();
                            if (value) {
                                if (/((?![_\u4e00-\u9fa5\w\d\s\.,()#$*-]).)+/g.test(value)) {
                                    return false;
                                } else {
                                    return true;
                                }
                            } else {
                                return false;
                            }
                        },
                        "alertText": i18n.tszf
                    };
                    $("#deviceNumber").validationEngine({
                        'validationEventTrigger': 'keyup blur',
                        'scroll': false,
                        'focusFirstField': false
                    });
                },
                /*自定义校验规则
                 * name 校验名称
                 * rule 校验规则正则表达式
                 * info 提示信息
                 * isrequired 是否为必填
                 * */
                validation: function validation(name, rule, info, isrequired) {
                    if (rule != '' && typeof rule != 'undefined' && rule != null) {
                        var _rule = new RegExp(rule);
                        $.validationEngineLanguage.allRules[name] = {
                            'regex': _rule,
                            'alertText': info
                        };
                        if (isrequired == "true") {
                            return "validate[required,custom[" + name + "]]";
                        } else {
                            return "validate[custom[" + name + "]]";
                        }
                    } else {
                        if (isrequired == "true") {
                            return "validate[required]";
                        } else {
                            return null;
                        }
                    }
                },
                //保存当前的数据
                updateCurrentDeviceInfo: function updateCurrentDeviceInfo() {
                    var protocolParam = this.getFinalParam(".protocol-param") || "";
                    var transferParam = this.getFinalParam(".connect_param", 'transfer=' + this.connectMethod.current) || "";
                    var statusRuleParam = this.getFinalParam(".status_rule", 'status_rule=' + this.rule.current) || "";
                    this.currentInfo.protocol = protocolParam;
                    this.currentInfo.transfer = transferParam;
                    this.currentInfo.status_rule = statusRuleParam;
                    return {protocolParam: protocolParam, transferParam: transferParam, statusRuleParam: statusRuleParam};
                },
                // 应用到其他设备
                applyToOtherDevice: function applyToOtherDevice() {
                    if (!this.saveDisabled) {
                        simpleDialog.warning(i18n.infochange);
                        return;
                    }
                    alert_dialog.boardBox({
                        title: i18n.applyto,
                        detail: '<iframe src="../apply_other_link/apply_other_link.html?resid=' + this.resourceId + '"></iframe>',
                        size: [600, 400]
                    });
                },
                testEvent: function testEvent() {
                    ajaxService.get(TEST_URL + this.resourceId).then(function (json) {
                        if (json.error_code == "00") {
                            //0:表示成功；1：表示失败
                            var issuccess = 0;
                            var test = "";
                            var widthAlertDialog = document.body.offsetWidth * 0.9 > 600 ? 600 : document.body.offsetWidth * 0.9;
                            var heightAlertDialog = document.body.offsetHeight * 0.4 > 200 ? 200 : document.body.offsetHeight * 0.4;
                            var size = [widthAlertDialog, heightAlertDialog];
                            if (json && json.data) {
                                for (var i = 0; i < json.data.length; i++) {
                                    if (json.data[i].err_code == "0") {
                                        bg = "color:green";
                                    } else {
                                        bg = "color:red";
                                        issuccess = 1;
                                    }
                                    test += "<div style='height:20px;text-align: left;padding-left:" + parseInt(widthAlertDialog / 4) + "px'" + "><span>" + json.data[i].operate + "</span>\
                            <span>...........................</span>\
                            <span style=" + bg + ">" + json.data[i].err_msg + "</span></div>";
                                }
                                if (issuccess == "1") {
                                    test += "<div style='height:20px;text-align: left;padding-left:" + parseInt(widthAlertDialog / 4) + "px'" + "><span style='color:red'>" + i18n.ljcssb + "</span></div>";
                                } else {
                                    test += "<div style='height:20px;text-align: left;padding-left:" + parseInt(widthAlertDialog / 4) + "px'" + "><span style='color:green'>" + i18n.ljcscg + "</span></div>";
                                }
                            }
                            alert_dialog.confirmBox({
                                title: i18n.ljcs,
                                detail: test,
                                confirm: i18n.qr,
                                size: size
                            });
                        }else{
                            simpleDialog.warning(json.error_msg);
                        }
                    }).catch(function (err) {
                            simpleDialog.error(i18n.ljcssb);
                    });
                }
            }
        });
    });