'use strict';

require(['jquery', 'i18n!page/link_capture_AU/nls/vars', 'vue2', 'alert_dialog', 'simple_dialog', 'zTree', 'iview', 'iview/locale', 'zTree-hide', 'commandTree', 'cTreeUtil'], function ($, vars, Vue, alertDialog, simpleDialog, zTree, iview, locale, ztreHide, commandTree, cTreeUtil) {

    var START_CAPTURE_URL = '/api/v3/project/device/task'; // 启动抓包 地址  post
    var CAPTURE_CONFIG_URL = '/api/v3/project/device/task'; // 获取抓包配置 get
    var CAPTURE_COMMAND_URL = '/api/v3/project/device/task/command'; // 获取抓包命令 tree get
    var CHECK_TFCARD_URL = '/api/v3/project/device/local_storage?resource_id='; // 获取采集器是否支持TF卡 用于初始化“存储位置”选项
    var EXPORT_CAPTURE_URL = '/api/v2/driver/task/export?resource_id='; // 导出操作

    var IP_regx = /^(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])$/;
    var PORT_regx = /^([0-9]|[1-9]\d|[1-9]\d{2}|[1-9]\d{3}|[1-5]\d{4}|6[0-4]\d{3}|65[0-4]\d{2}|655[0-2]\d|6553[0-5])$/;
    var DURATION_regx = /^[1-9]\d*$/;

    // tree 设置
    var treeSetting = {
        view: {
            nameIsHTML: false
            // showIcon: false,
            // showLine: false
        },
        check: {
            enable: true
        },
        edit: {
            enable: false,
            drag: {
                isCopy: false,
                isMove: false
            }
        },
        data: {
            simpleData: {
                idKey: "id",
                enable: true,
                pIdKey: "pid"
            }
        },
        callback: {
            onCheck: nodeCheckHandle
        }
    };

    // tree 对象
    var tree = null;

    Vue.use(iview, { locale: locale['default'] });
    var vm = new Vue({
        el: '#app',
        data: function data() {
            return {
                i18n: vars,
                resource_id: '',
                searchCommands: '', // unuse
                selectedCommands: [],
                isValidParam: false,
                pageModel: {
                    ip: '', // string  接收抓包数据端IP
                    port: '', // int 接收抓包数据端端口
                    duration: '', // 抓包持续时间
                    commands: '', // 抓包的命令
                    status: 0, // 状态；1，启动；0，停止；null，未初始化
                    only_abnormal: 1,	// 仅抓异常包，0：不开启；1：开启
	                recycle_capture: 0,	// 循环抓包，0：不开启；1：开启,
                    mode: 1 // 存储位置 0：本地存储，1：远端存储
                },
                ruleValidate: {
                    ip: [{ validator: this.validIP, trigger: 'blur' }],
                    port: [{ validator: this.validIPort, trigger: 'blur' }],
                    duration: [{ validator: this.validDuration, trigger: 'blur' }]
                },
                treeObj: null,
                commandsTree: null,
                searchConfig: {
                    model: '',
                    loading: false,
                    options: []
                },
                storageLocationOpts: [
                    {
                        value: 1,
                        label: '远端存储'
                    },
                    {
                        value: 0,
                        label: '本机存储（依赖TF卡）'
                    },
                ],
                showExportBtn: false,
                taskMode: 0,
            };
        },
        watch: {
            'pageModel': {
                handler: function handler() {
                    this.isValidParam = this.validParam();
                },
                deep: true
            },
            'selectedCommands': function selectedCommands() {
                this.isValidParam = this.validParam();
            },
            'pageModel.status': {
                handler: function handler(val) {
                    window.parent.postMessage(JSON.stringify({status: val, showExportBtn: vm.canExport}), '*');
                }
            }
        },
        computed: {
            canExport() {
                return this.taskMode === 0 && this.showExportBtn;
            }
        },
        mounted: function mounted() {
            this.commandsTree = [{ id: 'root', pid: 'parent', name: this.i18n.all, open: true }];
            this.resource_id = this.getQueryString('resource_id');
            this.initTree();
        },
        methods: {
            checkTFCard: function checkTFCard() {
                let _this = this;
                return new Promise(function(resolve, reject) {
                    $.ajax({
                        url: CHECK_TFCARD_URL + _this.resource_id,
                        type: 'GET',
                        success: function success(response) {
                            resolve(response);
                        },
                        error: function error() {
                            reject('error');
                        }
                    });
                })
            },
            // changeMode: function changeMode(val) {
                // this.$refs.form.resetFields();
                // this.pageModel.mode = val;
                // this.ruleValidate = [];
            // },
            // 初始化当前设备抓包参数
            initConfig: function initConfig() {
                var _this = this;
                this.checkTFCard().then(function(res) {
                    if (res.data && res.data.local_storage === '0') { // 不支持本地存储
                        _this.storageLocationOpts.splice(1, 1);
                    }
                    _this.getCaptureConfig(_this.resource_id).then(function (response) {
                        // 使用当前  返回值中data 和 commands判断设备初始化有无设置抓包参数
                        if (response.data.ip !== '' && response.data.commands !== '') {
                            _this.taskMode = response.data.mode;
                            _this.setPageModel(response.data);
                            _this.initCheckNode(response.data.commands);
                        }
                        window.parent.postMessage(JSON.stringify({status: vm.pageModel.status, showExportBtn: vm.canExport}), '*');
                    })['catch'](function () {
                        window.parent.postMessage(JSON.stringify({status: vm.pageModel.status, showExportBtn: vm.canExport}), '*');
                        // simpleDialog.error(this.i18n.initParamError)
                    });
                }).catch(function(error) {
                    _this.storageLocationOpts.splice(1, 1);
                });
            },
            setPageModel: function setPageModel(obj) {
                Object.assign(this.pageModel, obj);
            },
            initCheckNode: function initCheckNode(commands) {
                var _this2 = this;

                if (commands) {
                    if (commands.includes(',')) {
                        commands.split(',').forEach(function (item) {
                            var node = _this2.treeObj.getNodeByParam('id', item, null);
                            _this2.treeObj.checkNode(node, true, true);
                            _this2.selectedCommands.push(node);
                        });
                    } else {
                        var node = this.treeObj.getNodeByParam('id', commands, null);
                        this.treeObj.checkNode(node, true, true);
                        this.treeObj.expandNode(node, true);
                        this.selectedCommands.push(node);
                    }
                }
            },
            getCaptureConfig: function getCaptureConfig(resource_id) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        url: CAPTURE_CONFIG_URL,
                        type: 'GET',
                        data: { resource_id: resource_id },
                        success: function success(response) {
                            resolve(response);
                        },
                        error: function error() {
                            reject('error');
                        }
                    });
                });
            },
            onChangeItem: function onChangeItem(option) {
                this.handleSearch(option);
            },
            remoteMethod: function remoteMethod(query) {
                var _this3 = this;

                if (query !== '') {
                    this.searchConfig.loading = true;
                    setTimeout(function () {
                        _this3.searchConfig.loading = false;
                        var treeObj = $.fn.zTree.getZTreeObj('tree');
                        var nodes = treeObj.transformToArray(treeObj.getNodes());
                        var list = nodes.map(function (item) {
                            return {
                                value: item.name,
                                label: item.name
                            };
                        });
                        _this3.searchConfig.options = list.filter(function (item) {
                            return item.label.toLowerCase().indexOf(query.toLowerCase()) > -1;
                        });
                    }, 200);
                } else {
                    this.options = [];
                }
            },
            // 获取 上层传递参数
            getQueryString: function getQueryString(key) {
                var reValue = "";
                var search = document.location.search;
                var tmp = search.substr(1).split("&");
                for (var i = 0; i < tmp.length; i++) {
                    var param = tmp[i].split("=");
                    if (param[0] == key && param[1] != "") {
                        reValue = param[1];
                        break;
                    }
                }
                return reValue;
            },
            // 初始化指令树
            initTree: function initTree() {
                var _this4 = this;

                this.getTestTreeData(this.resource_id).then(function (response) {
                    if (response.data && response.data.commands && response.data.commands.length) {
                        _this4.buildTreeData(response.data.commands);
                        _this4.treeObj = $.fn.zTree.init($('#tree'), treeSetting, _this4.commandsTree);
                        tree = _this4.treeObj;
                        _this4.initConfig();
                    }
                })['catch'](function () {
                    simpleDialog.error(_this4.i18n.initCommandTreeError);
                });
            },
            getTestTreeData: function getTestTreeData(resource_id) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        url: CAPTURE_COMMAND_URL,
                        type: 'GET',
                        data: { resource_id: resource_id },
                        success: function success(response) {
                            resolve(response);
                        },
                        error: function error() {
                            reject('error');
                        }
                    });
                });
            },
            // 构建树数据  simpleData
            buildTreeData: function buildTreeData(origin) {
                var _this5 = this;

                if (Array.isArray(origin)) {
                    origin.forEach(function (item) {
                        var node = { id: item.id, pid: 'root', name: item.desc, resource: JSON.parse(JSON.stringify(item)) };
                        _this5.commandsTree.push(node);
                        var spots = item.spots && item.spots.length ? item.spots : [];
                        spots.forEach(function (spot, i) {
                            var detail = { id: spot + '__' + i, pid: node.id, name: spot, nocheck: true };
                            _this5.commandsTree.push(detail);
                        });
                    });
                }
            },
            // 搜索指令
            handleSearch: function handleSearch(name) {
                var treeObj = $.fn.zTree.getZTreeObj('tree');
                if (name) {
                    var node = treeObj.getNodeByParam("name", name);
                    treeObj.selectNode(node);
                    if (node.pid != 'root') {
                        var _parent = treeObj.getNodeByParam("pid", node.pid);
                        treeObj.expandNode(_parent, true);
                    } else {
                        treeObj.expandNode(node, true);
                    }
                }
            },
            // 启动 or 停止
            handleStart: function handleStart() {
                var _this6 = this;

                if (this.pageModel.status === 0) {
                    this.$refs.form.validate();
                    if (!this.isValidParam) {
                        simpleDialog.error(this.i18n.valid);
                        return;
                    }
                }
                this.selectedCommands = this.treeObj.getCheckedNodes(true);
                var params = {
                    resource_id: this.resource_id,
                    ip: this.pageModel.mode === 1 ? this.pageModel.ip : '127.0.0.1',
                    port: this.pageModel.mode === 1 ?  this.pageModel.port : '8080',
                    duration: this.pageModel.duration,
                    // 过滤掉 root 根节点不是有效的测点
                    commands: this.selectedCommands.filter(function (node) {
                        return node.id != 'root';
                    }).map(function (item) {
                        return item.id;
                    }).join(','),
                    status: this.pageModel.status ? 0 : 1, // 如果是启动  对应这个就是去停止 如果停止的那就是去启动
                    only_abnormal: this.pageModel.only_abnormal ? 1 : 0,
                    recycle_capture: this.pageModel.recycle_capture ? 1 : 0,
                    mode: this.pageModel.mode
                };
                this.save(params).then(function (response) {
                    if (response && response.error_code === '00') {
                        _this6.taskMode = _this6.pageModel.mode;
                        if (!_this6.pageModel.status) {
                            _this6.pageModel.status = 1;
                            simpleDialog.success(_this6.i18n.started);
                            _this6.showExportBtn = false;
                        } else {
                            simpleDialog.success(_this6.i18n.toStop);
                            _this6.pageModel.status = 0;
                            _this6.showExportBtn = true;
                        }
                    } else {
                        simpleDialog.error((_this6.pageModel.status ? _this6.i18n.stopError : (_this6.i18n.startError + (error.error_msg ?? ''))) + ' \n                            ' + _this6.i18n.message + ' ' + response.error_code + ' ~ ' + response.error_msg);
                    }
                })['catch'](function (error) {
                    if (!_this6.pageModel.status) {
                        simpleDialog.error(_this6.i18n.startError + (error.error_msg ?? ''));
                    } else {
                        simpleDialog.error(_this6.i18n.stopError);
                    }
                });
            },
            save: function save(params) {
                return new Promise(function (resolve, reject) {
                    $.ajax({
                        url: START_CAPTURE_URL,
                        type: 'POST',
                        data: JSON.stringify(params),
                        success: function success(response) {
                            resolve(response);
                        },
                        error: function error(_error) {
                            reject(_error);
                        }
                    });
                });
            },
            validIP: function validIP(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.ipInputEmpty));
                } else if (!IP_regx.test(value)) {
                    callback(new Error(this.i18n.ipInputError));
                } else {
                    callback();
                }
            },
            validIPort: function validIPort(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.portInputEmpty));
                } else if (!PORT_regx.test(value)) {
                    callback(new Error(this.i18n.portInputError));
                } else {
                    callback();
                }
            },
            validDuration: function validDuration(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.durationEmpty));
                } else if (!DURATION_regx.test(value)) {
                    callback(new Error(this.i18n.durationInputError));
                } else {
                    callback();
                }
            },
            validParam: function validParam() {
                var ipValid = this.pageModel.ip && IP_regx.test(this.pageModel.ip);
                var portValid = this.pageModel.port && PORT_regx.test(this.pageModel.port);
                var durationValid = this.pageModel.duration && DURATION_regx.test(this.pageModel.duration);
                var commandsValid = this.selectedCommands.length != 0;
                return this.pageModel.mode === 0 ? (durationValid && commandsValid) : (ipValid && portValid && durationValid && commandsValid);
            },
            exportDataCapture: function exportDataCapture() {
                let _this = this;
                $.ajax({
                    url: EXPORT_CAPTURE_URL + _this.resource_id,
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: true,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            window.open(data.data.filename);
                        }else{
                            simpleDialog.error(data.error_msg);
                        }
                    },
                    error: function () {
                        simpleDialog.error(_this.i18n.qqcc);
                    }
                })
            }
        }
    });

    function nodeCheckHandle(event, treeId, treeNode) {
        if (treeNode.checked) {
            vm.$data.selectedCommands.push(treeNode);
        } else {
            var index = vm.$data.selectedCommands.findIndex(function (item) {
                return item.id === treeNode.id;
            });
            vm.$data.selectedCommands.splice(index, 1);
        }
    }
    window.vm = vm;
});

//# sourceMappingURL=link_capture.js.map