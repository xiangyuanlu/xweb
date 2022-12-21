'use strict';

require(['i18n!page/equip_add/nls/vars', 'vue2', 'iview', 'iview/locale', 'jquery', 'simple_dialog', 'alert_dialog', 'ajax_service', 'underscore', 'validationEngineLang', 'validationEngine', 'input_select_box'], function (i18n, Vue, iView, locale, $, simpleDialog, AlertDialog, ajaxService, _, validationEngineLang_cn, validationEngine, inputSelectBox) {
    Vue.use(iView, { locale: locale['default'] });
    var GET_GROUP_URL = "/api/v3/driver/groups"; // 获取驱动分组信息
    var CONFIG_UI_URL = "/device_template/config_ui.json";
    var GET_INFO_URL = "/api/v3/driver/info?device_type="; // 获取驱动模板信息
    var NEW_DEVICE_URL = "/api/v3/project/device/new"; // 新增设备
    var GET_DEVICE_URL = "/api/v3/project/device/device_id?size="; //获取默认设备编码
    var comlist;
    var numList = [];
    for (var i = 1; i <= 100; i++) {
        numList.push({ value: i, label: i });
    }

    var DeviceItem = function DeviceItem(obj) {
        if (!obj) {
            return {
                device_type: "",
                name: "",
                protocol: "",
                transfer: "",
                limit_interval: 1000
            };
        }
        var returnObj = {};
        for (var i in obj) {
            returnObj[i] = obj[i];
        }
        return returnObj;
    };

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
                steps: {
                    current: 1,
                    list: [{ value: 1, label: '1' + i18n.chooseEquip }, { value: 2, label: '2' + i18n.baseInfo }]
                }, // 步骤表数据
                groups: [], // 驱动分组信息
                chooseInfo: {
                    device_type: "",
                    desc: ""
                }, // 选择设备中选中的数据
                numberInfo: {
                    select: 1,
                    list: numList
                }, // 设备数量
                keys: [{ value: "1", label: i18n.cabinet }, { value: "2", label: i18n.airConditioner }, { value: "3", label: i18n.powerCabinet }, { value: "4", label: i18n.temperatureHumidity }, { value: "5", label: i18n.waterLeakage }, { value: "6", label: "ups" }], // 常用关键字数据
                searchWord: "", // 输入框的关键字
                showList: false,
                deviceInfo: {
                    list: [],
                    current: 0
                }, // 设备信息
                currentInfo: {},
                smartFillIndex: -1, // 智能填充索引
                configInfo: null, //config_ui.json的配置信息
                showProtocol: true, // 是否展示协议参数列表
                connectMethod: {
                    current: "",
                    list: []
                },
                isSaving: false, // 是否正在保存
                showSelectInfo: true, // 是否展示表头的选择文字
                driverTemplateInfo: {},
            };
        },
        // 存放驱动模板信息
        mounted: function mounted() {
            parent.loading.init();
            this.getGroups();
            this.initEvent();
            this.initValidation();
        },
        computed: {
            // 用于标识是否展示选择设备的页面
            showChoose: function showChoose() {
                return this.steps.current == 1;
            },
            // 是否显示关闭按钮
            showCloseIcon: function showCloseIcon() {
                return this.searchWord.trim().length > 0;
            },
            // 用于展示的可选择的设备列表
            showListData: function showListData() {
                var _this2 = this;

                if (this.searchWord.trim().length > 0) {
                    return this.groups.filter(function (i) {
                        return i.desc.toLocaleLowerCase().indexOf(_this2.searchWord.toLocaleLowerCase()) > -1;
                    });
                }
                return this.groups;
            },
            // 是否展示智能填充
            showSmartButton: function showSmartButton() {
                return this.numberInfo.select > 1;
            }
        },
        watch: {
            'numberInfo.select': function numberInfoSelect(val) {
                this.deviceInfo.current = 0;
                this.deviceInfo.list = [];
            }
        },
        methods: {
            initEvent: function initEvent() {
                $(".ivu-icon-close").on('click', this.clearChoose);
            },
            // 获取驱动分组信息
            getGroups: function getGroups() {
                var _this3 = this;

                ajaxService.get(GET_GROUP_URL).then(function (json) {
                    if (json.error_code === "00") {
                        if (json && json.data) {
                            _this3.groups = json.data.groups;
                        }
                    } else {
                        simpleDialog.error(json.error_msg);
                    }
                    parent.loading.stopLoading();
                })['catch'](function (err) {
                    simpleDialog.error(i18n.getDataFailed);
                    parent.loading.stopLoading();
                });
            },
            // 常用关键字搜索的点击事件
            searchDevice: function searchDevice(key) {
                this.searchWord = key;
                this.showList = true;
            },
            // 下拉列表的单项点击事件
            chooseItem: function chooseItem(data) {
                this.searchWord = data.desc;
                this.showList = false;
                this.chooseInfo = data;
            },
            // 选择设备-清除已选按钮的点击事件
            clearChoose: function clearChoose() {
                this.searchWord = "";
                this.chooseInfo = {
                    device_type: "",
                    desc: ""
                };
                this.driverTemplateInfo = {};
                this.showList = false;
            },
            // 设置选择设备的设备列表展示的状态
            setListStatus: function setListStatus(status) {
                var _this4 = this;

                setTimeout(function () {
                    _this4.showList = status ? Boolean(status) : false;
                }, 200);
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
                    parent.loading.stopLoading();
                });
            },
            // 获取对应的驱动模板信息
            getDeviceInfo: function getDeviceInfo() {
                var _this6 = this;

                parent.loading.init();
                ajaxService.get(GET_INFO_URL + this.chooseInfo.device_type).then(function (json) {
                    if (json.error_code === "00") {
                        if (json && json.data) {
                            _this6.driverTemplateInfo = json.data;
                            var defaultObj = {
                                device_type: _this6.driverTemplateInfo.device_type,
                                name: _this6.driverTemplateInfo.name,
                                protocol: 'protocol=' + _this6.driverTemplateInfo.protocol,
                                transfer: 'transfer=' + _this6.driverTemplateInfo.transfer[0],
                                limit_interval: parseInt(_this6.driverTemplateInfo.limit_interval)
                            };
                            for (var i = 0; i < _this6.numberInfo.select; i++) {
                                _this6.deviceInfo.list[i] = DeviceItem(defaultObj);
                            }
                            // setTimeout(function() {
                                _this6.getResourceId();
                            // },0);
                            // _this6.initDetailInfo();
                        }
                    } else {
                        simpleDialog.error(json.error_msg);
                    }
                    parent.loading.stopLoading();
                })['catch'](function (err) {
                    simpleDialog.error(i18n.getDataFailed);
                    parent.loading.stopLoading();
                });
            },
            // 获取默认设备编码
            getResourceId: function getResourceId() {
                var _this = this;
                ajaxService.get(GET_DEVICE_URL + _this.deviceInfo.list.length).then(function(json) {
                    if (json.error_code === "00") {
                        if(json && json.data) {
                            json.data.device_ids.forEach(function(item,index) {
                                _this.deviceInfo.list[index].device_id = item;
                            })
                            _this.initDetailInfo();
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
                this.connectMethod.list = [];
                // 解析通信参数
                var transferIndex = _.findIndex(this.configInfo.groups, {
                    id: "transfer"
                });
                if (transferIndex > -1) {
                    var transferDialog = _this.configInfo.groups[transferIndex].dialogs;
                    this.driverTemplateInfo.transfer.forEach(function (i) {
                        var _index = _.findIndex(transferDialog, {
                            id: i
                        });
                        _index > -1 ? _this.connectMethod.list.push(transferDialog[_index]) : null;
                    });
                }
                if (this.connectMethod.list.length > 0) {
                    this.createParam(".connect_param", this.connectMethod.list[0].params);
                    this.connectMethod.current = this.connectMethod.list[0].id;
                    setTimeout(function () {
                        var _updateCurrentDeviceInfo = _this7.updateCurrentDeviceInfo();

                        var protocolParam = _updateCurrentDeviceInfo.protocolParam;
                        var transferParam = _updateCurrentDeviceInfo.transferParam;

                        // 将每一个都默认为此
                        _this7.deviceInfo.list.map(function (i) {
                            i.protocol = protocolParam;
                            i.transfer = transferParam;
                        });
                        _this7.currentInfo =  _this7.deviceInfo.list[0];
                    }, 0);
                } else {
                    this.connectMethod.current = '';
                }

                // 解析协议参数
                var protocolIndex = _.findIndex(this.configInfo.groups, {
                    id: "protocol"
                });
                var params = [];
                if (protocolIndex > -1) {
                    var dialogs = this.configInfo.groups[protocolIndex].dialogs;
                    // 找到对应的参数列表
                    var paramIndex = _.findIndex(dialogs, {
                        id: this.driverTemplateInfo.protocol
                    });
                    params =  paramIndex > -1 ? dialogs[paramIndex].params : [newProtocol(this.driverTemplateInfo.protocol)];
                } else {
                    params = [newProtocol(this.driverTemplateInfo.protocol)];
                }
                if (params.length > 0) {
                    this.createParam(".protocol-param", params);
                    this.showProtocol = true;
                } else {
                    this.showProtocol = false;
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
                        if (params[n].key != 'transfer') {
                            items = '<span data-key="' + params[n].key + '" class="p-base-span" data-item="items">' + params[n].value + '</span>';
                        }
                    } else if (params[n].value_type == 'edit') {
                        if (params[n].title == i18n.subSystemId) {
                            items = '<input id="subSystemId" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                        } else if (params[n].title == i18n.equipLocation) {
                            items = '<input maxlength="16" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                        } else {
                            items = '<input maxlength="32" class="p-base-input ' + _validate + '" type="text" data-key="' + params[n].key + '" data-item="items" value="' + params[n]['default'] + '">';
                            if (params[n].key === 'concurrency') {
                                items += '<i title="' + params[n].tip + '" class="fa fa-question-circle-o fa-2x prompt-tips"></i>';
                            }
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
                                    options += '<option data-val="' + target_value[0] + '"  class="select-li">' + target_value[1] + '</option>';
                                } else {
                                    options1 += '<option data-val="' + target_value[0] + '" class="select-li">' + target_value[1] + '</option>';
                                }
                            });
                            items = '<select autocomplete="off" class="p-ul-result my-select"' + _validate + '" data-key="' + params[n].key + '" \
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
                                            comlist = data;
                                            for (var x in data) {
                                                inputSelect_map.push({ optionsName: data[x], optionsId: x });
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
                                            inputSelect_map.push({ optionsName: data[x], optionsId: x });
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
                                list_obj.push({ optionsName: target_value[1], optionsId: target_value[0] });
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
                            list_options1.push({ optionsName: value, optionsId: value });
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
                
                // $(el).find('.my-select option:nth-child(2)').attr('selected', true);
                $("#linkInfo").validationEngine('attach', {
                    // 保存时校验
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
                            $(target[i]).find(".trangleClass").trigger('click');
                            $(target[i]).find('[data-id="' + params[key] + '"]').trigger('click');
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
                            $(target[i]).val(params[key]);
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
            // 上一步/下一步的点击事件
            changeStepsEvent: function changeStepsEvent() {
                if (this.steps.current == 1) {
                    this.showSelectInfo = false;
                    if (!this.chooseInfo || this.chooseInfo.device_type.length == 0) {
                        simpleDialog.warning(i18n.wxzsb);
                        return;
                    }
                    this.steps.current++;
                    this.deviceInfo.list = [];
                    for (var i = 0; i < this.numberInfo.select; i++) {
                        this.deviceInfo.list.push(DeviceItem());
                    }
                    this.getConfigInfo();
                } else {
                    this.steps.current--;
                    this.showSelectInfo = true;
                }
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
            checkRequireBaseInfo: function(arr) {
                const result = arr.some(function(item) {
                    if(item.length === 0 || /^[\s]+$/.test(item)) {
                        simpleDialog.warning(i18n.btxbnwk);
                        return true
                    } else {
                        return false
                    }
                });
                return !result;
            },
            checkDeviceId: function(id) {
                if (/((?![_\u4e00-\u9fa5\w\d\s\.,()#$*-]).)+/g.test(id)) {
                    simpleDialog.warning('设备编码不能含有特殊字符');
                    return true
                }else if(id.length > 64) {
                    simpleDialog.warning('设备编码字符长度不能超过64位');
                    return true
                } else {
                    return false
                }
            },
            // 完成按钮的点击事件
            completeEvent: function completeEvent() {
                var _this8 = this;
                if(this.isSaving){
                    return;
                }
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
                    // 校验每一个必填项是否都已经输入完成
                    var checkResult = this.deviceInfo.list.every(function (j) {
                        return _this8.checkRequireBaseInfo([j.name, j.device_id, j.limit_interval]) && _this8.checkRequire(j.protocol.split(";"), protocolDialogs) && _this8.checkRequire(j.transfer.split(";"), transferDialogs);
                    });
                    if (!checkResult) {
                        return;
                    }
                    var checkIdTSZF = this.deviceInfo.list.some(item => {
                       return _this8.checkDeviceId(item.device_id);
                    });
                    if (checkIdTSZF) {
                        return;
                    }
                    // 检查是否批量新建设备的设备编码重复
                    var checkRepeatId = (function(arr) {
                        var deviceIds = arr.map(item => item["device_id"]);
                        var deviceIdSet = new Set(deviceIds);
                        return deviceIdSet.size === deviceIds.length    //true:没有重复的
                    })(_this8.deviceInfo.list);
                    if(!checkRepeatId) {
                        simpleDialog.error(i18n.deviceIdRepeat);
                        return
                    }
                    this.isSaving = true;
                    this.deviceInfo.list.forEach(function(l){
                        l.limit_interval = parseInt(l.limit_interval);
                        l.status_rule= "status_rule=1;param=5";
                    });
                    // 获取当前的com
                    var curCom = this.deviceInfo.list[0].transfer.split(";")[1];
                    var currCom = curCom.split("=")[1]
                    // console.log(comlist[currCom]);
                    // 拼接参数
                    var devices = this.deviceInfo.list;
                    // if(this.connectMethod.current==="ComTransfer") {
                    //     var tree = parent.vm.$data.linktree;
                    //     var selectedNodes = tree.getSelectedNodes()[0];
                    //     var childrenNodes;
                    //     if(selectedNodes.title === "串口") { // 选择的是串口
                    //         var comGourp = selectedNodes.children.filter(function (item) {
                    //             return item.name === comlist[currCom];
                    //         });
                    //         if(comGourp.length > 0){
                    //             var childrenNodes = comGourp[0].children;
                    //         }
                    //         if(comGourp.length > 0){
                    //             childrenNodes = comGourp[0].children;
                    //         }
                    //     }else if (selectedNodes.title.indexOf('COM')>-1){ // 选择的是COM
                    //         childrenNodes = selectedNodes.children;
                    //     }else { // 选择的是监控系统
                    //         var comChildren = selectedNodes.children.filter(function (item) {
                    //             return item.title === "串口";
                    //         });
                    //         var comGourp = comChildren[0].children.filter(function (item) {
                    //             return item.name === comlist[currCom];
                    //         });
                    //         if(comGourp.length > 0){
                    //            childrenNodes = comGourp[0].children;
                    //         }
                    //     }
                    //     var transferStr = this.deviceInfo.list[0].transfer;
                    //     var transferArr = transferStr.split(";");
                    //     transferArr.splice(0, 2);
                    //     if(childrenNodes) {
                    //         for(var i=0,len=childrenNodes.length;i<len;i++){
                    //             if(childrenNodes[i].resource_id !== _this8.resourceId) {
                    //                 devices.push({
                    //                     resource_id: childrenNodes[i].resource_id,
                    //                     transfer:transferArr.join(";")
                    //                 })
                    //             }
                    //         }
                    //     }
                    // }
                    var param = {
                        devices: devices
                    };
                    ajaxService.post(NEW_DEVICE_URL, param, 20000).then(function (json) {
                        if (json.error_code === "00") {
                            simpleDialog.success(i18n.cjcg);
                            setTimeout(function(){
                                _this8.cancelEvent();
                                _this8.isSaving = false;
                            }, 2000);
                        } else {
                            simpleDialog.error(json.error_msg);
                            _this8.isSaving = false;
                        }
                    })['catch'](function (err) {
                        simpleDialog.error(i18n.cjsb);
                        _this8.isSaving = false;
                    });
                }
            },
            // 取消按钮的点击事件
            cancelEvent: function cancelEvent() {
                parent.vm.refreshLinkTreeNodes();
                this.steps.current = 1;
                this.clearChoose();
            },
            /**
             * 步骤条的点击事件
             * @param e
             * @param step 选中的步骤的信息
             */
            stepClickEvent: function stepClickEvent(e, step) {
                if (step.value > this.steps.current && !$(e.currentTarget).hasClass("p-step-visited")) {
                    return;
                }
                this.showSelectInfo = step.value == 1;
                this.steps.current = step.value;
            },
            // 左边列表的点击事件,先保存当前项现有数据
            changeDevice: function changeDevice(index) {
                // 保存当前的数据
                this.updateCurrentDeviceInfo();
                // 渲染新数据
                this.deviceInfo.current = index;
                this.currentInfo = this.deviceInfo.list[index];
                var transferArr = this.currentInfo.transfer.split(";");
                this.connectMethod.current = transferArr.shift().split("=")[1];
                var transferList = formatData(transferArr);
                this.changeConnectMethod();
                this.renderParam(".connect_param", transferList);

                var protocolList = formatData(this.currentInfo.protocol.split(";"));
                this.renderParam(".protocol-param", protocolList);

                function formatData(arr) {
                    var resultList = {};
                    arr.forEach(function (j) {
                        var _arr = j.split("=");
                        resultList[_arr[0]] = [_arr[1]];
                    });
                    return resultList;
                }
            },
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
                //     'regex': /((?![_\u4e00-\u9fa5\w\d\s\.,()#$*-]).)+/,
                //     'alertText': i18n.tszf
                // };
                // 上面的居然失败，应该是不支持正向否定预查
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
            // 智能填充按钮的点击事件
            smartFillEvent: function smartFillEvent() {
                var _this9 = this;
                if (!$('#linkInfo').validationEngine('validate')) {
                    simpleDialog.warning(i18n.btxfirst);
                    return;
                }

                AlertDialog.confirmBox({
                    title: i18n.prompt,
                    detail: i18n.sureSmartFill,
                    confirm: i18n.qr,
                    cancel: i18n.cancel,
                    confirmFn: function confirmFn(json) {
                        _this9.smartFillIndex = _this9.deviceInfo.current;

                        var _updateCurrentDeviceInfo2 = _this9.updateCurrentDeviceInfo();

                        var protocolParam = _updateCurrentDeviceInfo2.protocolParam;
                        var transferParam = _updateCurrentDeviceInfo2.transferParam;

                        var pArr = protocolParam.split(";");
                        var protocolIndex = -1 , protocolNumber = -1;
                        pArr.forEach(function (i, index) {
                            if (i.split("=")[0] == "addr") {
                                protocolIndex = index;
                                protocolNumber = i.split("=")[1];
                            }
                        });

                        var tArr = protocolParam.split(";");
                        var transferIndex = -1, transferNumber = -1;
                        tArr.forEach(function (i, index) {
                            if (i.split("=")[0] == "addr") {
                                transferIndex = index;
                                transferNumber = i.split("=")[1];
                            }
                        });

                        _this9.deviceInfo.list.map(function (i, index) {
                            if (index > _this9.smartFillIndex) {
                                i.protocol = protocolParam;
                                i.transfer = transferParam;
                                if (protocolIndex > -1) {
                                    i.protocol = changeAddr(i.protocol, protocolNumber, index);
                                }
                                if (transferIndex > -1) {
                                    i.transfer =  changeAddr( i.transfer, transferNumber, index);
                                }
                            }
                        });

                        function changeAddr(str, num, index) {
                            var arr = str.split(";");
                            for(var n=0;n< arr.length;n++){
                                if (arr[n].split("=")[0] == "addr") {
                                    arr[n] = ("addr=" + (parseInt(num) + index - _this9.smartFillIndex));
                                }
                            }
                            return arr.join(";");
                        }
                    }
                });
            },
            //保存当前的数据
            updateCurrentDeviceInfo: function updateCurrentDeviceInfo() {
                var protocolParam = this.getFinalParam(".protocol-param") || "";
                var transferParam = this.getFinalParam(".connect_param", 'transfer=' + this.connectMethod.current) || "";
                this.deviceInfo.list[this.deviceInfo.current].protocol = protocolParam;
                this.deviceInfo.list[this.deviceInfo.current].transfer = transferParam;
                return { protocolParam: protocolParam, transferParam: transferParam };
            }
        }
    });
});

//# sourceMappingURL=equip_add.js.map