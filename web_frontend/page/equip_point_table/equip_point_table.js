'use strict';

var _slicedToArray = (function () {
    function sliceIterator(arr, i) {
        var _arr = [];
        var _n = true;
        var _d = false;
        var _e = undefined;
        try {
            for (var _i = arr[Symbol.iterator](), _s; !(_n = (_s = _i.next()).done); _n = true) {
                _arr.push(_s.value);
                if (i && _arr.length === i) break;
            }
        } catch (err) {
            _d = true;
            _e = err;
        } finally {
            try {
                if (!_n && _i['return']) _i['return']();
            } finally {
                if (_d) throw _e;
            }
        }
        return _arr;
    }

    return function (arr, i) {
        if (Array.isArray(arr)) {
            return arr;
        } else if (Symbol.iterator in Object(arr)) {
            return sliceIterator(arr, i);
        } else {
            throw new TypeError('Invalid attempt to destructure non-iterable instance');
        }
    };
})();

require([
    'iview',
    'iview/locale',
    'jquery',
    'table',
    'ajax_service',
    'simple_dialog',
    'js/component/panigition/panigition',
    'commandTree',
    'cTreeUtil',
    'alert_dialog',
    'validationEngine',
    'base64',
    'i18n!page/equip_point_table/nls/vars',
    'loading'
    , 'input_select_box', 'jquery-form'], function (iview, locale, $, table, ajax, tip, Pagination, commandTree, cTreeUtil, alertDialog, ValidationEngine, base64, i18n, loading, inputSelectBox, jqueryForm) {
    //返回的实时数据是一个数组，定义一个全局的变量，记录打印到第几个数组元素，下次请求重新从该标志之后遍历，一直到成功为止
    var appliedItem = 0; //5秒内是能够打印完毕的
    var timer = undefined; //计时器
    Vue.use(iview, {locale: locale['default']});
    var currentUser = document.cookie.match(/ACCOUNT=(.+)/);
    if (currentUser && currentUser.length > 1) {
        currentUser = Base64.decode(currentUser[1].split(';')[0]);
    }
    Date.prototype.toLocaleString = function () {
        var month = this.getMonth() + 1 > 9 ? this.getMonth() + 1 : "0" + (this.getMonth() + 1);
        var date = this.getDate() > 9 ? this.getDate() : "0" + this.getDate();
        var hours = this.getHours() > 9 ? this.getHours() : "0" + this.getHours();
        var minutes = this.getMinutes() > 9 ? this.getMinutes() : "0" + this.getMinutes();
        var seconds = this.getSeconds() > 9 ? this.getSeconds() : "0" + this.getSeconds();
        return this.getFullYear() + "-" + month + "-" + date + " " + hours + ":" + minutes + ":" + seconds;
    };
    if (!String.prototype.padStart) {
        Object.defineProperty(String.prototype, 'padStart', {
            value: function padStart(targetLength, padString) {
                targetLength = targetLength >> 0; //floor if number or convert non-number to 0;
                padString = String(padString || ' ');
                if (this.length > targetLength) {
                    return String(this);
                } else {
                    targetLength = targetLength - this.length;
                    if (targetLength > padString.length) {
                        padString += padString.repeat(targetLength / padString.length); //append to original to ensure we are longer than needed
                    }
                    return padString.slice(0, targetLength) + String(this);
                }
            }
        });
    }
    var deleteData = [];
    var tableConfig = {
        order: {startIndex: 1},
        rowClick: function rowClick(record, index) {
        },
        rowSelection: {
            onSelect: function onSelect(record, selected, selectedRows, index) {
            },
            onSelectAll: function onSelectAll(selected, selectedRows, changeRows) {
            }
        },
        columns: [{
            title: i18n.boardType,
            dataIndex: 'board_type',
            width: '10%'
        }, {
            title: i18n.deviceName,
            dataIndex: 'device_info'
        }, {
            title: i18n.protocol,
            dataIndex: 'protocol'
        }, {
            title: i18n.upTime,
            dataIndex: 'up_time',
            render: function render(text, index, record) {
                var timeStamp = parseInt(text) * 1000;
                var date = new Date(timeStamp);
                return date.toLocaleString();
            }
        }, {
            title: i18n.op,
            dataIndex: 'debug_status',
            render: function render(text, index, record) {
                var file_name = record.file_name;

                var html =  '<a data-type="debug"  >' + i18n.ope.debug + '</a>\n' +
                    '<a data-type="download" href="/device_template/drivers/' + file_name + '" download >' + i18n.ope.download + '</a>\n' +
                    '<a data-type="delete">' + i18n.ope.del + '</a>\n ';

                return html;
            },
            clickFn: function clickFn(text, index, record, ev) {
                switch (ev.target.dataset.type) {
                    case 'debug':
                        vm.openDebug(record);
                        break;
                    case 'download':
                        break;
                    case 'delete':
                        vm['delete'](record);
                        break;
                    case 'apply':
                        vm.applyTo(record);
                        break;
                    default:
                        break;
                }
            }
        }]
    };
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
            "title": vm.vars.protocolType,
            "validate": "",
            "validate_info": "",
            "value": protocol,
            "value_type": "const"
        }
    };
    var loadingInstance = new loading();
    Vue.use(ELEMENT);
    window.vm = new Vue({
        el: '#app',
        data: function data() {
            return {
                vars: i18n,
                currentPageSize: 20,
                currentPageNum: 1,
                pageSize: [10, 20, 50],
                tableInstance: null,
                total: 1,
                keyword: '',
                importModal: false,
                execModal: false,
                fileName: '',
                fileName2: '',
                progressModal: false,
                limit_interval: 1000,
                errorMsg: '',

                progress: 0,
                socket: null,
                taskId: '',
                taskTypeImport: true, //判断task类型， true 为 导入 ， false 为调试
                // debug modal data
                debugModal: false,
                connectType: 'com',
                connectTypeOptions: [{value: 'com', text: i18n.com}, {value: 'tcp', text: i18n.tcp}, {
                    value: 'snmp',
                    text: i18n.snmp
                }],
                debugItem: {},
                connectParams: '',
                treeInstance: {},
                debugMessage: [],
                // params config modal data
                paramsConfigModal: false,
                comMapping: {},
                baudrateOptions: [],
                parityOptions: [],
                databitsOptions: [],
                stopbitsOptions: [],
                flow_controlOptions: [],
                tcpConfig: {
                    ip: '127.0.0.1',
                    port: '10240',
                    timeout: '5000',
                    addr: '01'
                },
                defaultTcpConfig: {
                    ip: '127.0.0.1',
                    port: '10240',
                    timeout: '5000',
                    addr: '01'
                },
                snmpConfig: {
                    ip: '127.0.0.1',
                    port: '161',
                    timeout: '5000',
                    addr: '01',
                    community: 'public',
                    version: '1'
                },
                defaultSnmpConfig: {
                    ip: '127.0.0.1',
                    port: '161',
                    timeout: '5000',
                    addr: '01',
                    community: 'public',
                    version: '1'
                },
                comConfig: {
                    com: '',
                    baudrate: '',
                    parity: '',
                    databits: '',
                    stopbits: '',
                    flow_control: '',
                    timeout: '1000',
                    addr: '01'
                },
                defaultComConfig: {
                    com: '',
                    baudrate: '',
                    parity: '',
                    databits: '',
                    stopbits: '',
                    flow_control: '',
                    timeout: '1000',
                    addr: '01'
                },
                //驱动应用到所需的数据false
                hasDevices: true,
                applyModal: false,
                deviceList: null,
                noDeviceTip: false,
                deviceType: '',
                //左侧列表右侧选项，左侧列表显示设备
                //右侧 checkbox
                checkItems: [/*{name:'1111'},
                 {name:'1111'},
                 {name:'1111'},
                 {name:'1111'},*/
                    {name: 'Item', value: 'add', text: i18n.add}, {
                        name: 'Item',
                        value: 'delete',
                        text: i18n['delete']
                    }, {name: 'Item', value: 'parse_func', text: i18n.parse_func}, {
                        name: 'Item',
                        value: 'name',
                        text: i18n.name
                    }, {name: 'Item', value: 'convert', text: i18n.convert}, {
                        name: 'Item',
                        value: 'mapper',
                        text: i18n.mapper
                    }, {name: 'Item', value: 'value_type', text: i18n.value_type}, {
                        name: 'Item',
                        value: 'unit',
                        text: i18n.unit
                    }, {name: 'Item', value: 'command', text: i18n.command}, {
                        name: 'Item',
                        value: 'set_rules',
                        text: i18n.set_rules
                    }, {name: 'Item', value: 'set_tips', text: i18n.set_tips}, {
                        name: 'Item',
                        value: 'convert_func',
                        text: i18n.convert_func
                    }],
                chooseDevices: [],
                progressPage: false,
                currentPercent: 0,
                taskInfo: '',
                pos: 0,
                errorArr: [], //存放失败的设备
                errorList: '',
                errorPage: false,
                taskRunning: false,
                board_type:"" ,//当前调试的board_type
                debug_id :"",
                protocol : "",//当前调试的id的协议
                status:true, //1开启调试　0关闭调试
                noCommand:true,//没有设置参数　没有命令时置灰
                // noDebug:true, //没有开启调试时置灰
                connectMethod: {
                    current: "",
                    list: []
                },
                driverTemplateInfo: {},
                deviceInfo: {
                    list: [],
                    current: 0
                }, // 设备信息
                showProtocol: true, // 是否展示协议参数列表,
                schemaArr: [],
                formProps: {
                    // form的样式初始化配置
                    labelPosition: "right",
                    labelWidth: "148px",
                },
                defaultObj: {}
            };
        },
        computed: {
            pageLength: function pageLength() {
                return Math.ceil(this.total / this.currentPageSize);
            },
            startDebugText:function startDebugText() {
                return this.status ===true ? i18n.startDebug : i18n.endDebug;
            },
            noDebug:function noDebug() {
                return this.debugMessage.length === 0;
            }
        },
        watch: {
            'currentPageNum': function currentPageNum() {
                this.getTableData();
            },
            'keyword': function keyword() {
                this.currentPageNum = 1;
                this.getTableData();
            },
            'currentPageSize': function currentPageSize() {
                this.currentPageNum = 1;
                this.getTableData();
            },
            'paramsConfigModal': function paramsConfigModal(newVal,oldVal) {
                if (!newVal) {
                    vm.schemaArr = [];
                    vm.defaultObj = {};
                }
            }
            // 'connectType': function connectType() {
            //     if (!this.connectType) {
            //         this.connectParams = '';
            //     } else {
            //         this.updateParams();
            //     }
            // }
        },
        mounted: function mounted() {
            var _this = this;

            this.loadConfigUI();
            var tableDOM = document.querySelector("#main");
            var pageDOM = document.querySelector("#pagination");
            this.tableInstance = new table(tableDOM, tableConfig);
            this.pageInstance = new Pagination(pageDOM, this.pageLength, function (i) {
                _this.currentPageNum = i;
            });
            this.getTableData();
            this.$refs.file.onchange = function (e) {
                _this.fileName = e.target.value;
            };
            this.$refs.file2.onchange = function (e) {
                _this.fileName2 = e.target.value;
            };

            // this.connectWS();
        },
        methods: {
            formMountedFun: function formMountedFun(formRef, data) {
                for(let key in vm.defaultObj) {
                    if(data.formData.hasOwnProperty(key)) {
                        data.formData[key] = vm.defaultObj[key];
                    }
                }
                document
                    .querySelectorAll(".el-select-dropdown__item")
                    .forEach((item) => {
                        item.addEventListener("click", function () {
                        $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
                        });
                    });
                $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
            },
            getStringFromObj: function getStringFromObj(obj) {
                let res = "";
                if (typeof obj === "object") {
                  for (let key in obj) {
                    res += key + "=" + obj[key] + ";";
                  }
                  res = res.substring(0, res.length - 1);
                }
                return res;
            },
            getTableData: function getTableData() {
                var _this2 = this;

                var data = {
                    s_context: this.keyword,
                    page: {
                        number: this.currentPageNum,
                        size: this.currentPageSize
                    }
                };
                var offset = (this.currentPageNum - 1) * this.currentPageSize + 1;
                ajax.post('/api/v2/driver/query', data).then(function (res) {
                    _this2.total = res.data.page.total;
                    _this2.pageInstance.update({pageSum: _this2.pageLength, current: _this2.curentPageNum});
                    _this2.tableInstance.update({order: {startIndex: offset}, dataSource: res.data.drivers});
                })['catch'](function (err) {
                    tip.error(i18n.error);
                });
            },
            search: function search() {
                var keyword = this.$refs.input.value;
                this.keyword = keyword;
            },
            upload: function upload() {
                this.importModal = true;
                this.fileName = '';
                document.querySelector('#uploadForm input[type=file]').value = "";
            },
            openExecModal: function openExecModal() {
                this.execModal = true;
                this.fileName2 = '';
                document.querySelector('#execForm input[type=file]').value = "";
            },
            chooseFile: function chooseFile(v) {
                this.$refs[v].click();
            },
            importFile: function importFile() {
                var self = this;

                /**
                 * 上传文件
                 */
                function uploadFile() {
                    var filePath = $('#uploadForm input[type=file]').val();
                    if (!filePath) {
                        return 0;
                    }
                    var suffixStart = filePath.lastIndexOf(".");
                    var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
                    if (suffix !== ".XLSX" && suffix !== ".XLS") {
                        return 1;
                    }

                    var uploadStatus;

                    $("#uploadForm ").ajaxSubmit({
                        success: function success(json) {
                            if (json && json.error_code === "00") {
                                uploadStatus = 3;
                                self.taskTypeImport = true;
                                self.taskId = json.data.task_id;
                            } else {
                                uploadStatus = 2;
                            }
                        }, error: function error(json) {
                            uploadStatus = 2;
                        },
                        url: "/api/v2/driver/import",
                        async: false,
                        data: $('#uploadForm').formSerialize(),
                        type: 'POST',
                        dataType: 'json'
                    });
                    return uploadStatus;
                }

                var result = uploadFile();
                switch (result) {
                    case 0:
                        tip.warning(i18n.checkFile);
                        break;
                    case 1:
                        tip.warning(i18n.fileError);
                        break;
                    case 2:
                        tip.error(i18n.uploadFailed);
                        break;
                    case 3:
                        this.importModal = false;
                        // this.progressModal = true;
                        // this.errorMsg = '';
                        // this.progress = 0;
                        tip.success(i18n.importSuccessed);
                        this.getTableData();
                        break;
                }
            },
            execDriverFile: function execDriverFile() {
                var self = this;

                /**
                 * 上传文件
                 */
                function uploadFile() {
                    var filePath = $('#execForm input[type=file]').val();
                    if (!filePath) {
                        return 0;
                    }
                    var suffixStart = filePath.lastIndexOf(".");
                    var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
                    if (suffix !== ".GZ") {
                        return 1;
                    }

                    var uploadStatus;

                    $("#execForm ").ajaxSubmit({
                        success: function success(json) {
                            if (json && json.error_code === "00") {
                                uploadStatus = 3;
                            } else {
                                uploadStatus = 2;
                            }
                        }, error: function error(json) {
                            uploadStatus = 2;
                        },
                        url: "/api/v2/driver/update/groups",
                        async: false,
                        data: $('#uploadForm').formSerialize(),
                        type: 'POST',
                        dataType: 'json'
                    });
                    return uploadStatus;
                }

                var result = uploadFile();
                switch (result) {
                    case 0:
                        tip.warning(i18n.checkFile);
                        break;
                    case 1:
                        tip.warning(i18n.fileError2);
                        break;
                    case 2:
                        tip.error(i18n.uploadFailed);
                        break;
                    case 3:
                        this.execModal = false;
                        tip.success(i18n.importSuccessed);
                        this.errorMsg = '';
                        this.progress = 0;
                        break;
                }
            },
            //保存失败列表
            saveErrorList: function saveErrorList() {
                //保存功能实现
                var content = '';
                for (var i = 0; i < this.errorArr.length; i++) {
                    content += "设备名称 " + this.errorArr[i].resource_id + "应用状态  " + this.errorArr[i].err_code + "  " + this.errorArr[i].err_msg + "\r\n";
                }
                var blob = new Blob([content]);
                var a = document.querySelector("#download_save");
                a.href = window.URL.createObjectURL(blob);
                a.click();

                this.errorPage = false;
            },
            //获得进度
            getProgress: function getProgress(taskId) {
                var that = this;
                that.progressPage = true;
                //请求接口获得进度
                var condition = {task_id: taskId};
                $.ajax({
                    url: '/api/v2/progress',
                    type: 'POST',
                    data: JSON.stringify(condition),
                    success: function success(response) {
                        that.taskInfo = '';
                        if (response.data.status == "1") {
                            //进行中
                            that.currentPercent = Math.floor(response.data.has_export * 100 / response.data.total * 1);
                            var tempArr = JSON.parse(response.data.data).details;
                            for (var i = 0; i < tempArr.length; i++) {
                                that.taskInfo += "  设备ID  " + tempArr[i].resource_id + "  应用状态  " + tempArr[i].err_code + "  " + tempArr[i].err_msg + "<br>";
                                $("#show-data").scrollTop($("#show-data")[0].scrollHeight);
                            }
                        } else if (response.data.status == "0") {
                            //初始化
                            //tip.error("初始化");
                            that.currentPercent = 0;
                        } else if (response.data.status == "2") {
                            //完成
                            that.errorArr = [];
                            that.currentPercent = 100;
                            var tempArr = JSON.parse(response.data.data).details;
                            for (var i = 0; i < tempArr.length; i++) {
                                if (tempArr[i].err_code == "failed") {
                                    that.errorArr.push(tempArr[i]);
                                }
                                that.taskInfo += "  设备ID  " + tempArr[i].resource_id + "  应用状态  " + tempArr[i].err_code + "  " + tempArr[i].err_msg + "<br>";
                                $("#show-data").scrollTop($("#show-data")[0].offsetHeight);
                            }

                            clearInterval(timer);
                            tip.success("应用完成");
                            that.progressPage = false;
                            //that.progressPage = false;
                            //显示失败弹窗
                            //延时一秒弹出失败窗口，并且可以下载 如果窗口是打开的，就点击保存下载，如果是关闭的，就自动下载
                            if (that.errorArr.length != 0) {
                                setTimeout(function () {
                                    that.errorPage = true;
                                    that.errorList = '';
                                    for (var i = 0; i < that.errorArr.length; i++) {
                                        that.errorList += "  设备ID  " + that.errorArr[i].resource_id + "  应用状态  " + that.errorArr[i].err_code + " " + that.errorArr[i].err_msg + "<br>";
                                    }
                                }, 1000);
                            }
                            return;
                        } else if (response.data.status == "3") {
                            //失败
                            clearInterval(timer);
                            tip.error("应用失败");
                            that.progressPage = false;
                            return;
                        } else if (response.data.status == "4") {
                            //taskid 不存在
                            tip.error("taskID 不存在");
                            return;
                        }
                        clearInterval(timer);
                        timer = setInterval(function () {
                            that.getProgress(taskId);
                        }, 2000);
                    },
                    error: function error(response) {
                    }
                });
                //每5秒请求一次
            },

            applyTo: function applyTo(record) {
                var that = this;
                //判断是否有任务，有任务在执行就返回上次那个进度，否则就请求接口拿到新的taskid，再拿请求
                $.ajax({
                    url: '/api/v2/driver/update/apply',
                    type: 'GET',
                    success: function success(response) {
                        if (response.data.status == "0") {
                            that.applyToFunc(record);
                        } else {
                            //返回上一次进度
                            that.taskRunning = true;

                            setTimeout(function () {
                                that.taskRunning = false;
                                that.getProgress(response.data.task_id);
                            }, 4000);
                        }
                    },
                    error: function error(response) {
                        console.error(response);
                    }
                });
            },

            applyToFunc: function applyToFunc(record) {
                var that = this;
                this.applyModal = true;
                //出错数组格式化
                that.errorArr = [];
                that.deviceType = record.board_type;
                var deviceListDOM = document.querySelector("#content-list");
                var condition = {
                    "where": [{
                        "terms": [{
                            "field": "device_type",
                            "operator": "eq",
                            "value": that.deviceType //"2.4.18.17.1.1.1"//record.board_type
                        }]
                    }],
                    "translate": 1
                };
                var dataSources = [];
                that.noDeviceTip = false;
                //请求接口返回数据
                $.ajax({
                    url: '/api/v2/cmdb/resources/items',
                    type: 'POST',
                    async: 'false',
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(condition),
                    success: function success(response) {
                        //console.log(response);
                        //let tempObj = JSON.parse(response);
                        if (response.error_code === "00") {
                            that.deviceList = null;
                            var arrTemp = response.data.resources;
                            for (var i = 0; i < arrTemp.length; i++) {
                                var temp = {};
                                //过滤掉子系统接入的
                                if (arrTemp[i].resource_id.substring(0, 1) === "0") {
                                    temp.resource_id = arrTemp[i].attributes.resource_id;
                                    temp.name = arrTemp[i].attributes.name;
                                    temp.location = arrTemp[i].attributes._location_translated;
                                    dataSources.push(temp);
                                }
                            }
                            if (dataSources.length == 0) {
                                that.noDeviceTip = true;
                                that.hasDevices = true;
                            } else {
                                that.hasDevices = false;
                            }

                            that.deviceList = new table(deviceListDOM, deviceListConfig);
                            that.deviceList.update({dataSource: dataSources});
                        }
                    },
                    error: function error(response) {
                        alert("出错啦");
                    }
                });

                var deviceListConfig = {
                    //设置是否需要序号，以及序号的起始下标
                    //order: {startIndex: 1},
                    rowClick: function rowClick(record, /*当前行的数据*/index /*当前行索引*/) {
                    },
                    //设置是否需要复选框
                    rowSelection: {
                        //配置操作方法
                        onSelect: function onSelect(record, /*当前行的数据*/selected, /*当前行的状态*/selectedRows /*目前选中的所有行数据*/) {
                            //alert("点击勾选")
                            that.chooseDevices = [];
                            for (var i = 0; i < selectedRows.length; i++) {
                                that.chooseDevices.push(selectedRows[i].resource_id);
                            }
                        },
                        onSelectAll: function onSelectAll(selected, /*当前所有行的状态*/selectedRows, /*目前选中的所有行数据*/changeRows /*目前所有属性改变行的数据*/) {
                            //alert("点击全选");
                            that.chooseDevices = [];
                            if (selected) {
                                //选中所有行数据
                                for (var i = 0; i < selectedRows.length; i++) {
                                    that.chooseDevices.push(selectedRows[i].resource_id);
                                }
                            }
                        }
                    },
                    //配置表头
                    columns: [{
                        title: i18n.device_ID, //每列标题
                        dataIndex: 'resource_id', //当前列每行显示的属性的数据
                        width: '80px', //当标题th的宽度
                        //render: function(text){return '<a href="#">' + text + '</a>';},//自定义该列每行数据显示逻辑，默认显示数据文本
                        style: {textAlign: 'center'} //自定义该列td的特定样式
                    }, {
                        title: i18n.device_name, //每列标题
                        dataIndex: 'name', //当前列每行显示的属性的数据

                        //render: function(text){return '<a href="#">' + text + '</a>';},//自定义该列每行数据显示逻辑，默认显示数据文本
                        style: {textAlign: 'center'} //自定义该列td的特定样式
                    }, {
                        title: i18n.device_location, //每列标题
                        dataIndex: 'location', //当前列每行显示的属性的数据

                        //render: function(text){return '<a href="#">' + text + '</a>';},//自定义该列每行数据显示逻辑，默认显示数据文本
                        style: {textAlign: 'center'} //自定义该列td的特定样式
                    }],
                    //用于显示的数据
                    dataSource: dataSources
                };
            },

            submitApplyDevices: function submitApplyDevices() {
                var that = this;

                var checkItems = [];
                $("#content-checkboxs").find("input:checkbox:checked").each(function (index, item) {
                    if ($(this).prop("checked")) {
                        //alert($(this).attr("value"));
                        checkItems.push($(this).attr("value"));
                    }
                });
                //构造请求头条件
                var condition = {
                    device_type: that.deviceType,
                    resource_ids: that.chooseDevices.toString(), //从表格中获取，需要一个全局变量存放
                    apply_filed: checkItems.toString() //jquery获得测点信息

                };
                //判断时候勾选了列表和checkbox
                if (that.chooseDevices.length == 0) {
                    //提示一下

                    /*alertDialog.confirmBox({
                     title: "提示",
                     detail: "请至少选择一个要应用的设备",
                     confirm: "确认",
                     confirmFn: () => {
                     ajax.del('/api/v2/driver/del?board_type=' + board_type).then((res) => {
                     if(res.error_code == "00") {
                     tip.success(i18n.delSucceed);
                     this.getTableData();
                     }
                     }).catch((err) => {
                     tip.error(i18n.delFailed);
                     })
                     }
                     });*/
                    tip.error("请至少选择一个设备！");
                    return;
                }
                if (checkItems.length == 0) {
                    tip.error("请至少选择一个配置字段！");
                    return;
                }
                //that.applyModal = false;
                $.ajax({
                    url: "/api/v2/driver/update/apply",
                    type: 'POST',
                    async: 'false',
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(condition),
                    success: function success(response) {
                        //关闭这个模态框，打开一个有进度条的，上面显示实时数据的文本框
                        if (response.error_code == '00') {
                            that.applyModal = false;
                            var asyncId = response.data.task_id;
                            that.getProgress(asyncId);
                        }
                    },
                    error: function error(response) {
                        alert("请求出错啦！");
                    }
                });
                //测试用
                //that.progressPage = true;
                //延时关闭
                /*setTimeout(function(){
                 that.progressPage = false;
                 },5000);*/
            },
            openDebug: function openDebug(record) {
                this.status = true;
                this.noCommand = true;
                this.debugItem = record;
                this.debugMessage = [];
                this.board_type = record.board_type;
                this.debugModal = true;
                this.connectParams = '';
                var $tree = $("#commandTree");
                $tree.empty();
                // this.connectType = '';
                this.comConfig = $.extend({}, this.defaultComConfig);
                this.snmpConfig = $.extend({}, this.defaultSnmpConfig);
            },
            startDebug: function startDebug() {
                var _this3 = this;
                let start = _this3.status;

                var arr = this.treeInstance.treeObj.getCheckedNodes().filter(function (i) {
                    return i.id !== "root";
                }).map(function (i) {
                    return i.id.toString().replace(/^c_/, '');
                });
                if (arr.length === 0) return tip.warning(i18n.checkCommand);
                this.noCommand = false;
                // this.noDebug = false;

                loadingInstance.init();

                ajax.post('/api/v2/driver/debug', {
                    debug_id: this.debug_id,
                    commands: arr.join(','),
                    status : start ? 1 :0
                }, 60000,true).then(function (res) {
                    if (res.error_code === "00") {
                        // _this3.taskId = res.data.task_id;
                        _this3.taskTypeImport = false;//当前任务类型为调试
                        if(start){
                            _this3.debugMessage = [];
                            _this3.getDebugInfo();
                        }
                        _this3.status = !_this3.status;
                    } else {
                        loadingInstance.stopLoading();
                        tip.error(i18n.debugErrorTips);
                    }
                    loadingInstance.stopLoading();
                })['catch'](function (err) {
                    loadingInstance.stopLoading();
                    tip.error(i18n.debugFailed);
                });
            },
            //获取调试信息
            getDebugInfo: function getDebugInfo() {
                var _thisd = this;
                var timer;
                ajax.get('/api/v2/driver/debug?debug_id=' + _thisd.debug_id).then(function (res) {
                    if("00"== res.error_code){
                        var len = res.data.debug_info.length;
                        if(len !== 0){
                            for(var i=0 ; i<len ;i++){
                                var contentLen = res.data.debug_info[i].content.length;
                                if(contentLen === 1){
                                    _thisd.debugMessage.push({
                                        status :0,
                                        text: res.data.debug_info[i].content[0]
                                    });
                                }else{
                                    for(var cl =0 ;cl<contentLen ;cl++){
                                        _thisd.debugMessage.push({
                                            status :0,
                                            text: res.data.debug_info[i].content[cl]
                                        });

                                    }
                                }
                                //is_tip 为false  才展示错误信息 has_error 为 true 变红
                                if(!res.data.debug_info[i].is_tip){
                                    if(res.data.debug_info[i].has_error){
                                        _thisd.debugMessage.push({
                                            status : 1,
                                            text: res.data.debug_info[i].error_msg
                                        });
                                    }
                                }
                            }
                        }
                        if(len === 0 || !res.data.end){
                            timer = setTimeout(function () {
                                _thisd.getDebugInfo();
                            }, 1000);
                        }
                        if(res.data.end){
                            // for(var j=0 ; j<len ;j++){
                            //     var contentLength = res.data.debug_info[j].content.length;
                            //     if(contentLength === 1){
                            //         _thisd.debugMessage.push(res.data.debug_info[j].content[0]);
                            //     }else{
                            //         for(var clj =0 ;clj<contentLength ; clj++){
                            //             _thisd.debugMessage.push(res.data.debug_info[j].content[clj]);
                            //         }
                            //     }
                            // }
                            clearTimeout(timer);
                            // _thisd.status = false;
                        }
                    }
                loadingInstance.stopLoading();
                })['catch'](function (err) {
                    tip.error(i18n.debugFailed);
                })
            },
            debugResult: function debugResult(v) {
                var _this4 = this;

                ajax.post('/api/v2/driver/status', {
                    board_type: this.debugItem.board_type,
                    debug_status: parseInt(v)
                }).then(function (res) {
                    if (res.error_code == "00") {
                        _this4.debugModal = false;
                        tip.success(i18n.opSucceed);
                        _this4.getTableData();
                    }
                })['catch'](function (err) {
                    tip.error(i18n.opFailed);
                });
            },
            // download: function download(_ref) {
            //     location = '/api/v2/driver/export?board_type=' +  _ref.board_type;
            // },
            multDownload: function multDownload() {
                var arr = this.tableInstance.getSelectedDatas();
                if (!arr.length) return tip.warning(i18n.noCheckData);
                var download = function download(url) {
                    var a = document.createElement('a');
                    a.download = "";
                    a.href = url;
                    a.click();
                };
                arr.forEach(function (item) {
                    var file_name = item.file_name;
                    download('/device_template/drivers/' + file_name);
                });
            },
            downloadResult: function downloadResult() {
                var msglen = this.debugMessage.length;
                var textArr = [];
                textArr.push(i18n.boardType + "  "+ this.board_type);
                textArr.push(i18n.txcs + "  "+ this.deviceInfo.list[0].transfer);
                for(var ml =0 ;ml <msglen;ml++ ){
                    textArr.push(this.debugMessage[ml].text);

                }
                var blob = new Blob([textArr.join('\n')]);
                var a = document.querySelector("#download");
                a.href = window.URL.createObjectURL(blob);
                a.click();
            },
            clearResult: function clearResult() {
                this.debugMessage = [];
            },
            'delete': function _delete(_ref2) {
                var _this5 = this;

                var board_type = _ref2.board_type;
                var deleteStr = '<div class="p-delete-box">'+i18n.deviceList +': <br/> <div class="p-delete-detail">';
                this.deleteEvent(board_type).then(function(json){
                    if(json && json.error_code == "00"){
                        json = json.data.devices;
                        json.length == 0?  deleteStr += (i18n.none + '<br/>') : json.forEach(function(i){
                            deleteStr += i.resource_id + " " + i.name + '<br/>';
                        });
                        deleteStr += "</div> "+ i18n.delConfirm +"</div>";
                        var dialogHeight = '30px', height = 200;
                        if(json.length > 0 && json.length < 8){
                            dialogHeight = '25px';
                            height = 200 +　(json.length * 20);
                        }else if(json.length > 8){
                            dialogHeight = '25px';
                            height = 370;
                        }
                        alertDialog.confirmBox({
                            title: i18n.tip,
                            detail: deleteStr,
                            confirm: i18n.ok,
                            cancel: i18n.cancel,
                            size:[600, height],
                            contentStyle:{
                                'lineHeight': dialogHeight
                            },
                            confirmFn: function confirmFn() {
                                _this5.deleteEvent(board_type, true).then(function (data) {
                                    if (data.error_code == "00" && data.data.result == 1) {
                                        tip.success(i18n.delSucceed);
                                        _this5.getTableData();
                                    }else{
                                        tip.error(i18n.delFailed);
                                    }
                                }).catch(function (err) {
                                    tip.error(i18n.delFailed);
                                });
                            }
                        });
                    }else{
                        tip.error(i18n.delFailed);
                    }
                }).catch(function(err){
                    tip.error(i18n.delFailed);
                });
            },
            deleteEvent: function deleteEvent(board_type, isConfirm){
                var url = '/api/v2/driver/del?device_type=' + board_type;
                if(isConfirm){
                    url += '&confirm=1';
                }
              return  ajax.del(url);
            },
            loadConfigUI: function loadConfigUI() {
                var _this6 = this;

                ajax.get('/api/v2/system/comlist').then(function (res) {
                    _this6.comMapping = res.data;
                }).then(function () {
                    ajax.get('/device_template/config_ui.json').then(function (res) {
                        _this6.configInfo = res;
                    });
                });
            },
            connectWS: function connectWS() {
                var protocolStr = window.location.protocol.indexOf("https") > -1 ? "wss" : "ws";
                var WS_URL = protocolStr + '://' + document.domain + "/ws";
                if (location && location.port && location.port.length != 0) {
                    WS_URL = protocolStr + '://' + document.domain + ':' + location.port + '/ws';
                }
                var sock = new WebSocket(WS_URL);
                var self = this;
                sock.onopen = function () {
                    sock.send(currentUser);
                    console.log("connection to" + WS_URL);
                };
                sock.onclose = function (e) {
                    console.log("connection closed (" + e.code + ")");
                    self.connectWS();
                };
                sock.onmessage = (function (e) {
                    console.log(e.data);
                    try {
                        var obj = JSON.parse(e.data);
                        if (self.taskTypeImport) {//导入
                            if (obj.data.task_id === self.taskId && self.progressModal) {
                                self.progress = obj.data.process;
                                if (obj.data.end == "1") {
                                    if (obj.data.process == "100") {
                                        setTimeout(function () {
                                            tip.success(i18n.importSuccessed);
                                            self.getTableData();
                                            self.progressModal = false;
                                        }, 300);
                                    } else {
                                        self.errorMsg = obj.data.info;
                                    }
                                }
                            }
                        } else {//调试
                            // if (obj.data.task_id === self.taskId && self.debugModal) {
                            //     if (obj.data.info_type === "string") {
                            //         self.debugMessage.push(obj.data.info);
                            //     } else if (obj.data.info_type == "json") {
                            //         self.debugMessage.push((function (arr) {
                            //             return arr.map(function (i) {
                            //                 return i.name + ':  ' + (i.pro_value || '') + '  ' + (i.real_value || '');
                            //             }).join('\n');
                            //         })(obj.data.info));
                            //     }
                            // }
                        }
                    } catch (e) {
                    }
                }).bind(this);
                this.socket = sock;
            },
            setParams: function setParams() {
                this.paramsConfigModal = true;
                this.debugMessage = [];
                this.getDeviceInfo();
            },

            updateParams: async function updateParams() {
                var _this8 = this;
                // if (this.paramsConfigModal && $('#' + this.connectType + '-form').validationEngine('validate')) {
                //     // this.paramsConfigModal = false;
                // }
                // if($('#linkInfo').validationEngine('validate')){
                    // var protocolIndex = _.findIndex(this.configInfo.groups, {
                    //     id: "protocol"
                    // });
                    // var transferIndex = _.findIndex(this.configInfo.groups, {
                    //     id: "transfer"
                    // });
                    // if (transferIndex == -1) {
                    //     tip.error(i18n.cjsb);
                    //     return;
                    // }
                    // var protocolDialogs = protocolIndex > -1 ? this.configInfo.groups[protocolIndex].dialogs : [{
                    //     id: this.driverTemplateInfo.protocol,
                    //     params: [newProtocol(this.driverTemplateInfo.protocol)]
                    // }];
                    // var transferDialogs = this.configInfo.groups[transferIndex].dialogs;
                    // this.updateCurrentDeviceInfo();
                    // this.connectParams = this.deviceInfo.list[0].protocol + ';' + this.deviceInfo.list[0].transfer + 'limit_interval=' + this.limit_interval;
                    // // 校验每一个必填项是否都已经输入完成
                    // var checkResult = _this8.checkRequire(this.deviceInfo.list[0].protocol.split(";"), protocolDialogs) && _this8.checkRequire(this.deviceInfo.list[0].transfer.split(";"), transferDialogs);
                    // if (!checkResult) {
                    //     return;
                    // }
                // 校验schema的几个分段表单
                var validateArr = [];
                var validateResult;
                for (let i = 0; i < this.schemaArr.length; i++) {
                    validateArr.push(this.$refs["form" + i][0].$$uiFormRef.validate());
                }
                await Promise.all(validateArr)
                .then(function (value) {
                    validateResult = true;
                })
                .catch(function (err) {
                    validateResult = false;
                });
                if (!validateResult) {
                return;
                }
                var _this8 = this;
                // obj临时对象包含所有分段表单的属性与值
                const obj = {};
                _this8.schemaArr.forEach(function (item) {
                    Object.assign(obj, item.formData);
                });
                _this8.deviceInfo.list[0] = obj; 
                const protocolPropsObj = this.schemaArr.find(function (item) {
                    return item?.schema?.title === "协议参数";
                })?.schema?.properties;
                const deviceInfoListTemp = JSON.parse(JSON.stringify(_this8.deviceInfo));
                deviceInfoListTemp.list = deviceInfoListTemp.list.map(function (item) {
                    const protocolObj = { protocol: item.protocol };
                    if (protocolPropsObj) {
                        Object.keys(protocolPropsObj).forEach(function (key) {
                        protocolObj[key] = item[key];
                        });
                    }
                    item.device_id = item.device_id.trim();
                    item.protocol = _this8.getStringFromObj(protocolObj);
                    item.limit_interval = parseInt(item.limit_interval);
                    item.transfer = _this8.getStringFromObj(
                        item.transfer_items
                    );
                    item.status_rule = _this8.getStringFromObj(
                        item.rule_items
                    );
                    for (let key in protocolObj) {
                        if (key !== "protocol") delete item[key];
                    }
                    delete item.transfer_items;
                    delete item.rule_items;
                    return item;
                });
                // _this8.deviceInfo.list = _this8.deviceInfo.list.map(function(item) {
                //     item.protocol = _this8.getStringFromObj({
                //         protocol: item.protocol,
                //         addr: item.addr
                //     });
                //     item.limit_interval = parseInt(item.limit_interval);
                //     item.transfer = _this8.getStringFromObj(item.transfer_items);
                //     item.status_rules  =_this8.getStringFromObj(item.rule_items);
                //     delete item.addr;
                //     delete item.transfer_items;
                //     delete item.rule_items;
                //     return item; 
                // })
                this.connectParams = deviceInfoListTemp.list[0].protocol + ';' + deviceInfoListTemp.list[0].transfer + 'limit_interval=' + deviceInfoListTemp.list[0].limit_interval;
                let params = {
                    "board_type" : deviceInfoListTemp.list[0].device_type,
                    "transfer": deviceInfoListTemp.list[0].transfer,
                    "protocol": deviceInfoListTemp.list[0].protocol,
                    "limit_interval": deviceInfoListTemp.list[0].limit_interval
                };
                let self = this;
                ajax.postAsync("/api/v2/driver/setting" , params, 20000).then(function (json) {
                    if (json.error_code === "00") {
                        if (json && json.data) {
                            var defaultSetting = treeUtil.getCTreeDefaultSetting(self.board_type , '/api/v2/driver/debug' ,json.data.commands);
                            var $tree = $("#commandTree");
                            // $tree.empty();
                            self.debug_id = json.data.debug_id;
                            self.treeInstance = $.fn.xbTree.init($tree, defaultSetting);
                            if(json.data.commands){
                                self.noCommand = false;
                            }
                            //设置参数以后应该 变为开启调试
                            self.status = true;
                        }
                    } else {
                        tip.error(json.error_msg);
                    }
                    self.paramsConfigModal = false;
                })['catch'](function (err) {
                    tip.error(i18n.getDataFailed);
                });
                // }
            },
            //解析参数
            configTransfer: function configTransfer(data) {
                if (data && typeof data === "string") {
                    return (function (str) {
                        var obj = {};
                        str.split(";").forEach(function (i) {
                            var _i$split3 = i.split("=");

                            var _i$split32 = _slicedToArray(_i$split3, 2);

                            var k = _i$split32[0];
                            var v = _i$split32[1];

                            if (k == "addr") {
                                obj[k] = parseInt(v, 16).toString().padStart(2, '0');
                            } else {
                                obj[k] = v;
                            }
                        });
                        return obj;
                    })(data);
                } else if (data && typeof data === 'object') {
                    var arr = [];
                    for (var i in data) {
                        if (data.hasOwnProperty(i)) {
                            if (i == "addr") {
                                arr.push(i + '=' + Number(data[i]).toString(16).padStart(2, '0').toUpperCase());
                            } else {
                                arr.push(i + '=' + data[i]);
                            }
                        }
                    }
                    return arr.join(";");
                }
            },
            // 获取对应的驱动模板信息
            getDeviceInfo: function getDeviceInfo() {
                var _this6 = this;
                ajax.get("/api/v3/driver/info?device_type=" + this.board_type).then(function (json) {
                    if (json.error_code === "00") {
                        _this6.driverTemplateInfo = json.data;
                        _this6.driverTemplateInfo.limit_interval = _this6.driverTemplateInfo.limit_interval.toString();
                        _this6.schemaArr = json.data.schema;
                        _this6.schemaArr.forEach(function (item) {
                          item.formData = {};
                        });
                        for (let key in _this6.driverTemplateInfo) {
                          if (key !== "schema") {
                            _this6.defaultObj[key] = _this6.driverTemplateInfo[key];
                          }
                        }
                        // var defaultObj = {
                        //     device_type: _this6.driverTemplateInfo.device_type,
                        //     name: _this6.driverTemplateInfo.name,
                        //     protocol: 'protocol=' + _this6.driverTemplateInfo.protocol,
                        //     transfer: 'transfer=' + _this6.driverTemplateInfo.transfer[0],
                        //     limit_interval: parseInt(_this6.driverTemplateInfo.limit_interval)
                        // };
                        // _this6.limit_interval =  _this6.connectParams.indexOf('limit_interval')>-1 ? _this6.connectParams.substr(_this6.connectParams.indexOf('limit_interval')+15) : _this6.driverTemplateInfo.limit_interval;
                        // _this6.deviceInfo.list[0] = DeviceItem(defaultObj);
                        _this6.initDetailInfo();
                        // _this6.paramsConfigModal = true;
                    } else {
                       tip.error(json.error_msg);
                    }

                })['catch'](function (err) {
                    tip.error(i18n.getDataFailed);
                });
            },
            // 默认初始化第一个
            initDetailInfo: function initDetailInfo() {
                var _this7 = this;

                var _this = this;
                this.connectMethod.list = [];
                // // 解析通信参数
                // var transferIndex = _.findIndex(this.configInfo.groups, {
                //     id: "transfer"
                // });
                // if (transferIndex > -1) {
                //     var transferDialog = _this.configInfo.groups[transferIndex].dialogs;
                //     this.driverTemplateInfo.transfer.forEach(function (i) {
                //         var _index = _.findIndex(transferDialog, {
                //             id: i
                //         });
                //         _index > -1 ? _this.connectMethod.list.push(transferDialog[_index]) : null;
                //     });
                // }
                // if (this.connectMethod.list.length > 0) {
                //     this.createParam(".connect_param", this.connectMethod.list[0].params);
                //     this.connectMethod.current = this.connectMethod.list[0].id;

                //     setTimeout(function () {
                //         var _updateCurrentDeviceInfo = _this7.updateCurrentDeviceInfo();

                //         var protocolParam = _updateCurrentDeviceInfo.protocolParam;
                //         var transferParam = _updateCurrentDeviceInfo.transferParam;

                //         _this7.deviceInfo.list[0].protocol = protocolParam;
                //         _this7.deviceInfo.list[0].transfer = transferParam;
                //         _this7.currentInfo =  _this7.deviceInfo.list[0];
                //     }, 0);
                // } else {
                //     this.connectMethod.current = '';
                // }

                // // 解析协议参数
                // var protocolIndex = _.findIndex(this.configInfo.groups, {
                //     id: "protocol"
                // });
                // var params = [];
                // if (protocolIndex > -1) {
                //     var dialogs = this.configInfo.groups[protocolIndex].dialogs;
                //     // 找到对应的参数列表
                //     var paramIndex = _.findIndex(dialogs, {
                //         id: this.driverTemplateInfo.protocol
                //     });
                //     params =  paramIndex > -1 ? dialogs[paramIndex].params : [newProtocol(this.driverTemplateInfo.protocol)];
                // } else {
                //     params = [newProtocol(this.driverTemplateInfo.protocol)];
                // }
                // if (params.length > 0) {
                //     this.createParam(".protocol-param", params);
                //     this.showProtocol = true;
                // } else {
                //     this.showProtocol = false;
                // }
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
                            tip.warning(i18n.btxbnwk);
                            return;
                        }
                    }
                }
                return result;
            },
            // 通信方式改变事件
            changeConnectMethod: function changeConnectMethod() {
                // 解析通信参数
                var _index = _.findIndex(this.connectMethod.list, {
                    id: this.connectMethod.current
                });
                _index > -1 ? this.createParam(".connect_param", this.connectMethod.list[_index].params) : null;
            },
            //保存当前的数据
            updateCurrentDeviceInfo: function updateCurrentDeviceInfo() {
                var protocolParam = this.getFinalParam(".protocol-param") || "";
                var transferParam = this.getFinalParam(".connect_param", 'transfer=' + this.connectMethod.current) || "";
                this.deviceInfo.list[this.deviceInfo.current].protocol = protocolParam;
                this.deviceInfo.list[this.deviceInfo.current].transfer = transferParam;
                return { protocolParam: protocolParam, transferParam: transferParam };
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
        }
    });
});