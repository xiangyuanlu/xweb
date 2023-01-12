'use strict';

function _toConsumableArray(arr) { if (Array.isArray(arr)) { for (var i = 0, arr2 = Array(arr.length); i < arr.length; i++) arr2[i] = arr[i]; return arr2; } else { return Array.from(arr); } }

require(['jquery', 'vue', 'i18n!page/link_root_info/nls/vars', 'alert_dialog', 'table', 'util', 'ajax_service', 'simple_dialog', 'loading'], function ($, Vue, vars, AlertDialog, Table, Util, ajaxService, SimpleDialog, loading) {
    var CONFIG_UI_URL = "/device_template/config_ui.json";
    var GET_DEVICE_URL = "/api/v3/project/device/list"; // 获取设备列表
    var GET_STATUS_URL = "/api/v3/project/device/status?resource_id="; // 获取设备当前状态
    var GET_INFO_URL = "/api/v3/project/device/info?resource_id="; //获取设备信息
    var CONTROL_URL = "/api/v3/project/device/status/control"; // 启动/停止采集
    var GET_DEVICE_COUNT_URL = "/api/v3/project/device/count"; // 设备数量统计
    var GET_SPOT_COUNT_URL = "/api/v3/project/spots/count"; // 测点数量统计

    var refreshTime = 5000;
    var config = {
        columns: [{
            title: vars.deviceId,
            dataIndex: 'resource_id',
            width: '4%',
            render: function render(text) {
                return '<input type="checkbox" class="c-checkbox" value="' + text + '" name="selectedItem">';
            }
        }, {
            title: vars.deviceId,
            dataIndex: 'resource_id',
            width: '10%',
            render: function render(text) {
                var params = '-';
                if (text) {
                    params = '<span title="' + text + '">' + text + '</span>';
                }
                return params;
            }
        }, {
            title: vars.xtmc,
            dataIndex: 'name',
            width: '10%',
            render: function render(text, index, record) {
                if (text) {
                    return '<a href="#">' + text + '</a>';
                } else {
                    return '-';
                }
            },
            clickFn: function clickFn(text, index, record, ev) {
                parent.parent.vm.selectNode(record.resource_id);
            }
        },
        {
            title: vars.status,
            dataIndex: 'status',
            width: '5%',
            render: function render(text, index, record) {
                var status = "-";
                switch (text) {
                    case 0:
                        status = '<span style="color: #ea5514">' + vars.txzd + '</span>';
                        break;
                    case 1:
                        status = '<span style="color: #56bf77">' + vars.zc + '</span>';
                        break;
                    case 30:
                        status = '<span style="color: #ea5514">' + vars.tzcj + '</span>';
                        break;
                    case 31:
                        status = '<span style="color: #ea5514">' + vars.loadFail + '</span>';
                        break;
                    default:
                        status = '-';
                        break;
                }
                return status;
            }
        }, {
            title: vars.params,
            dataIndex: 'transferParams',
            width: '65%',
            render: function render(text) {
                var params = '-';
                if (text) {
                    params = '<span title="' + text + '">' + text + '</span>';
                    if (text.indexOf('protocol=virtual') > -1) {
                        params = '<span title="' + vars.vDevice + '">' + vars.vDevice + '</span>';
                    }
                }
                return params;
            }
        }, {
            title: vars.cz,
            dataIndex: 'action',
            width: '3%',
            render: function render(text, index, record) {
                var operation = '';
                switch (true) {
                    case record.is_collect == 1:
                        operation = '<img data-type="tzcj" class="operater" src="../../images/treeicon/link_stop.png" title="' + vars.tzcj + '">&nbsp';
                        break;
                    case record.is_collect == 0:
                        operation = '<img data-type="qdcj" class="operater" src="../../images/treeicon/link_start.png" title="' + vars.qdcj + '">&nbsp';
                        break;
                }
                return operation;
            },
            clickFn: function clickFn(text, index, record, ev) {
                var _self = this;
                switch (ev.target.dataset.type) {
                    case "qdcj":
                        isLinkReady(record.resource_id).then(function (data) {
                            if (data) {
                                changeLinkCollect(record.resource_id, 1).then(function (data) {
                                    SimpleDialog.showBox({
                                        boxType: 'ok',
                                        time: 2000,
                                        text: vars.qdcg
                                    });
                                    record.is_collect = 0;
                                    record.status = 30;
                                    var rowData = new Object();
                                    rowData[index] = record;
                                    _self.updateRowData(rowData);
                                    parent.parent.vm.refreshLinkTreeNodes();
                                    //vm.sortGroups();
                                }, function (error) {
                                    SimpleDialog.showBox({
                                        boxType: 'warn',
                                        time: 2000,
                                        text: vars.qdsb
                                    });
                                });
                            } else {
                                SimpleDialog.showBox({
                                    boxType: 'warn',
                                    time: 2000,
                                    text: vars.csbwz
                                });
                            }
                        });
                        break;
                    case "tzcj":
                        changeLinkCollect(record.resource_id, 0).then(function (data) {
                            SimpleDialog.showBox({
                                boxType: 'ok',
                                time: 2000,
                                text: vars.tzcg
                            });
                            record.is_collect = 1;
                            // record.status = 1;
                            var rowData = new Object();
                            rowData[index] = record;
                            _self.updateRowData(rowData);
                            parent.parent.vm.refreshLinkTreeNodes();
                            //vm.sortGroups();
                        }, function (error) {
                            SimpleDialog.showBox({
                                boxType: 'warn',
                                time: 2000,
                                text: vars.tzsb
                            });
                        });
                        break;
                }
            }
        }]
    };
    var groupTable = [];
    var config_ui_data = undefined;
    var vm = new Vue({
        el: "body",
        data: {
            groups: [],
            i18n: vars,
            deviceNumber: 0, // 设备总数
            spotNumber: 0 // 测点总数
        },
        methods: {
            toggleTable: function toggleTable(id) {
                $(event.target).find('.p-template-status-item_title_icon').toggleClass('icon-chevron-right').toggleClass('icon-chevron-down');
                if ($("#" + id).is(":hidden")) {
                    $("#" + id).show();
                } else {
                    $("#" + id).hide();
                }
            },
            getGroupsByConfigUI: function getGroupsByConfigUI() {
                return ajaxService.getAsync(CONFIG_UI_URL).then(function (data) {
                    var groupMaps = {};
                    if (data.groups) {
                        for (var i = 0; i < data.groups.length; i++) {
                            if (data.groups[i].id == "transfer") {
                                config_ui_data = data.groups[i].dialogs;
                                for (var j = 0; j < data.groups[i].dialogs.length; j++) {
                                    groupMaps[data.groups[i].dialogs[j].id] = data.groups[i].dialogs[j];
                                    groupMaps[data.groups[i].dialogs[j].id].items = [];
                                    groupMaps[data.groups[i].dialogs[j].id].disable = true;
                                }
                                break;
                            }
                        }
                        groupMaps["otherTransfer"] = {
                            group: "other",
                            id: "otherTransfer",
                            params: [],
                            title: vars.other,
                            items: [],
                            disable: true
                        };
                    }
                    return groupMaps;
                }, function (error) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.requestError
                    });
                })['catch'](function (error) {});
            },
            getLinkItems: function getLinkItems() {
                return ajaxService.get(GET_DEVICE_URL).then(function (data) {
                    if (data.error_code == "00") {
                        return data.data.devices || [];
                    }
                }, function (error) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.requestError
                    });
                })['catch'](function (error) {});
            },
            sortGroups: function sortGroups() {
                var _self = this;
                this.getGroupsByConfigUI().then(function (groupsMap) {
                    _self.getLinkItems().then(function (data) {
                        // 表格分组主要逻辑
                        if (data.length > 0) {
                            (function () {
                                data.forEach(function (item) {
                                    if (item.transfer && item.transfer.split(";").length > 0 && item.transfer.split(";")[0].split("=").length == 2) {
                                        var id = item.transfer.split(";")[0].split("=")[1];
                                        item["action"] = item.resource_id;
                                        // 填充设备的status属性（连接的设备无法从last接口获取状态，只能获取其采集状态）
                                        if (groupsMap[id]) {
                                            // 将transfer里面的内容替换为相应国际化内容
                                            groupsMap[id].params.forEach(function (param, index, array) {
                                                item.transfer = item.transfer.replace(param.key, param.title);
                                            });
                                            // 参数列国际化
                                            // item["transferParams"] = item.transfer.split(";").slice(1, 3).join(";");
                                            item["transferParams"] = item.protocol;
                                            item["transferParams"] += item.transfer;
                                            groupsMap[id].items.push(item);
                                            groupsMap[id].disable = false;
                                            // 如果id比较奇怪，防止点击事件失效
                                            if (id.indexOf('/') >= 0) {
                                                groupsMap[id].id = new Date().getTime() + '' + Math.ceil(Math.random() * 100);
                                            }
                                        } else if (id) {
                                            // 如果config_ui找不到，就新建一个默认的
                                            var _name = getTemplateConfig(id);
                                            // item["transferParams"] = item.transfer.split(";").slice(1, 3).join(";");
                                            item["transferParams"] = item.transfer;
                                            groupsMap[id] = {
                                                group: id,
                                                id: new Date().getTime() + '' + Math.ceil(Math.random() * 100),
                                                params: [],
                                                title: _name ? _name : id,
                                                items: [item],
                                                disable: false
                                            };
                                        }
                                    }
                                });
                                var groups = [];
                                for (var i in groupsMap) {
                                    if (!groupsMap[i].disable) {
                                        groups.push(groupsMap[i]);
                                    }
                                }
                                _self.groups = groups;
                                _self.$nextTick(function () {
                                    _self.initTable(groups);
                                });
                            })();
                        }
                    });
                })['catch'](function () {});
            },
            initTable: function initTable(groups) {
                if (!groups) {
                    return;
                }
                // 生成表格
                var totalItems = [];
                $(".p-template-status-item_table").each(function (n, child) {
                    if (groups[n].items.length == 0) {
                        $("#" + n).parents(".p-template-status-item").css("display", "none");
                    }
                    config["dataSource"] = groups[n].items;
                    totalItems = [].concat(_toConsumableArray(totalItems), _toConsumableArray(groups[n].items));
                    groupTable[n] = new Table(child, config);
                });
                // 获取当前节点状态
                refreshStatus(totalItems);
            },
            getDeviceNumber: function getDeviceNumber(){
                var _this = this;
                ajaxService.get(GET_DEVICE_COUNT_URL).then(function (json) {
                    if(json.error_code == '00' && json.data){
                        _this.deviceNumber = json.data.count || this.deviceNumber;
                        parent.postMessage(JSON.stringify({deviceNumber: _this.deviceNumber}), '*')
                    }
                }).catch(function () {
                    
                });
            },
            getSpotNumber: function getSpotNumber(){
                var _this = this;
                ajaxService.get(GET_SPOT_COUNT_URL).then(function (json) {
                    if(json.error_code == '00' && json.data){
                        _this.spotNumber = json.data.count || this.spotNumber;
                        parent.postMessage(JSON.stringify({spotNumber: _this.spotNumber}), '*')
                    }
                }).catch(function () {

                });
            }
        },
        ready: function ready() {
            this.sortGroups();
            this.getDeviceNumber();
            this.getSpotNumber();
        }
    });

    // 单个勾选 事件
    $(document).on('click', '[name=selectedItem]', function () {
        var selectedIds = $('[name=selectedItem]:checked').get().map(function (item) { return $(item).val(); });
        var isAllSelected = $('[name=selectedItem]:checked').get().length === $('[name=selectedItem]').get().length;

        // 分组
        var isGroupSelected = $(this).closest('.p-template-status-item').find('[name=selectedItem]:checked').get().length === $(this).closest('.p-template-status-item').find('[name=selectedItem]').get().length;
        $(this).closest('.p-template-status-item').find('[name=selectedGroupItems]').prop('checked', isGroupSelected);

        // 全选 保存所有勾选数据
        $('[name=selectedItems]').prop('checked', isAllSelected);
        if (!selectedIds.length) {
            // 禁用 批量删除设备 按钮
            $(window.parent.document).find('#delDevice').prop('disabled', true);
        } else {
            $(window.parent.document).find('#delDevice').removeProp('disabled');
            $(window.parent.document).find('#delDevice').attr('ids', selectedIds.join('^'));
        }
    });

    // 分组全选 事件
    $(document).on('click', '[name=selectedGroupItems]', function (evt) {
        var isGroupSelected = $(this).prop('checked');
        $('#' + $(this).val()).find('[name=selectedItem]').each(function (index, item) { $(item).prop('checked', isGroupSelected); });

        var selectedIds = $('[name=selectedItem]:checked').get().map(function (item) { return $(item).val(); });
        var isAllSelected = $('[name=selectedItem]:checked').get().length === $('[name=selectedItem]').get().length;
        // 全选 保存所有勾选数据
        $('[name=selectedItems]').prop('checked', isAllSelected);
        if (!selectedIds.length) {
            // 禁用 批量删除设备 按钮
            $(window.parent.document).find('#delDevice').prop('disabled', true);
        } else {
            $(window.parent.document).find('#delDevice').removeProp('disabled');
            $(window.parent.document).find('#delDevice').attr('ids', selectedIds.join('^'));
        }
    });

    // 全选 事件
    $(document).on('click', '[name=selectedItems]', function () {
        var isAllSelected = $(this).prop('checked');
        $('[name=selectedGroupItems]').each(function (index, item) { $(item).prop('checked', isAllSelected); });
        $('[name=selectedItem]').each(function (index, item) { $(item).prop('checked', isAllSelected); });
        var selectedIds = isAllSelected ? $('[name=selectedItem]').get().map(function (item) {return $(item).val();}) : []
        if (!selectedIds.length) {
            // 禁用 批量删除设备 按钮
            $(window.parent.document).find('#delDevice').prop('disabled', true);
        } else {
            $(window.parent.document).find('#delDevice').removeProp('disabled');
            $(window.parent.document).find('#delDevice').attr('ids', selectedIds.join('^'));
        }
    });

    /**
     * 刷新子系统状态
     * @param resources
     */
    function refreshStatus() {
        var resources = arguments.length <= 0 || arguments[0] === undefined ? [] : arguments[0];

        if (!resources) {
            return;
        }
        var filterData = [];
        resources.forEach(function (item, index, array) {
            if (item.resource_id) {
                filterData.push(item.resource_id);
            }
        });
        $.ajax({
            url: GET_STATUS_URL + filterData.join(","),
            type: "get",
            contentType: "*/*;charset=UTF-8",
            async: true,
            processData: false,
            success: function success(data) {
                if (data.error_code == "00") {
                    var _length = data.data.length;
                    for (var j = 0; j < groupTable.length; j++) {
                        var dataSource = groupTable[j].getDataSource();
                        for (var k = 0; k < dataSource.length; k++) {
                            for (var i = 0; i < _length; i++) {
                                if (data.data[i].resource_id == dataSource[k].resource_id) {
                                    dataSource[k]["status"] = data.data[i].status;
                                    break;
                                }
                            }
                        }
                        groupTable[j].update({
                            dataSource: dataSource
                        });
                    }
                }
                setTimeout(function () {
                    refreshStatus(resources);
                }, refreshTime);
            },
            error: function error() {
                console.error("last interface error");
                setTimeout(function () {
                    refreshStatus(resources);
                }, refreshTime * 2);
            }
        });
    }

    /**
     * 判断是否可以启动采集
     * @param linkId
     * @returns {Promise}
     */
    function isLinkReady(linkId) {
        if (!config_ui_data || !linkId) {
            return;
        }
        function validateParams(transfer) {
            var isReady = true;
            var transferParams = [];
            var communicateWay = "";
            // 判断是否所有参数均有值
            var tmp = transfer.split(";");
            for (var i = 0; i < tmp.length; i++) {
                var param = tmp[i].split("=");
                if (param.length < 2 && param[0] != "") {
                    isReady = false;
                    break;
                }
                if (param[0] == "transfer" && param[1] != "") {
                    communicateWay = param[1];
                } else if (param[1] == "") {
                    isReady = false;
                    break;
                }
            }
            if (isReady) {
                for (var i = 0; i < config_ui_data.length; i++) {
                    if (config_ui_data[i].id == communicateWay) {
                        transferParams = config_ui_data[i].params;
                        break;
                    }
                }
                for (var j = 0; j < transferParams.length; j++) {
                    if (transferParams[j].mandatory == "true" && transfer.indexOf(transferParams[j].key) == -1) {
                        isReady = false;
                        break;
                    }
                }
            }
            return isReady;
        }
        return new Promise(function (resolve, reject) {
            var transfer = '';
            $.ajax({
                url: GET_INFO_URL + linkId,
                type: "GET",
                contentType: "*/*;charset=UTF-8",
                async: true,
                processData: false,
                success: function success(data) {
                    if (data.error_code == "00") {
                        if (data.data) {
                            transfer = data.data.transfer;
                            resolve(validateParams(transfer));
                        }
                    }
                },
                error: function error(data) {
                    reject(data);
                }
            });
        });
    }

    /**
     * 更改采集状态
     * @param linkId
     * @param is_collect
     * @returns {Promise}
     */
    function changeLinkCollect(linkId, is_collect) {
        var data = {
            "resource_id": [linkId],
            "is_collect": is_collect
        };
        return new Promise(function (resolve, reject) {
            $.ajax({
                url: CONTROL_URL,
                type: "PUT",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: true,
                processData: false,
                success: function success(data) {
                    if (data.error_code == "00") {
                        resolve(data);
                    } else {
                        reject(data);
                    }
                },
                error: function error(_error) {
                    reject(_error);
                }
            });
        });
    }

    /**
     * 获取模板数据
     * @param uri
     * @returns {Promise}
     */
    function getTemplateConfig(uri) {
        if (!uri) {
            return;
        }
        var name = "";
        $.ajax({
            url: '/api/v2/templates/' + uri,
            type: 'GET',
            contentType: "*/*;charset=UTF-8",
            async: false,
            success: function success(data) {
                if (data && data.error_code == "00" && data.data) {
                    name = data.data.name;
                }
            },
            error: function error(err) {
                //throw new Error(err);
            }
        });
        return name;
    }
});

//# sourceMappingURL=link_root_info.js.map