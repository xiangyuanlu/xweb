/**
 * Created by zhangliang on 2016/6/22.
 */
'use strict';

define(['vue','jquery','fetch','simple_dialog', 'underscore', 'util', 'table',  'i18n!page/hardware_config/nls/vars'], function ( Vue, $, Fetch, simpleDialog,  _, Util, Table, i18n) {
    var ctx = ctx ? ctx : '';
    //ctx = 'http://192.168.5.134';
    var data = [];
    var data2 = [];
    var battery;
    var curIndex= 0;
    var curIndex2= 0;
    var tableOption = {
        order: { startIndex: 1 },
        columns:[
            {title: i18n.mc, dataIndex: 'com'},
            {title: i18n.gzms, dataIndex: 'mode', render:function render(text) {
             var str =  '<label class="p-dataSearch__left-item__option-radio">';
                 str += '<input  class="c-radio" type="radio" name="com' + curIndex + '" id="0_com'+ curIndex + '" value="1" ' + '>';
                 str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="0_com'+ curIndex +'"></label>';
                 str += '<label> RS485</label></label>';

                str += '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="com' + curIndex + '" id="1_com'+ curIndex + '" value="0" ' + '>';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="1_com'+ curIndex +'"></label>';
                str += '<label> RS232</label></label>';

                curIndex++;
                return str;
            }}
        ],
        dataSource: []
    };
    var tableOption2 = {
        order: { startIndex: 1 },
        columns:[
            {title: i18n.mc, dataIndex: 'io'},
            {title: i18n.gzms, dataIndex: 'mode', render:function render(text) {
                var str =  '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="io' + curIndex2 + '" id="0_io'+ curIndex2 + '" value="0" ' + '>';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="0_io'+ curIndex2 +'"></label>';
                str += '<label> '+i18n.dyx+'</label></label>';

                str += '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="io' + curIndex2 + '" id="1_io'+ curIndex2 + '" value="1" ' + '>';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="1_io'+ curIndex2 +'"></label>';
                str += '<label> '+ i18n.dlx +'</label></label>';

                curIndex2++;
                return str;
            }}
        ],
        dataSource: []
    };
    var tableOption3 = {
        order: { startIndex: 1 },
        columns: [{
            title: i18n.mc,
            dataIndex: 'bat'
        }, {
            title: i18n.gzms,
            dataIndex: 'mode',
            render: function(text) {
                var str =  '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="battery" id="0_bat" value="1">';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="0_bat"></label>';
                str += '<label> BAT1 </label></label>';

                str += '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="battery" id="1_bat" value="2">';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="1_bat"></label>';
                str += '<label> BAT2 </label></label>';

                str += '<label class="p-dataSearch__left-item__option-radio">';
                str += '<input  class="c-radio" type="radio" name="battery" id="2_bat" value="3">';
                str += '<label style="width: 15px; height: 15px;" class="c-radio__label" for="2_bat"></label>';
                str += '<label> BAT3 </label></label>';

                return str;
            }
        }]
    }
    function renderTable(oTable, oTable2, oTable3) {
        var instance = Table(oTable, tableOption);
        var instance2 = Table(oTable2, tableOption2);
        function updateDetailTable() {
            initData();
            instance.update({
                order: {
                    startIndex: 1
                },
                dataSource: data
            });

            instance2.update({
                order: {
                    startIndex: 1
                },
                dataSource: data2
            });
            if(battery) {
                var instance3 = Table(oTable3, tableOption3);
                instance3.update({
                    order: {
                        startIndex: 1
                    },
                    dataSource: battery
                })
                for (var i = 0; i<battery.length; i++) {
                    $('input:radio[name="battery"][value="' + battery[i].mode +'"]').attr("checked", true);
                }
            } else {
                $("#battery-table").remove();
            }

        }
        updateDetailTable();
        //初始化radio值
        function initRadio() {
            for (var i = 0; i<data.length; i++) {
                $('input:radio[name="com' + i + '"][value="' + data[i].mode +'"]').attr("checked", true);
            }

            for (i = 0; i<data2.length; i++) {
                $('input:radio[name="io' + i + '"][value="' + data2[i].mode +'"]').attr("checked", true);
            }
        }
        initRadio();

        $("body").on('click', '.btn-save',function() {
            //更新数据到全局变量
            for (var i = 0; i<data.length; i++) {
                if (document.getElementById("0_com" + i).checked)
                    data[i].mode = "1";
                else data[i].mode = "0";
            }

            for (i = 0; i<data2.length; i++) {
                if (document.getElementById("0_io" + i).checked)
                    data2[i].mode = "0";
                else data2[i].mode = "1";
            }

            if(battery) {
                [].forEach.call(document.querySelectorAll('input[name="battery"]'), function(i){
                    if(i.checked) {
                        battery[0].mode = i.value;
                    }
                })
            }

            putData();
        });
    }

    function initData() {
        var url = ctx + '/api/v2/system/mode';
        $.ajax({
            type : "GET",
            url : url,
            async: false,
            success : function(json) {
                data = (json.data.com || []).some((item) => item.mode === "-1")
                  ? []
                  : json.data.com || [];
                data2 = json.data.io ? json.data.io : [];
                battery = json.data.bat ? json.data.bat : [];
        
                data.length === 0? $("#comEmpty").show():  $("#comEmpty").hide();
                data2.length === 0? $("#ioEmpty").show():  $("#ioEmpty").hide();
                
                if(battery.length == 0){
                    $("#battery-table").hide();
                }

                // 没有可操作性的数据就隐藏保存按钮
                if(data.length === 0 && data2.length === 0 && battery.length === 0) {
                    $(".save-btn").hide();
                }
            }
        });
    }

    function putData() {
        var url = ctx + '/api/v2/system/mode';
        var json = {};
        json.com = data;
        json.io = data2;
        json.bat = battery;
        $.ajax({
            type : "PUT",
            url: url,
            dataType : "json",
            async: false,
            data: JSON.stringify(json),
            contentType : "application/json",
            success : function(json2) {
                if (json2.error_code == '00') {
                    simpleDialog.showBox({
                        boxType: 'ok',
                        time: 2000,
                        text: i18n.success
                    });
                }
                else {
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: i18n.fail
                    });
                }
            },
            error: function () {
                simpleDialog.showBox({
                    boxType: 'error',
                    time: 2000,
                    text: i18n.fail
                });
            }
        });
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
    return renderTable;
});

//# sourceMappingURL=renderTable.js.map