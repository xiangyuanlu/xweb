/**
 * @Created by xiwenqiang 2020/2/26
 *
 */
'use strict';

require(['jquery', 'i18n!page/linkage_storage/nls/vars', 'vue2', 'alert_dialog', 'simple_dialog', 'iview', 'iview/locale', '../../js/component/panigition/panigition', 'loading', './columns.config.js', 'underscore', 'zTree', 'zTree-hide', 'js/ht/util/xeditor.Const'], function ($, vars, Vue, alertDialog, simpleDialog, iView, locale, Panigition, Loading, getConfig, _) {

    var GET_CHILD_URL = "/api/v3/project/device/children?resource_id=";
    var GET_DEVICE_URL = "/api/v3/project/device/list";
    var GET_DEVICE_INFO_URL = "/api/v3/project/device/info?resource_id="; // 获取设备信息
    var GET_STORAGE_LIST_URL = "/api/v2/strategy/list"; // 获取 联动策略查询
    var RUN_STORAGE_URL = "/api/v2/strategy/run"; // 手动执行策略
    var ENABLE_URL = "/api/v2/strategy/enable"; // 策略启用禁用
    var DELETE_STORAGE_URL = "/api/v2/strategy/delete"; // 策略删除
    var GET_STORAGE_INFO_URL = "/api/v2/strategy/info"; // 获取策略详情
    var ADD_STORAGE_URL = "/api/v2/strategy/add"; // 新增策略
    var UPDATE_STORAGE_URL = "/api/v2/strategy/update"; // 更新策略

    var transfers = null; // 构建选择测点树需要
    var config_sys_com = null; // 构建选择测点树需要
    var config_ui_data = null; // 构建选择测点树需要
    var treeObj = null; // 树对象
    var treeData = null; // 树数据
    // 树 配置参数
    var setting = {
        view: {
            selectedMulti: false,
            nameIsHTML: true,
            dblClickExpand: false,
            showTitle: true
        },
        edit: {
            enable: true,
            drag: {
                isCopy: false,
                isMove: false
            },
            editNameSelectAll: true,
            showRenameBtn: false,
            showRemoveBtn: false
        },
        check: {
            enable: true,
            chkStyle: 'radio',
            radioType: 'all'
        },
        callback: {
            onClick: clickHandle,
            onExpand: expandHandle
        },
        data: {
            //悬浮的名称的映射从默认的name换为title
            key: {
                title: "title"
            },
            simpleData: {
                idKey: "resource_id",
                enable: true,
                pIdKey: "parent_id"
            }
        },
        async: {
            enable: true,
            type: "GET",
            url: GET_CHILD_URL,
            dataFilter: asyncEditDataFilter,
            autoParam: ["resource_id=resource_id"]
        }
    };

    Vue.use(iView, { locale: locale['default'] });
    var vm = new Vue({
        el: '#app',
        data: function data() {
            return {
                i18n: vars, // 国际化
                actionTestValOptions: [{ value: 1, label: vars.spotValue }, { value: 2, label: vars.time }],
                conditionBetweenOptions: [{ value: "||", label: vars.or }, { value: "&&", label: vars.and }],
                selectColumn: [], // 选中的列表项
                conditionSymbolOptions: [{ value: "==", label: "==" }, { value: "!=", label: "!=" }, { value: ">", label: ">" }, { value: ">=", label: ">=" }, { value: "<", label: "<" }, { value: "<=", label: "<=" }],
                treeModal: false,
                isAction: false,
                searchKey: '', // 树节点搜索
                modal_loading: false,
                total: 0,
                paging: null,
                currentPageSize: 10,
                currentPageNum: 1,
                pageSize: [10, 20],
                columns: getConfig.apply(this),
                listData: [],
                editModal: false, // 策略弹窗按钮
                isNew: false, // 新建策略
                isEdit: false, // 是否编辑当前的策略  true 开放编辑  false -- 查看（不编辑）
                storageName: '', // 弹窗策略名称
                checkedTreeNode: null, // 选中的树节点参数
                currentElement: null, // 当前编辑的一条
                currentStorage: null,
                beforeUpdate: null, // 更新前的策略赋值
                tableHeight: 0
            };
        },
        watch: {
            currentPageSize: function currentPageSize(val) {
                if (val) {
                    this.getData();
                }
            }
        },
        computed: {
            pageLength: function pageLength() {
                return Math.ceil(this.total / this.currentPageSize);
            }
        },
        mounted: function mounted() {
            this.setTableHeight();
            this.init();
            this.initTree();
        },

        beforeDestroy: function beforeDestroy() {
            window.removeEventListener('resize', function () {});
        },
        methods: {
            // 页面初始化
            init: function init() {
                var _this = this;

                this.paging = new Panigition(this.$refs.panigition, this.pageLength, function (i) {
                    _this.currentPageNum = i;
                    _this.getData();
                });
                this.getData();
            },

            // 翻页派发事件
            toPage: function toPage() {
                this.getData();
            },

            // 需要设置table height 达到设置固定表头效果
            setTableHeight: function setTableHeight() {
                var _this2 = this;

                this.tableHeight = $('.table-box').height();
                window.addEventListener('resize', function () {
                    _this2.tableHeight = 0;
                    _this2.tableHeight = $('.table-box').height();
                }, false);
            },

            // 获取页面列表数据
            getData: function getData() {
                var _this3 = this;

                var params = {
                    number: this.currentPageNum,
                    size: this.currentPageSize
                };
                $.ajax({
                    url: GET_STORAGE_LIST_URL,
                    type: 'GET',
                    data: params,
                    contentType: "*/*;charset=UTF-8",
                    success: function success(response) {
                        var code = response.error_code;
                        var data = response.data;

                        if ('00' === code) {
                            _this3.setTableHeight();
                            _this3.listData = data.strategy;
                            _this3.total = data.page.total;
                            if (_this3.total == 0) {
                                _this3.selectColumn = [];
                            }
                            _this3.paging.update({ pageSum: _this3.pageLength, current: _this3.currentPageNum });
                        }
                    },
                    error: function error(_error) {
                        simpleDialog.showBox({
                            boxType: 'error',
                            time: 2000,
                            text: _this3.i18n.listInit + ' ' + (_error && _error.error_msg ? _error.error_msg : '')
                        });
                    }
                });
            },

            // 停用启用的功能
            enableHandle: function enableHandle(index) {
                var _this4 = this;

                var params = {
                    name: this.listData[index].name,
                    enable: this.listData[index].enable ? false : true
                };
                this.enableAjax(params).then(function () {
                    simpleDialog.showBox({
                        boxType: 'ok',
                        time: 2000,
                        text: '' + (_this4.listData[index].enable ? _this4.i18n.stop : _this4.i18n.start)
                    });
                    _this4.getData();
                })['catch'](function (error) {
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: '' + (_this4.listData[index].enable ? _this4.i18n.stopFailed : _this4.i18n.startFailed) + error
                    });
                });
            },
            enableAjax: function enableAjax(params) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        type: "POST",
                        url: ENABLE_URL,
                        data: JSON.stringify(params),
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && '00' == response.error_code) {
                                resolve();
                            }
                        },
                        error: function error(_error2) {
                            reject(_error2 && _error2.error_msg ? _error2.error_msg : '');
                        }
                    });
                });
            },

            // 执行触发  执行后 需要刷新列表？
            runStorage: function runStorage(index) {
                var _this5 = this;

                alertDialog.confirmBox({
                    title: this.i18n.runStorage,
                    detail: this.i18n.confirmRun + '\'' + this.listData[index].name + '\'？',
                    confirm: this.i18n.confirm,
                    cancel: this.i18n.cancel,
                    confirmFn: function confirmFn() {
                        var params = { name: _this5.listData[index].name };
                        _this5.runAjax(params).then(function () {
                            simpleDialog.showBox({
                                boxType: 'ok',
                                time: 2000,
                                text: _this5.i18n.executeSuccess
                            });
                            _this5.getData();
                        })['catch'](function (err) {
                            simpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: '' + _this5.i18n.executeFail + err
                            });
                            _this5.getData();
                        });
                    },
                    cancelFn: function cancelFn() {}
                });
            },
            runAjax: function runAjax(params) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        type: 'POST',
                        url: RUN_STORAGE_URL,
                        data: JSON.stringify(params),
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && '00' == response.error_code) {
                                resolve();
                            } else {
                                reject('');
                            }
                        },
                        error: function error(_error3) {
                            reject(_error3 && _error3.error_msg ? _error3.error_msg : '');
                        }
                    });
                });
            },

            // 编辑 or 查看
            editHandle: function editHandle(index, type) {
                var _this6 = this;

                // 重置策略对象
                this.resetDataModel();
                this.isNew = false; // 当前是编辑或者查看状态

                // 设置弹窗显示的模式  edit or check
                if (type === 'edit') {
                    this.isEdit = true;
                } else {
                    this.isEdit = false;
                }

                // 需要拉取策略详情数据并且赋值
                var name = this.listData[index].name;
                this.getStorageInfo(name).then(function (res) {
                    _this6.setReturnStorage(res);
                    _this6.editModal = true;
                })['catch'](function (err) {
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: _this6.i18n.getInfoFail + ' ' + err + ' '
                    });
                });
            },
            // 同步下的拉取回来的数据
            setReturnStorage: function setReturnStorage(data) {
                var _this7 = this;

                this.currentStorage.name = data.name;
                this.currentStorage.action = {
                    type: data.action.type,
                    key: data.action.key,
                    title: '',
                    operator: data.action.operator,
                    value: data.action.value,
                    options: [],
                    node: null
                };
                this.currentStorage.action.options = this.getOptions(data.action.key, this.currentStorage.action);
                this.currentStorage.groups = [];
                data.groups.forEach(function (item) {
                    var group = { conditions: [], operator: item.operator };
                    item.conditions.forEach(function (it) {
                        var option = {
                            type: it.type == 'value' ? '1' : '2',
                            key: it.key,
                            title: '',
                            operator: it.operator,
                            value: it.value,
                            rel_operator: it.rel_operator,
                            options: [],
                            node: null
                        };
                        if (option.type == 1) {
                            option.options = _this7.getOptions(option.key, option);
                        }
                        group.conditions.push(option);
                    });
                    _this7.currentStorage.groups.push(group);
                });

                if (this.currentStorage.groups.length == 1) {
                    var item = {
                        conditions: [{
                            type: '1',
                            key: '',
                            title: '',
                            operator: '==',
                            value: '',
                            rel_operator: '||',
                            options: [],
                            node: null
                        }],
                        operator: '||'
                    };
                    this.currentStorage.groups.push(item);
                }
                // 记录修改前的策略数据
                this.beforeUpdate = this.collectData();
            },

            // 获取 策略组中 测点信息 options
            getOptions: function getOptions(id, item) {
                var data = id.split('_')[0] + '_' + id.split('_')[1];
                var options = [];
                try {
                    // 根据 设备的 resource_id 获取所有的测点 然后获取到测点的 mapper字段 组成 options {label:xxx, value:xxx}
                    $.ajax({
                        url: GET_CHILD_URL + data,
                        type: "get",
                        contentType: "*/*;charset=UTF-8",
                        async: false,
                        processData: false,
                        success: function success(response) {
                            var code = response.error_code;
                            var data = response.data;

                            if ('00' === code) {
                                if (Array.isArray(data)) {
                                    var targetSpot = data.filter(function (spot) {
                                        return spot.resource_id === id;
                                    })[0];
                                    item.title = targetSpot.resource_id + ':' + targetSpot.name;
                                    if (targetSpot.mapper) {
                                        options = targetSpot.mapper.split(';').map(function (item) {
                                            var strs = item.split('=');
                                            return { label: strs[1], value: strs[0] };
                                        });
                                    }
                                }
                            }
                        },
                        error: function error() {}
                    });
                } catch (err) {
                    console.error(err);
                }
                return options;
            },

            // 获取当前操作的策略详情
            getStorageInfo: function getStorageInfo(name) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        type: 'GET',
                        url: GET_STORAGE_INFO_URL,
                        data: { name: name },
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && '00' === response.error_code) {
                                resolve(response.data);
                            }
                        },
                        error: function error(err) {
                            reject(err && err.error_msg ? err.error_msg : '');
                        }
                    });
                });
            },

            // 搜索测点树
            searchTreeNode: function searchTreeNode() {
                showTreeBySearch(this.searchKey);
            },

            // 列表选中事件监听
            selectChange: function selectChange(val, row) {
                this.selectColumn = val;
            },

            // 新增一项策略 打开弹窗
            newStorage: function newStorage() {
                // @业务 - 策略最多20条
                if (this.total >= 20) {
                    simpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: '' + this.i18n.limitUp
                    });
                    return;
                }
                this.resetDataModel(); // 要重置数据模型
                this.isNew = true;
                this.isEdit = true;
                this.editModal = true;
            },

            // 批量  删除 策略
            delStorage: function delStorage() {
                var _this8 = this;

                // 是否勾选了启用的策略
                var isIncludesEnable = this.selectColumn.some(function (item) {
                    return item.enable;
                });
                if (isIncludesEnable) {
                    simpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: '' + this.i18n.isIncludesEnable
                    });
                    return;
                }
                alertDialog.confirmBox({
                    title: this.i18n.delStrategy,
                    detail: this.i18n.confirmDel,
                    confirm: this.i18n.confirm,
                    cancel: this.i18n.cancel,
                    confirmFn: function confirmFn() {
                        var params = { names: _this8.selectColumn.map(function (item) {
                                return item.name;
                            }) };
                        _this8.toRemove(params).then(function () {
                            simpleDialog.showBox({
                                boxType: 'ok',
                                time: 2000,
                                text: '' + _this8.i18n.deleted
                            });
                            _this8.getData();
                        })['catch'](function (err) {
                            simpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: '' + _this8.i18n.deleteFail + err
                            });
                        });
                    },
                    cancelFn: function cancelFn() {}
                });
            },

            // 列表查看某条策略 打开弹窗
            listShow: function listShow(index) {
                this.editModal = true;
            },

            // 关闭策略 弹窗
            closeStorage: function closeStorage() {
                this.editModal = false;
            },

            // 列表删除事件
            listRemove: function listRemove(index) {
                var _this9 = this;

                alertDialog.confirmBox({
                    title: this.i18n.delStrategy,
                    detail: this.i18n.confirmDelete + '“' + this.listData[index].name + '” ？',
                    confirm: this.i18n.confirm,
                    cancel: this.i18n.cancel,
                    confirmFn: function confirmFn() {
                        var params = { names: [_this9.listData[index].name] };
                        _this9.toRemove(params).then(function () {
                            simpleDialog.showBox({
                                boxType: 'ok',
                                time: 2000,
                                text: '' + _this9.i18n.deleted
                            });
                            _this9.getData();
                        })['catch'](function (err) {
                            simpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: '' + _this9.i18n.deleteFail + err
                            });
                        });
                    },
                    cancelFn: function cancelFn() {}
                });
            },

            // 执行删除
            toRemove: function toRemove(params) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        type: 'POST',
                        url: DELETE_STORAGE_URL,
                        data: JSON.stringify(params),
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && '00' === response.error_code) {
                                resolve();
                            }
                        },
                        error: function error(err) {
                            reject(err && err.error_msg ? err.error_msg : '');
                        }
                    });
                });
            },

            // 条件添加一条
            addLine: function addLine(groupIndex, index) {
                var item = { type: '1', key: '', title: '', operator: '==', value: '', rel_operator: '||', options: [], node: null };
                this.currentStorage.groups[groupIndex].conditions.splice(index + 1, 0, item);
            },

            // 条件删除一条
            removeLine: function removeLine(groupIndex, index) {
                this.currentStorage.groups[groupIndex].conditions.splice(index, 1);
            },

            // 选择框事件监听
            group_e_1_change: function group_e_1_change(type, condition) {
                if (type == 1) {
                    condition.key = '';
                    condition.value = '';
                    condition.title = '';
                } else {
                    condition.key = 'local';
                    condition.value = '';
                    condition.title = '';
                }
            },

            //当第一栏是测点 打开选择 测点选择弹窗
            openSelectModal: function openSelectModal(isAction, currentElement) {
                var _this10 = this;

                // 打开树弹窗时 记录是不是动作选择
                this.isAction = isAction;
                this.currentElement = currentElement; // 引用当前编辑的一列
                this.treeModal = true;
                this.searchKey = '';
                setTimeout(function () {
                    $('.search-box input').focus();
                    treeObj = $.fn.zTree.init($('#tree-box'), setting, treeData);
                    _this10.showSpotPosition(_this10.currentElement.key);
                }, 100);
            },

            // 回显函数 逻辑 当前测点的 resource_id ==> device的resource_id
            showSpotPosition: function showSpotPosition(id) {
                var deviceId = id.split('_')[0] + '_' + id.split('_')[1];
                var deviceNode = treeObj.getNodeByParam('resource_id', deviceId);
                if (deviceNode) {
                    (function () {
                        var toUpdate = function toUpdate() {
                            if (isAjaxing) {
                                setTimeout(function () {
                                    isAjaxing = deviceNode.isAjaxing;
                                    toUpdate();
                                }, 100);
                            } else {
                                (function () {
                                    var targetNode = treeObj.getNodeByParam('resource_id', id);
                                    if (targetNode) {
                                        treeObj.checkNode(targetNode, true);
                                        setTimeout(function () {
                                            treeObj.selectNode(targetNode, true);
                                        }, 100);
                                    }
                                })();
                            }
                        };

                        treeObj.expandNode(deviceNode, true);
                        var isAjaxing = deviceNode.isAjaxing;
                        toUpdate();
                    })();
                }
            },

            // 修改或者新建策略保存按钮
            saveStorageBtn: function saveStorageBtn() {
                var _this11 = this;

                var valid = this.validStorage();
                if (valid !== true) {
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: '' + valid
                    });
                    return;
                }

                var saveObj = this.collectData();

                // 更新时需要传去修改前的name
                if (!this.isNew && this.beforeUpdate) {
                    saveObj.last_name = this.beforeUpdate.name;
                }

                this.saveOrUpdateStorage(this.isNew, saveObj).then(function () {
                    simpleDialog.showBox({
                        boxType: 'ok',
                        time: 2000,
                        text: '' + (_this11.isNew ? _this11.i18n.news : _this11.i18n.updates)
                    });
                    // 刷新列表
                    _this11.getData();
                    _this11.editModal = false;
                })['catch'](function (err) {
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: (_this11.isNew ? _this11.i18n.newFailed : _this11.i18n.updateFailed) + ' ' + err
                    });
                });
            },

            /**
             * @Params collect 收集数据 给请求
             */
            collectData: function collectData() {
                var params = { name: this.currentStorage.name, groups: [], action: {} };
                this.currentStorage.groups.forEach(function (item) {
                    var group = { conditions: [], operator: item.operator };
                    item.conditions.forEach(function (it) {
                        var option = {
                            type: it.type == 1 ? 'value' : 'time',
                            key: it.type == 1 && it.node ? it.node.resource_id : it.key,
                            operator: it.operator,
                            value: it.value,
                            rel_operator: it.rel_operator
                        };
                        if (option.key) {
                            group.conditions.push(option);
                        }
                    });
                    if (group.conditions.length) {
                        params.groups.push(group);
                    }
                });
                params.action = {
                    type: 'value',
                    key: this.currentStorage.action.node ? this.currentStorage.action.node.resource_id : this.currentStorage.action.key,
                    operator: this.currentStorage.action.operator,
                    value: this.currentStorage.action.value
                };
                return params;
            },
            /**
             * @Params 新增或者更新策略 调用
             * @Return Promise
             */
            saveOrUpdateStorage: function saveOrUpdateStorage(isNew, params) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        type: 'POST',
                        url: isNew ? ADD_STORAGE_URL : UPDATE_STORAGE_URL,
                        data: JSON.stringify(params),
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && '00' === response.error_code) {
                                resolve(response);
                            }
                        },
                        error: function error(err) {
                            reject(err && err.error_msg ? err.error_msg : '');
                        }
                    });
                });
            },

            // close tree modal
            closeTreeModel: function closeTreeModel() {
                this.treeModal = false;

                /* @{} 及时清空引用*/
                this.checkedTreeNode = null;
                this.currentElement = null;
            },

            // 选择测点过后 确定按钮
            confirmTest: function confirmTest() {
              var checkedNodes = treeObj.getCheckedNodes();
              if (checkedNodes.length === 0) {
                simpleDialog.showBox({
                  boxType: "warn",
                  time: 2000,
                  text: this.i18n.selectSpot,
                });
                return;
              }
              this.checkedTreeNode = checkedNodes[0];
              this.currentElement.key = this.checkedTreeNode.resource_id;
              this.currentElement.title = this.checkedTreeNode.name;
              this.currentElement.node = Object.assign(
                {},
                this.checkedTreeNode
              );
              this.currentElement.options = []; // 选项初始化
              this.currentElement.value = ""; // 赋值初始化

              // 当前选择的有mapper时 需要进行赋值上 options上
              if (this.checkedTreeNode.mapper) {
                var options = this.checkedTreeNode.mapper
                  .split(";")
                  .map(function (item) {
                    var strs = item.split("=");
                    return { label: strs[1], value: strs[0] };
                  });
                this.currentElement.options = options;
              }
              this.currentElement.node = JSON.parse(
                JSON.stringify(this.checkedTreeNode)
              );
              // 及时清空引用
              this.checkedTreeNode = null;
              this.currentElement = null;
              this.treeModal = false;
            },

            // 初始化树的参数 调用组合成配置树
            initTree: function initTree() {
                this.getTreeData().then(function (data) {
                    handleTreeData(data);
                })['catch'](function () {});
            },

            // 请求树参数
            getTreeData: function getTreeData() {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        url: GET_DEVICE_URL,
                        type: 'GET',
                        async: false,
                        processData: false,
                        contentType: "*/*;charset=UTF-8",
                        success: function success(response) {
                            if (response && response.error_code != "00") {
                                if (response.error_msg) {
                                    simpleDialog.showBox({
                                        boxType: 'error',
                                        time: 2000,
                                        text: response.error_msg
                                    });
                                }
                                return;
                            }
                            resolve(response.data.devices);
                        },
                        error: function error(_error4) {
                            if (_error4.error_msg) {
                                simpleDialog.showBox({
                                    boxType: 'error',
                                    time: 2000,
                                    text: _error4.error_msg
                                });
                            }
                            reject(false);
                        }
                    });
                });
            },

            // 时间格式化
            formatDate: function formatDate(datetime) {
                if (!datetime) {
                    return '';
                }
                var is10 = datetime.toString().length === 10;
                var date = new Date(is10 ? Number(datetime) * 1000 : Number(datetime)); //时间戳为10位需*1000，时间戳为13位的话不需乘1000
                var year = date.getFullYear(),
                    month = ("0" + (date.getMonth() + 1)).slice(-2),
                    sdate = ("0" + date.getDate()).slice(-2),
                    hour = ("0" + date.getHours()).slice(-2),
                    minute = ("0" + date.getMinutes()).slice(-2),
                    second = ("0" + date.getSeconds()).slice(-2);
                var result = year + "-" + month + "-" + sdate + " " + hour + ":" + minute + ":" + second;
                return result;
            },

            /*
            * @@业务 验证策略参数
            *
            * 1. 策略名称长度 <= 32 任意字符
            *
            * 2. 条件数组中值都是必填 当type为时间是 输入的value要 符合 hh:mm:ss
            *
            * 3. 当组之间是与时，两组都必须符合参数条件
            *
            * @Return{ true or string-Error_msg }
            *
            * */
            validStorage: function validStorage() {
                var _this12 = this;
                var reg = /^[^~`!@$#￥》《%&\^={}\[\]:;'"<>,\?|\/\\]*$/;
                // 策略名称
                if (this.currentStorage.name == '') {
                    return this.i18n.strategyName;
                }
                if (!reg.test(this.currentStorage.name)) {
                    return this.i18n.strategyNameStr;
                }
                // 策略名不可重复
                var hasSameName = undefined;
                if (this.isNew) {
                    hasSameName = this.listData.some(function (item) {
                        return item.name === _this12.currentStorage.name;
                    });
                } else {
                    hasSameName = this.listData.filter(function (item) {
                        return item.name != _this12.beforeUpdate.name;
                    }).some(function (item) {
                        return item.name === _this12.currentStorage.name;
                    });
                }
                if (hasSameName) {
                    return this.i18n.hasSameName;
                }

                if (this.currentStorage.name.length >= 32) {
                    return this.i18n.lengthLimit;
                }

                // 当组与组之间为 与 关系时，必须要全部填写正确
                if (this.currentStorage.groups[0].operator == '&&') {
                    // 验证组中 每一项
                    var flag = true;
                    var error_str = '';
                    for (var i = 0; i < this.currentStorage.groups.length; i++) {
                        var loop = true;
                        for (var j = 0; j < this.currentStorage.groups[i].conditions.length; j++) {
                            var item = this.currentStorage.groups[i].conditions[j];
                            if (!item.key) {
                                flag = false;
                                loop = false;
                                error_str = '' + this.i18n.conditionGroup + (i + 1) + ' - ' + (j + 1) + this.i18n.nameEmpty;
                                break;
                            }
                            if (!item.value) {
                                flag = false;
                                loop = false;
                                error_str = '' + this.i18n.conditionGroup + (i + 1) + ' - ' + (j + 1) + this.i18n.valueEmpty;
                                break;
                            }
                            if (item.type == 2 && !/([0-1]?[0-9]|2[0-3]):([0-5][0-9]):([0-5][0-9])$/.test(item.value)) {
                                flag = false;
                                loop = false;
                                error_str = '' + this.i18n.conditionGroup + (i + 1) + ' - ' + (j + 1) + this.i18n.formatError;
                                break;
                            }
                        }
                        if (!loop) {
                            break;
                        }
                    }

                    if (!flag) {
                        return error_str;
                    }
                } else {
                    // 当组与组之间为 或 关系时，要求第二组只要有填写，就必须正确
                    var flag = true;
                    var error_str = '';
                    for (var i = 0; i < this.currentStorage.groups[0].conditions.length; i++) {
                        var item = this.currentStorage.groups[0].conditions[i];
                        if (!item.key) {
                            flag = false;
                            error_str = this.i18n.conditionGroup + ' 1 - ' + (i + 1) + this.i18n.nameEmpty;
                            break;
                        }
                        if (!item.value) {
                            flag = false;
                            error_str = this.i18n.conditionGroup + ' 1 - ' + (i + 1) + this.i18n.valueEmpty;
                            break;
                        }
                        if (item.type == 2 && !/([0-1]?[0-9]|2[0-3]):([0-5][0-9]):([0-5][0-9])$/.test(item.value)) {
                            flag = false;
                            error_str = this.i18n.conditionGroup + ' 1 - ' + (i + 1) + this.i18n.formatError;
                            break;
                        }
                    }
                    if (!flag) {
                        return error_str;
                    }
                    for (var j = 0; j < this.currentStorage.groups[1].conditions.length; j++) {
                        var item = this.currentStorage.groups[1].conditions[j];
                        if (item.key && !item.value) {
                            flag = false;
                            error_str = this.i18n.conditionGroup + ' 2 - ' + (j + 1) + this.i18n.valueEmpty;
                            break;
                        }
                        if (item.key && item.type == 2 && !/([0-1]?[0-9]|2[0-3]):([0-5][0-9]):([0-5][0-9])$/.test(item.value)) {
                            flag = false;
                            error_str = this.i18n.conditionGroup + ' 2 - ' + (j + 1) + this.i18n.formatError;
                            break;
                        }
                    }
                    if (!flag) {
                        return error_str;
                    }
                }

                //  策略动作 两项 名称  值
                if (!this.currentStorage.action.key) {
                    return this.i18n.actionName;
                }
                if (!this.currentStorage.action.value) {
                    return this.i18n.actionValue;
                }

                return true;
            },
            // 重设 策略数据模型
            resetDataModel: function resetDataModel() {
                this.currentStorage = {
                    name: '',
                    groups: [{
                        conditions: [{
                            type: '1',
                            key: '',
                            title: '',
                            operator: '==',
                            value: '',
                            rel_operator: '||',
                            options: [],
                            node: null
                        }],
                        operator: '||'
                    }, {
                        conditions: [{
                            type: '1',
                            key: '',
                            title: '',
                            operator: '==',
                            value: '',
                            rel_operator: '||',
                            options: [],
                            node: null
                        }],
                        operator: '||'
                    }],
                    action: {
                        type: 'value',
                        key: '',
                        title: '',
                        operator: '==',
                        value: '',
                        options: [],
                        node: null
                    }
                };
            }
        }
    });

    function handleTreeData(resource) {
        if (resource) {
            var sortArray;
            var i;
            var idList;
            var subsystem_nodes;
            var i, n;
            var node;
            var transfer;
            var newNode;
            var transferGroup;
            var transferGroupValue;
            var transferGroupName;
            var transferGroupLength;
            var k;
            var transferValue;
            var transferName;
            var subNode;
            var subsystem_node_status;

            (function () {
                if (!config_ui_data) {
                    getConfigUI();
                }
                var data = [{
                    ci_type: "0",
                    icon: "../../images/treeicon/proj.png",
                    isParent: true,
                    name: "监控系统",
                    open: true,
                    resource_id: "project_root",
                    title: "监控系统",
                    chkDisabled: true
                }];

                sortArray = [];

                for (i = 0; i < resource.length; i++) {
                    sortArray.push(resource[i]);
                }
                if (typeof sortNodes == 'function') {
                    sortArray = sortNodes(sortArray);
                }
                idList = [];
                subsystem_nodes = [];

                for (i = 0, n = 0; i < sortArray.length; i++) {
                    node = sortArray[i];

                    node.isParent = true;
                    node.chkDisabled = true;
                    if (node.ci_type == xe.Const.LINK_UPDATED || node.subsystem_type == 0) {
                        node.icon = "../../images/treeicon/2.png";
                    } else {
                        node.icon = "../../images/treeicon/opc-refresh3.png";
                    }
                    if (node.is_subsystem == 1) {
                        subsystem_nodes.push({
                            resource_id: node.resource_id
                        });
                    }
                    if (node.ci_type == '2') {
                        getAllTransfers();
                        transfer = getValueByKey(node.transfer, "transfer");

                        if (transfer && transfers[transfer] && transfer.indexOf("xbroker/xsouth") < 0) {
                            newNode = {};

                            if (idList.indexOf(transfer) == -1) {
                                newNode.isParent = true;
                                newNode.name = transfers[transfer].title;
                                newNode.title = newNode.name;
                                newNode.resource_id = transfer;
                                newNode.parent_id = "project_root";
                                newNode.chkDisabled = true;
                                data.push(newNode);
                                idList.push(transfer);
                            }
                            if (transfers[transfer].group && transfers[transfer].group != "") {
                                transferGroup = transfers[transfer].group.split(",");
                                transferGroupValue = "";
                                transferGroupName = "";
                                transferGroupLength = transferGroup.length;

                                for (k = 0; k < transferGroupLength; k++) {
                                    transferValue = getValueByKey(node.transfer, transferGroup[k]);
                                    transferName = transferValue;

                                    if (transferGroup[k] == "com") {
                                        if (!config_sys_com) {
                                            getConfigSysCom();
                                        }
                                        if (config_sys_com[transferValue]) {
                                            transferName = config_sys_com[transferValue];
                                        }
                                    }
                                    transferGroupValue = transfer + '_' + transferGroupValue + transferValue + "_";
                                    transferGroupName = transferGroupName + transferName + "_";
                                }
                                while (transferGroupValue[transferGroupValue.length - 1] == "_") {
                                    transferGroupValue = transferGroupValue.substring(0, transferGroupValue.length - 1);
                                }
                                while (transferGroupName[transferGroupName.length - 1] == "_") {
                                    transferGroupName = transferGroupName.substring(0, transferGroupName.length - 1);
                                }
                                if (transferGroupValue == "" || transferGroupValue[0] == "_") {
                                    node.parent_id = transfer;
                                } else {
                                    if (idList.indexOf(transferGroupValue) == -1) {
                                        subNode = {};

                                        subNode.isParent = true;
                                        subNode.name = transferGroupName;
                                        subNode.title = transferGroupName;
                                        subNode.resource_id = transferGroupValue;
                                        subNode.parent_id = transfer;
                                        subNode.chkDisabled = true;
                                        node.parent_id = transferGroupValue;
                                        data.push(subNode);
                                        idList.push(transferGroupValue);
                                    } else {
                                        node.parent_id = transferGroupValue;
                                    }
                                }
                            } else {
                                node.parent_id = transfer;
                            }
                        } else if (node.config_id && virtualServiceNodeList.indexOf(node.config_id) != -1) {
                            node.parent_id = node.config_id;
                        }
                    }
                    node.title = getNodeName(node);
                    node.name = getNodeLimitName(node);
                    node.chkDisabled = true;
                    data.push(node);
                }
                subsystem_node_status = getLinkNodeStatus(subsystem_nodes);

                subsystem_node_status.forEach(function (item, index, array) {
                    for (var k = 0; k < data.length; k++) {
                        if (data[k].resource_id == item.resource_id && item.status == 0) {
                            data[k].icon = "../../images/treeicon/opc-interrupt.png";
                            break;
                        }
                    }
                });
                if (sortSpaces) {
                    data = sortSpaces(data);
                }
                treeData = data;
            })();
        }
    }
    /**
     * 获取所有 transfer
     */
    function getAllTransfers() {
        if (!config_ui_data) {
            getConfigUI();
        }
        if (!transfers) {
            transfers = {};
            for (var j = 0; j < config_ui_data.length; j++) {
                transfers[config_ui_data[j].id] = config_ui_data[j];
            }
        }
    }
    /* 获取 config_ui.json 文件 */
    function getConfigUI() {
        $.ajax({
            url: "/device_template/config_ui.json",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function success(data) {
                if (data.groups) {
                    for (var i = 0; i < data.groups.length; i++) {
                        if (data.groups[i].id == 'transfer') {
                            config_ui_data = data.groups[i].dialogs;
                            break;
                        }
                    }
                }
            }
        });
    }
    /**
     * 从 key=value 以 ;(分号) 拼接的字符串中根据 key 获取 value
     */
    function getValueByKey(kv, key) {
        var reValue = "";
        var tmp = kv.split(";");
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
        return reValue;
    }
    /**
     * 获取 config_sys_com.json 文件
     */
    function getConfigSysCom() {
        $.ajax({
            url: "/api/v2/system/comlist",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function success(data) {
                if (data) {
                    config_sys_com = data.data;
                }
            }
        });
    }
    function getLinkNodeStatus(resource_id) {
        if (resource_id.length == 0) {
            return [];
        }
        var options = {
            resources: resource_id
        };
        var status = [];
        $.ajax({
            url: "/api/v2/tsdb/status/last",
            type: "post",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(options),
            async: false,
            processData: false,
            success: function success(data) {
                if (data.error_code == "00") {
                    status = data.data.resources;
                }
            },
            error: function error() {}
        });
        return status;
    }
    function asyncEditDataFilter(treeId, parentNode, childNodes) {
        childNodes = childNodes.data;
        if (childNodes && childNodes.length > 0) {
            var nodes = [];
            //测点重新排序
            if (typeof sortNodes == 'function') {
                childNodes = sortNodes(childNodes);
            }
            for (var i = 0; i < childNodes.length; i++) {
                var node = childNodes[i];
                var type = node.ci_type || node.type;
                node.title = getNodeName(node);
                node.name = getNodeLimitName(node);

                //告警（4）和配置（5）的测点不显示
                if (type == 3 && (node.spot_type == 5 || node.spot_type == 4)) {
                    continue;
                }
                if (type == 5 && node.space_type > 6) {
                    continue;
                }

                // isAction  是不是进行选择动作进行动态过滤
                var isAction = vm.$data.isAction;
                if (isAction) {
                    if (node.spot_type != 3) {
                        continue;
                    }
                    if (node.access == 'r') {
                        continue;
                    }
                }

                if (type == xe.Const.CITYPE_SPOT) {} else if (type == xe.Const.CITYPE_DEVICE) {
                    node.isParent = true;
                } else if (type == xe.Const.CITYPE_SPACE) {
                    node.isParent = true;
                }
                setLinkTreeNodeIcon(node);
                if (type == xe.Const.CITYPE_OPC) {
                    node.isParent = true;
                    node.icon = "../../images/treeicon/2.png";
                    setTimeout(function () {
                        executeGetCMDB();
                    }, 5000);
                }
                node.icon = addNodeIcon(node);
                nodes.push(node);
            }
            childNodes = nodes;
        } else {
            parentNode.open = false;
            parentNode.zAsync = false;
            treeObj.updateNode(parentNode);
            setTimeout(function () {
                treeObj.expandNode(parentNode, false);
            }, 500);
        }
        return childNodes;
    }
    /* 设置连接树节点图标 */
    function setLinkTreeNodeIcon(node) {
        var _type = node.ci_type;
        var group = node.space_type;
        if (_type == 5) {
            var img = _type + "_" + group;
            node.icon = "../../images/treeicon/" + img + ".png";
        } else if (_type == 2) {
            node.icon = "../../images/treeicon/" + _type + ".png";
        } else if (_type == 3) {
            node.icon = "../../images/treeicon/3.png";
        } else if (_type == 6) {
            node.icon = "/images/treeicon/6_1.png";
        }
    }
    function executeGetCMDB() {
        var _self = this;
        var len = this.cmdbNodes.length;
        var arrayId = [];
        if (len > 0) {
            var ids = "";
            for (var i = 0; i < len; i++) {
                arrayId[i] = _self.cmdbNodes[i].resource_id;
            }
            _self.cmdbNodes = [];
            $.ajax({
                url: GET_DEVICE_INFO_URL + arrayId[0],
                type: "get",
                contentType: "*/*;charset=UTF-8",
                processData: false,
                success: function success(data) {
                    if (data && data.error_code != "00") {
                        if (data.error_msg) {
                            // dialog.floatTips(data.error_msg);
                        }
                        return;
                    }
                    if (data && data.data) {
                        data = data.data;
                        var len = data && data.length;
                        for (var i = len - 1; i >= 0; i--) {
                            var d = data[i].attributes;
                            var node = treeObj.getNodeByParam("resource_id", d.resource_id);
                            if (node) {
                                //最新的设计中updated为2表示刷新完成
                                if (node.resource_id == xe.Const.LINK_UPDATED || node.subsystem_type == 0) {
                                    node.icon = "../../images/treeicon/2.png";
                                } else {
                                    node.icon = "../../images/treeicon/opc-refresh3.png";
                                    // _self.cmdbNodes.push(node);
                                }
                                treeObj.updateNode(node);
                            }
                        }
                    }
                    setTimeout(function () {
                        executeGetCMDB();
                    }, 5000);
                }, error: function error() {
                    setTimeout(function () {
                        executeGetCMDB();
                    }, 5000);
                }
            });
        }
    }
    function showTreeBySearch(key) {
        var treeArr = treeObj.getNodes();
        var showAll = !key || key.length == 0; // 没有关键字就展示全部
        key = key.toLocaleLowerCase(); // 全部转换成小写，用于不区分大小写
        setNodeShowStatus(treeArr, showAll);
        // 设置节点的展示状态
        function setNodeShowStatus(nodes, showAllFlag) {
            for (var i = 0; i < nodes.length; i++) {
                var node = nodes[i];
                if (node) {
                    var name = node.name.toLocaleLowerCase(); // 全部转换成小写，用于不区分大小写
                    // 设备节点&&名称包含搜索关键字，则展示，否则不展示
                    if (showAllFlag || node.ci_type == '2' && name.indexOf(key) > -1) {
                        treeObj.showNode(node);
                        setParentNodeStatus(node, showAllFlag);
                        if (showAllFlag) {
                            // 只展开根节点
                            treeObj.expandNode(node, node.resource_id == 'project_root');
                        }
                    } else {
                        treeObj.hideNode(node);
                    }
                    if (node.isParent && node.children && node.children.length > 0) {
                        setNodeShowStatus(node.children, showAllFlag);
                    }
                }
            }
        }

        function setParentNodeStatus(node, showAllFlag) {
            var parentNode = node.getParentNode();
            if (parentNode && parentNode.isHidden) {
                treeObj.showNode(parentNode);
                if (!showAllFlag) {
                    treeObj.expandNode(parentNode, true);
                }
                setParentNodeStatus(parentNode, showAllFlag);
            }
        }
    }

    function clickHandle(event, id, treeNode) {
        treeObj.checkNode(treeNode);
    }

    function expandHandle(event, id, treeNode) {
        if (treeNode.children && treeNode.children.length) {
            treeObj.showNodes(treeNode.children);
        }
    }
});

//# sourceMappingURL=linkage_storage.js.map