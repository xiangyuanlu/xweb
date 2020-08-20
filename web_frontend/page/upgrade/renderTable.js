/**
 * Created by zhangliang on 2016/6/22.
 */
'use strict';

define(['jquery', 'fetch', 'alert_dialog', 'underscore', 'table', 'i18n!page/upgrade/nls/vars', 'simple_dialog', 'loading'], function ($, Fetch, AlertDialog, _, Table, i18n, SimpleDialog, loading) {
    var ctx = ctx ? ctx : '';
    var curIndex = 0;
    var VERSION_OPERATION_URL = "/api/v3/system/version/operation";
    var loadingData = new loading();
    var tableOption = {
        order: {startIndex: 1},
        columns: [
            {title: i18n.moduleName, dataIndex: 'module_name', width: '30%'},
            {title: i18n.module, dataIndex: 'name', width: '20%'},
            {
                title: i18n.version,
                dataIndex: 'version',
                width: '30%',
                render: function render(text, index, record) {
                    var versionText = '<span>' + record.version + '</span>';
                    if (record.uversion) {
                        versionText += '<i class="up-first_icon table-icon"></i><span>' + record.uversion + '</span>';
                    }
                    return versionText;
                }
            },
            {
                title: i18n.status,
                dataIndex: 'operation',
                width: '10%',
                render: function render(text, index, record) {
                    var operationText = '';
                    if(record.status == 3){
                        operationText = '<span class="span-uninstall" >' + i18n.uninstalled + '</span>';
                    }else{
                        operationText = '<span>'+ i18n.installed + '</span>';
                    }
                    return operationText;
                },
              /*  clickFn: function clickFn(text, index, record, ev) {
                    switch (ev.target.dataset.type) {
                        case 'install':
                            loadingData.init();
                            var param = {
                                "module": record.name,
                                "operation": 0
                            };
                            $.ajax({
                                type: 'POST',
                                url: ctx + VERSION_OPERATION_URL,
                                data: JSON.stringify(param),
                                contentType: "*!/!*;charset=UTF-8",
                                processData: false,
                                success: function (json) {
                                   if(json.error_code == '00'){
                                       loadingData.stopLoading();
                                       SimpleDialog.showBox({
                                           boxType: 'ok',
                                           time: 2000,
                                           text: i18n.installSuccess
                                       });
                                       ev.target.innerText = '-';
                                   }else{
                                       loadingData.stopLoading();
                                       SimpleDialog.showBox({
                                           boxType: 'warn',
                                           time: 2000,
                                           text: json.error_msg
                                       });
                                   }
                                },
                                error: function (err) {
                                    loadingData.stopLoading();
                                    SimpleDialog.showBox({
                                        boxType: 'warn',
                                        time: 2000,
                                        text: i18n.installFail
                                    });
                                }
                            });
                            break;
                    }
                }*/
            }
        ],
        dataSource: []
    };

    function renderTable(oTable, upgradeData, json) {
        var instance = Table(oTable, tableOption);
        var data = (json && json.modules)?json.modules:[];
        if (upgradeData != null) {
            upgradeData = upgradeData.modules;
            for (var i in data) {
                for (var j in upgradeData) {
                    if (data[i].name == upgradeData[j].name) {
                        data[i].up_version = upgradeData[j].version;
                        break;
                    }
                }
            }
        }
        instance.update({
            order: {
                startIndex: 1
            },
            dataSource: data
        });
        return instance;
    }

    function fetchData(url, option) {
        return Fetch(url, option)
            .then(function (response) {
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
