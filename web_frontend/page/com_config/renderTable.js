/**
 * Created by zhangliang on 2016/6/22.
 */
'use strict';

define(['jquery','fetch','alert_dialog', 'underscore', 'util', 'table',  'i18n!page/com_config/nls/vars'], function ($, Fetch,AlertDialog,  _, Util, Table, i18n) {
    var curIndex= 0;
    var tableOption = {
        order: { startIndex: 1 },
        columns:[
            {title: i18n.mc, dataIndex: 'com'},
            {title: i18n.btl, dataIndex: 'baudrate'},
            {title: i18n.tcp, dataIndex: 'port'},
            {title: i18n.count, dataIndex: 'count'},
            // {title: i18n.tzw, dataIndex: 'stopbits'},
            // {title: i18n.sjw, dataIndex: 'databits'},
            // {title: i18n.lkz, dataIndex: 'flow_control'},
            {title: i18n.qyzt, dataIndex: 'enabled', render:function render(text) {
                return text == '1' ? i18n.enable: i18n.disable;
            }},
            {title: i18n.cz, dataIndex: '', render:function render(text) {
                var str =  '<a href="#" class="setCom" data-index='+ curIndex + '>' + i18n.sz + '</a>';
                curIndex++;
                return str;
            }}
        ],
        dataSource: []
    };

    function renderTable(oTable) {
        var instance = Table(oTable, tableOption);
        function updateDetailTable() {
            var option = {
                method: 'GET',
                headers: {
                    'Accept': 'application/json',
                    'Content-Type': 'application/json'
                }
            };
            var url = '/api/v2/system/penetrate/serial';
            fetchData(url, option).then(
                function (json) {
                    var data = json.data;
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

                    var _tableData = [];
                    for (var index = 0; index < data.length; index++) {
                        var _item = data[index];
                        if(comMap['/dev/' + _item.com]){
                            _item.com = comMap['/dev/' + _item.com];
                            _tableData.push(_item);
                        }
                    }
                    ////console.log(data);
                    //数据暴露给弹框页面
                    window.postData = _tableData;
                    _tableData.sort(compareValue);
                    instance.update({
                        order: {
                            startIndex: 1
                        },
                        dataSource: _tableData
                    });
                }
            );
        }
        function bindAlartDialog() {
            $("body").on('click', '.setCom',function(){
                AlertDialog.boardBox({
                    title: i18n.cksz,
                    detail: '<iframe src="set_com.html?index=' + $(this).attr("data-index") + '"></iframe>',
                    size: [document.body.offsetWidth * 0.4, 520],
                    //params: window.postData
                });
            });
        }
        updateDetailTable();
        bindAlartDialog();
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

    /*
     *   给端口排序
     * */
    function compareValue(a, b){
        if(a.com && b.com){
            var comA = parseInt(a.com.substring(3)) || parseInt(a.com.substring(11));
            var comB = parseInt(b.com.substring(3)) || parseInt(b.com.substring(11));
            return comA - comB;
        } else {
            if(!a.com && !b.com){
                return 0;
            } else if(!a.com){
                return 1;
            } else if(!b.com){
                return -1;
            }
        }
    }

    var IOListTableOption = {
        order: { startIndex: 1 },
        columns:[
            {title: i18n.mc, dataIndex: 'name'},
            {title: i18n.dzw, dataIndex: 'modbus_address'},
        ],
    };
    /** 渲染IO口列表 */
    function renderIOListTable(oTable) {
        var instance = Table(oTable, IOListTableOption);
        return instance;
    }

    return {
        renderSerialTable: renderTable,
        renderIOListTable: renderIOListTable
    };
});

//# sourceMappingURL=renderTable.js.map