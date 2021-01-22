/**
 * Created by zhangliang on 2016/6/22.
 */

'use strict';

define(['vue','jquery', 'alert_dialog', 'simple_dialog', 'i18n!page/com_config/nls/vars', 'input_select_box','fetch','validationEngine','validationEngineLang'], function (Vue, $, AlertDialog, simpleDialog , i18n, inputSelectBox, Fetch, validation, validationEngineLang) {
    language(i18n);
    var index = /index=(\w+)/.exec(document.URL)[1];
    index = parseInt(index);
    var record = parent.postData;
    var myOptions = {
            sjw: [],
            tzw: [],
            btl: [],
            jyfs: [],
            lkz: []
    };
    var json = {};
    var config_ui_ComTransfer = [];
    var mapParity = {};
    var vm = new Vue({
        el: '#app',
        data: {
            i18n: i18n,
            com: '',
            baudrate: '',
            stopbits: '',
            databits: '',
            port: '',
            flow_control: '',
            enabled: '',
            record_index: index,
            config: [
                { key: 'mc', value: ''},
                { key: 'sjw', value: ''},
                { key: 'tzw', value: ''},
                { key: 'btl', value: ''},
                { key: 'tcp', value: ''},
                { key: 'jyfs', value: ''},
                { key: 'lkz', value: ''},
                { key: 'qytc', value: false}
            ]
        },
        ready: function ready() {
            loadPageData(this);
            createInitSelect(this);
            $("#linkInfo").validationEngine({
                'validationEventTrigger': 'keyup blur'
            });
        },
        methods: {
            cancel: function cancel() {
                // loadPageData(this);
                // //编辑下拉框不能vue绑定，故要手动设置值
                // for (var index in this.config) {
                //     $('#' + this.config[index].key).find(".inputClass").val(this.config[index].value);
                // }
                parent.document.querySelector('.c-alertBox__option-remove').click();
            },
            save: function save() {
                for (var index in this.config) {
                    //编辑下拉框不能vue绑定，故要手动取值，其它输入项直接绑定的vue
                    if (index === "0" || index === "4" || index === "7") continue;
                    this.config[index].value = $('#'+ this.config[index].key).find(".inputClass").val();
                }
                if (isNaN(this.config[1].value) || parseInt(this.config[1].value) <= 0 || this.config[1].value.indexOf('.') > 0) {
                    $('#'+ this.config[1].key).find(".inputClass").val("");
                    return;
                }
                if (!(this.config[4].value) || isNaN(this.config[4].value) || parseInt(this.config[4].value) < 1024 || parseInt(this.config[4].value) > 65535 || this.config[1].value.indexOf('.') > 0) {
                    this.config[4].value = "";
                    return;
                }
                //console.log(this.config);
                putConfig(this);

            }
        }
    });
    //国际化转换
    function language(vars) {
        var _vars = $("[data-i18n]");
        for(var i =0;i<_vars.length;i++){
            var key = $(_vars[i]).attr("data-i18n");
            $(_vars[i]).text(vars[key]);
        }
    }
    //上传配置数据
    function putConfig(Vue) {
        var url = '/api/v2/system/penetrate/serial';
        var parity = {};
        for( var key in mapParity) {
            if (mapParity[key] === Vue.config[5].value) parity = key;
        }
        var json = {
                "com": Vue.config[0].value,
                "baudrate": Vue.config[3].value,
                "databits": Vue.config[1].value,
                "stopbits": Vue.config[2].value,
                "parity": parity,
                "flow_control": Vue.config[6].value,
                "port": Vue.config[4].value,
                "enabled":Vue.config[7].value ? "1" : "0"
        };
        //改com名称
        var comMap = {};
        $.ajax({
            type : "GET",
            url : '/api/v2/system/comlist',
            async: false,
            success : function(json2) {
                comMap = json2.data;
            }
        });
        for (var item in comMap) {
            if (comMap[item] === json.com) {
                json.com = item.substring(item.lastIndexOf('/') + 1);
            }
        }

        // var option = {
        //     method: 'PUT',
        //     headers: {
        //         'Accept': 'application/json',
        //         'Content-Type': 'application/json'
        //     },
        //     body: json
        // };
        //fetchData(url, option);
        $.ajax({
            type : "PUT",
            url: url,
            dataType : "json",
            async: false,
            data: JSON.stringify(json),
            contentType : "application/json",
            success : function(json2) {
                //刷新父页面
                parent.window.location.reload(true);
            },
            error: function (json) {
                simpleDialog.showBox({
                    boxType: 'error', //配置提示框样式类型，默认值为：'ok'，取值范围为：['ok', 'warn', 'confirm', 'error']
                    time: 2000,  //配置提示框自动消失时间, 默认为2秒
                    text: i18n.szsb     //提示框显示的文字内容
                });
            }
        });
    }

    //加载页面传递数据
    function loadPageData(Vue) {
        Vue.config[0].value = record[Vue.record_index].com;
        Vue.config[1].value = record[Vue.record_index].databits;
        Vue.config[2].value = record[Vue.record_index].stopbits;
        Vue.config[3].value = record[Vue.record_index].baudrate;
        Vue.config[4].value = record[Vue.record_index].port;
        Vue.config[5].value = record[Vue.record_index].parity;
        Vue.config[6].value = record[Vue.record_index].flow_control;
        Vue.config[7].value = record[Vue.record_index].enabled === "0" ? false : true;
    }

    //创建并初始化可编辑的下拉框
    function createInitSelect(Vue) {
        loadOptionData();
        var temp = [];
        for (var i =0; i < myOptions.sjw.length; i++) {
            var item = {};
            item.optionsId = myOptions.sjw[i];
            item.optionsName = myOptions.sjw[i];
            temp.push(item);
        }

        var option = {
            optionObjs: temp,
            //optionObjs:[{myOptionsId : "8", myOptionsName : "8"}, {myOptionsId : "5", myOptionsName : "5"}, {myOptionsId : "6", myOptionsName : "6"}, {myOptionsId : "7", myOptionsName : "7"},{myOptionsId : "8", myOptionsName : "8"}],
            parentsDiv:'#sjw'
        };
        new inputSelectBox(option);

        //停止位
        temp = [];
        for (var i =0; i < myOptions.tzw.length; i++) {
            var item = {};
            item.optionsId = myOptions.tzw[i];
            item.optionsName = myOptions.tzw[i];
            temp.push(item);
        }
        option = {
            optionObjs: temp,
            //optionObjs:[{myOptionsId : "1", myOptionsName : "1"}, {myOptionsId : "1.5", myOptionsName : "1.5"}, {myOptionsId : "2", myOptionsName : "2"}],
            parentsDiv:'#tzw'
        };

        new inputSelectBox(option);
        $("#tzw").find(".inputClass").attr("readonly", "true");

        //波特率
        temp = [];
        for (var i =0; i < myOptions.btl.length; i++) {
            var item = {};
            item.optionsId = myOptions.btl[i];
            item.optionsName = myOptions.btl[i];
            temp.push(item);
        }
        option = {
            optionObjs: temp,
            //optionObjs:[{myOptionsId : "9600", myOptionsName : "9600"}, {myOptionsId : "11260", myOptionsName : "11260"}],
            parentsDiv:'#btl'
        };
        new inputSelectBox(option);
        $("#btl").find(".inputClass").attr("readonly", "true");
        //校验方式
        temp = [];
        for (var i =0; i < myOptions.jyfs.length; i++) {
            var item = {};
            item.optionsId = myOptions.jyfs[i];
            item.optionsName = myOptions.jyfs[i];
            temp.push(item);
        }
        option = {
            optionObjs: temp,
            //optionObjs:[{myOptionsId : "无校验", myOptionsName : "无校验"}, {myOptionsId : "奇偶校验", myOptionsName : "奇偶校验"}],
            parentsDiv:'#jyfs'
        };
        new inputSelectBox(option);
        $("#jyfs").find(".inputClass").attr("readonly", "true");

        //流控制
        temp = [];
        for (var i =0; i < myOptions.lkz.length; i++) {
            var item = {};
            item.optionsId = myOptions.lkz[i];
            item.optionsName = myOptions.lkz[i];
            temp.push(item);
        }
        option = {
            optionObjs: temp,
            //optionObjs:[{myOptionsId : "None", myOptionsName : "None"}, {myOptionsId : "有", myOptionsName : "有"}],
            parentsDiv:'#lkz'
        };
        new inputSelectBox(option);
        $("#lkz").find(".inputClass").attr("readonly", "true");

        //初始化值
        for (var index in Vue.config) {
            if (Vue.config[index].key === 'jyfs') {
                $('#' + Vue.config[index].key).find(".inputClass").val(mapParity[Vue.config[index].value]);
                continue;
            }
            $('#' + Vue.config[index].key).find(".inputClass").val(Vue.config[index].value);
        }
    }

    //读取config_ui文件
    function loadOptionData() {
        var url = '/device_template/config_ui.json';
        var option = {
            method: 'GET',
            headers: {
                'Accept': 'application/json',
                'Content-Type': 'application/json'
            }
        };
        $.ajax({
            type : "GET",
            url : url,
            async: false,
            success : function(json) {
                json = json.groups[0].dialogs[0].params;
                config_ui_ComTransfer = json;
                for(var i = 0; i < json.length; i++) {
                    if (json[i].key === 'baudrate') {
                        myOptions.btl = json[i].value.split(',');
                    }
                    if (json[i].key === 'databits') {
                        myOptions.sjw = json[i].value.split(',');
                    }
                    if (json[i].key === 'stopbits') {
                        myOptions.tzw = json[i].value.split(',');
                    }
                    if (json[i].key === 'parity') {
                        var mapArray = json[i].value.split(',');
                        for (var m = 0; m < mapArray.length; m++) {
                            var temp = mapArray[m].split(':');
                            mapParity[temp[0]] = temp[1];
                        }

                        for( var item in mapParity) {
                            myOptions.jyfs.push(mapParity[item]);
                        }
                    }
                    if (json[i].key === 'flow_control') {
                        myOptions.lkz = json[i].value.split(',');
                    }
                }
            }
        });

        // fetchData(url, option).then(
        //     function (json) {
        //         json = json.groups[0].dialogs[0].params;
        //         config_ui_ComTransfer = json;
        //         for(var i = 0; i < json.length; i++) {
        //             if (json[i].key === 'baudrate') {
        //                 myOptions.btl = json[i].value.split(',');
        //             }
        //             if (json[i].key === 'databits') {
        //                 myOptions.sjw = json[i].value.split(',');
        //             }
        //             if (json[i].key === 'stopbits') {
        //                 myOptions.tzw = json[i].value.split(',');
        //             }
        //             if (json[i].key === 'parity') {
        //                 var mapArray = json[i].value.split(',');
        //                 for (var m = 0; m < mapArray.length; m++) {
        //                     var temp = mapArray[m].split(':');
        //                     mapParity[temp[0]] = temp[1];
        //                 }
        //
        //                 for( var item in mapParity) {
        //                     myOptions.jyfs.push(mapParity[item]);
        //                 }
        //             }
        //             if (json[i].key === 'flow_control') {
        //                 myOptions.lkz = json[i].value.split(',');
        //             }
        //         }
        //     }
        // );
    }

    function fetchData(url, option) {
        return Fetch(url, option)
            .then(function(response) {
                if (response.ok) {
                    return response.json();
                } else {
                    var error = new Error(response.statusText);
                    error.response = response;
                    throw error;
                }
            })
            .catch(function (error) {
                return console.error(error);
            });
    }
});