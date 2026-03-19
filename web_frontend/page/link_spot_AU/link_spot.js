'use strict';

require([
    'i18n!page/link_spot_AU/nls/vars',
    'vue2',
    'jquery',
    'simple_dialog',
    'alert_dialog',
    'ajax_service',
    'underscore',
    'validationEngineLang',
    'validationEngine',
    'table',
    'Panigition',
    'loading'], function (i18n, Vue, $, simpleDialog, AlertDialog, ajaxService, _, validationEngineLang_cn, validationEngine, table, Panigition, Loading) {
    var GET_CHILDREN_URL = "/api/v3/project/device/children?resource_id="; // 获取设备测点列表
    var CONTROL_SPOT_URL = '/api/v3/project/device/spot/control'; // 设备测点控制
    var GET_SPOT_STATUS_URL = "/api/v3/project/device/spots/value"; // 获取指定测点状态

    function addTooltipDom(record) {
        const reasonValList = [1, 3, 4, 5, 6];
        return reasonValList.includes(record.reason) ? `</span><i tooltip-status="${record.reason}" class="p-link-edit-spot-tooltip-content "></i>` : '';
    };

    var vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                tableInstance: null,
                tooltipContent:'',
                columns: [
                    {
                        title: i18n.no,
                        dataIndex: 'resource_id',
                        width: '60px',//当标题th的宽度
                        render: function (text, index, record) {
                            var num = vm.pageSize * (vm.currentPage - 1) + index + 1;
                            return num;
                        }//自定义该列每行数据显示逻辑，默认显示数据文本
                    },
                    {
                        title: i18n.standardID,
                        dataIndex: 'resource_id',
                        width: '25%'//当标题th的宽度
                        //render: function(text){return '<a href="#">' + text + '</a>';}//自定义该列每行数据显示逻辑，默认显示数据文本
                    },
                    {
                        title: i18n.mc,
                        dataIndex: 'name',
                        width: '25%'//当标题th的宽度
                        //render: function(text){return '<a href="#">' + text + '</a>';}//自定义该列每行数据显示逻辑，默认显示数据文本
                    },
                    {
                        title: i18n.dqz,
                        dataIndex: 'value',
                        width: '25%',//当标题th的宽度
                        //render: function(text){return '<a href="#">' + text + '</a>';}//自定义该列每行数据显示逻辑，默认显示数据文本
                        render: function (text, index, record) {
                            if (text == i18n.txzd || text == i18n.gj || text == i18n.getDataFailed) {
                                return '<label title=' + text + ' style="color:red">' + text + '</label>';
                            } else {
                                var _text = text;
                                // 拿到对应的mapper值，展示匹配的映射值
                                var mapper = vm.dataList[index].mapper;
                                if( mapper && mapper.length > 0){
                                    var mapperArr = mapper.split(";");
                                    for (var i = 0; i < mapperArr.length; i++) {
                                        var itemArr = mapperArr[i].split("=");
                                        if(itemArr[0] == text){
                                            _text = itemArr[1] + "("+ _text + ")";
                                            break;
                                        }

                                    }
                                }
                                // return '<label title=' + _text + '>' + _text + '</label>';
                                return `<label title='${_text}'>${_text}</label>`
                            }
                        }
                    },
                    {
                        title: i18n.state,
                        dataIndex: 'status',
                        width: '25%',//当标题th的宽度
                        render: function(text, index, record){
                            var _text = '';
                            // 0=通信中断;1=正常;30=停止采集;31加载失败
                            switch (text){
                                case 0:
                                    _text = i18n.txzd;
                                    break;
                                case 1:
                                    _text = i18n.zc;
                                    break;
                                case 2:
                                    _text = i18n.ggbj;
                                    break;
                                case 3:
                                    _text = i18n.bzcz;
                                    break;
                                case 4:
                                    _text = i18n.gdbj;
                                    break;
                                case 5:
                                    _text = i18n.cwsj;
                                    break;
                                case 6:
                                    _text = i18n.qr;
                                    break;
                                case 7:
                                    _text = i18n.sj;
                                    break;
                                case 30:
                                    _text = i18n.tzcj;
                                    break;
                                case 31:
                                    _text = i18n.loadFail;
                                    break;
                                case 999:
                                    _text = '-';
                                    break;
                                default:
                                    _text = i18n.tzcj;
                                    break;
                            }
                            return '<label title=' + _text + ' class="spot-state-' + text +'" >' + _text + '</label>' + (text === 1 ? '' : addTooltipDom(record));
                        }//自定义该列每行数据显示逻辑，默认显示数据文本
                    },
                    {
                        title: i18n.quality,
                        dataIndex: 'quality',
                        width: '25%',
                        render: function(text, index, record){
                            var _text = "-";
                            var _bgColor = "";
                            switch (text) {
                                case 0:
                                    _text = i18n.goodValue;
                                    break;
                                case 1:
                                    _text = i18n.invaild;
                                    _bgColor = "#FFFF80";
                                    break;
                                case 2:
                                    _text = i18n.oldData;
                                    _bgColor = "#FFFF80";
                                    break;
                                case 3:
                                    _text = i18n.outOfRange;
                                    _bgColor = "#FFFF80";
                                    break;
                                case 4:
                                    _text = i18n.inconsist;
                                    _bgColor = "#FFFF80";
                                    break;
                                default:
                                    break;
                                }
                                return _bgColor ? `<div style="background-color: ${_bgColor};line-height: 4;cursor: default;" title="${_text}">${_text}</div>` : _text;
                        }
                    },
                    {
                        title: i18n.sjsj,
                        dataIndex: 'time',
                        width: '25%',//当标题th的宽度
                        render: (text) => this.dataTime(text, true)//自定义该列每行数据显示逻辑，默认显示数据文本
                    },
                    {
                        title: i18n.collectTime,
                        dataIndex: 'collect_time',
                        width: '25%',
                        render: (text) =>  this.dataTime(text, false)
                    },
                    {
                        title: i18n.substituteValue,
                        dataIndex: 'substitute_value',
                        width: '25%'
                    },
                    {
                        title: i18n.substituteTime,
                        dataIndex: 'substitute_time',
                        width: '25%',
                        render: (text, index, record) => {
                            if (record.substitute_time === -1 || record.substitute_value === '-') {
                                return '-'
                            }
                            return this.dataTime(record.substitute_time, false);
                        }
                    },
                    {
                        title: i18n.operation,
                        dataIndex: 'spot_type',
                        width: "30%",//当标题th的宽度
                        render: function render(text, index, record) {
                            var curveBtn = ' <a class="p-control__a p-curve__a" href="javascript:void(0)">'+i18n.curve+'</a>';
                            if (["1","2"].indexOf(record.spot_type) > -1) {
                                return curveBtn;
                            }
                            var mapper = record.mapper,
                                value = record.input_value ? record.input_value : "",
                                valueType = record.value_type;
                            if (mapper) {
                                return vm.renderSelect(mapper, value) + '<a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                            } else if (record.input_params && record.input_params.length != 0) {
                                var _value = record.input_value || '';
                                var obj = {};
                                var _validation;
                                parseStr(obj, record.input_params[0]);
                                if (obj.rules && obj.rules.length > 0) {
                                    var temp = obj.rules.split("-");
                                    var max = temp[1];
                                    var min = temp[0];
                                    if (temp.length == 3) {
                                        min = "-" + temp[1];
                                        max = temp[2];
                                    } else if (temp.length == 4) {
                                        min = "-" + temp[1];
                                        max = "-" + temp[3];
                                    }
                                    temp[0] = min;
                                    temp[1] = max;
                                    if (temp[0] && temp[1]) {
                                        var max = Math.max(parseFloat(temp[0]), parseFloat(temp[1]));
                                        var min = Math.min(parseFloat(temp[0]), parseFloat(temp[1]));
                                        if (valueType == "int") {
                                            _validation = "validate[required,min[" + min + "],max[" + max + "],custom[integer]]";
                                        } else if (valueType == "float") {
                                            _validation = "validate[required,min[" + min + "],max[" + max + "],custom[number]]";
                                        } else {
                                            _validation = "validate[required,min[" + min + "],max[" + max + "]]";
                                        }
                                    } else if (temp[0]) {
                                        if (valueType == "int") {
                                            _validation = "validate[required,min[" + temp[0] + "],custom[integer]]";
                                        } else if (valueType == "float") {
                                            _validation = "validate[required,min[" + temp[0] + "],custom[number]]";
                                        } else {
                                            _validation = "validate[required,min[" + temp[0] + "]]";
                                        }
                                    } else if (temp[1]) {
                                        if (valueType == "int") {
                                            _validation = "validate[required,max[" + temp[1] + "],custom[integer]]";
                                        } else if (valueType == "float") {
                                            _validation = "validate[required,max[" + temp[1] + "],custom[number]]";
                                        } else {
                                            _validation = "validate[required,max[" + temp[1] + "]]";
                                        }
                                    }
                                    if (temp[0] || temp[1]) {
                                        return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form> <a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                    }
                                } else if (obj.rule_type && obj.tip) {
                                    _validation = vm.validation("resource_id" + record.resource_id, obj.rules, obj.tip, "true");
                                    return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form><a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                } else {
                                    if (valueType == "int") {
                                        _validation = "validate[custom[integer]]";
                                        return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form><a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                    } else if (valueType == "float") {
                                        _validation = "validate[custom[number]]";
                                        return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form><a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                    } else {
                                        return '<input data_resourceId="' + _value + '" class="p-control__input" type="text" required/> <a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                    }
                                }
                            } else {
                                var _value = record.input_value || '';
                                if (valueType == "int") {
                                    _validation = "validate[required,custom[integer]]";
                                    return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form><a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                } else if (valueType == "float") {
                                    _validation = "validate[required,custom[number]]";
                                    return '<form id="' + record.resource_id + '" class="setting-form"><input data_resourceId="' + _value + '" class="p-control__input ' + _validation + '" type="text"  required/></form><a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                                }
                                return '<input data_resourceId="' + _value + '" class="p-control__input" type="text" required/> <a class="p-control__a" href="javascript: void(0)">' + i18n.submit + '</a>' + curveBtn;
                            }
                        },
                        clickFn: function clickFn(text, index, record, ev) {
                            if (ev.target.classList.contains("p-curve__a")) {
                                var resId = record.resource_id || '';
                                var spotName = encodeURIComponent(record.name || '');
                                var unit = encodeURIComponent(record.unit || '');
                                var iframeSrc = '../spot_curve/spot_curve.html?resId=' + resId + '&spotName=' + spotName + '&unit=' + unit;
                                AlertDialog.boardBox({
                                    title: i18n.curve,
                                    detail: '<iframe src="' + iframeSrc + '"></iframe>',
                                    size: [document.body.offsetWidth * 0.9, document.body.offsetHeight * 0.8]
                                });
                                return;
                            }
                            if (!ev.target.classList.contains("p-control__a")) {
                                return
                            }
                            var isPass = $("#" + record.resource_id).validationEngine({
                                'autoHidePrompt': true,
                                'autoHideDelay': 3000,
                                'promptPosition': "topLeft",
                                'validationEventTrigger': '',
                                'binded': false
                            }).validationEngine("validate");
                            if (!isPass) {
                                return;
                            }
                            var node = ev.target;
                            if (node.nodeName === "A") {
                                (function () {
                                    var prevTdChild = vm.getPrevTdChild(vm.getPrevTdChild(node));
                                    prevTdChild = prevTdChild.tagName == "FORM" ? $(prevTdChild).find('input')[0] : prevTdChild;
                                    if (prevTdChild.value === '') {
                                        simpleDialog.error(i18n.szz);
                                        return;
                                    }
                                    vm.settingValue(node, {
                                        resource_id: record.resource_id,
                                        value: prevTdChild.value
                                    }, record, index);
                                })();
                            }
                        }
                    }
                ],
                dataList: [],
                pageSize: 20, // 一页展示多少条
                currentPage: 1, // 当前是第几页
                spotTotalCount: 0, // 总数量
                resourceId: "", // 当前设备的id
                intervalInstance: null, // 定时器
                loadingInstance :　new Loading(),
                isCollect: true, // 是否是开启采集状态
                isControlling: false, // 用于标识是否正在设置中
                reasonList:[
                    {
                        value:1,
                        content:i18n.reasonListOne,
                    },
                    {
                        value:3,
                        content:i18n.reasonListThree,
                    },
                    {
                        value:4,
                        content:i18n.reasonListFour,
                    },
                    {
                        value:5,
                        content:i18n.reasonListFive,
                    },
                    {
                        value:6,
                        content:i18n.reasonListSix,
                    }
                ]
            };
        },
        // 存放驱动模板信息
        mounted: function mounted() {
            var _this = this;
            this.resourceId = this.getQueryString("resource_id");
            this.isCollect = this.getQueryString("is_collect");
            this.tableInstance = new table($("#link-edit-spot-table").get(0), {
                columns: this.columns,
                dataSource: this.dataList
            });
            this.getData();
            // 设置框的回车事件，处理同设置按钮的点击事件
            $(document).on('keydown', '.p-control__input', function (ev) {
                if(ev.keyCode == 13){
                   var _index = $(ev.target).parents("tr").index();
                    if(_index > -1){
                        var record =  vm.dataList[_index];
                        var isPass = $("#" + record.resource_id).validationEngine({
                            'autoHidePrompt': true,
                            'autoHideDelay': 3000,
                            'promptPosition': "topLeft",
                            'validationEventTrigger': '',
                            'binded': false
                        }).validationEngine("validate");
                        if (!isPass) {
                            return;
                        }
                        if (ev.target.value === '') {
                            simpleDialog.error(i18n.szz);
                            return;
                        }
                        vm.settingValue(ev.target, {
                            resource_id: record.resource_id,
                            value: ev.target.value
                        }, record, _index);
                    }
                    return false;
                }
            });
            // 滚动时实时获取可视区对应的数据
            $("#link-edit-spot-table .c-table__tbody").scroll(function(){
                _this.throttle(_this.updateCurrentData);
            });
            // 事件委托生成tooltip 只要我名字取的够长 其他情况就拿不到我.jpg
            $("#link-edit-spot-table").on("mouseenter", ".p-link-edit-spot-tooltip-content",
                function (e) {
                    try {
                        // 获取节点属性
                        const dom = e.target.getBoundingClientRect();
                        const reason = Number(e.target.getAttribute("tooltip-status"));
                        const reasonVal =  _this.reasonList.find((item) => { return item.value === reason });
                        if(reasonVal) {
                            _this.tooltipContent = reasonVal.content;
                            // 默认tooltip是向上指 当top值计算为负时 改成右边展示
                            _this.$nextTick(()=> {
                                const tooltipHeight = $(".p-link-edit-spot-tooltip-tips").height();
                                let top = dom.top - 10 - tooltipHeight;
                                let left = dom.left - 24;
                                if(top < 0) {
                                    top = dom.top - dom.height - 2;
                                    left = dom.left + dom.width + 4;
                                    $(".p-link-edit-spot-tooltip-tips").addClass('p-link-edit-spot-tooltip-tips-right');
                                } else {
                                    $(".p-link-edit-spot-tooltip-tips").removeClass('p-link-edit-spot-tooltip-tips-right');
                                }
                                $(".p-link-edit-spot-tooltip-tips").css({
                                    left: left,
                                    display: "block",
                                    top: top,
                                });
                            })
                        }
                    }
                    catch(err) {
                        console.warn(err);
                    }
                }
            );
            $("#link-edit-spot-table").on("mouseleave", ".p-link-edit-spot-tooltip-content",
                function (e) {
                    $(".p-link-edit-spot-tooltip-tips").css({
                        display: "none",
                    });
                }
            );
            $(".p-link-edit-spot-tooltip-tips").on("mouseenter",
                function (e) {
                    $(".p-link-edit-spot-tooltip-tips").css({
                        display: "block",
                    });
                }
            );
            $(".p-link-edit-spot-tooltip-tips").on("mouseleave",
                function (e) {
                    $(".p-link-edit-spot-tooltip-tips").css({
                        display: "none",
                    });
                }
            );
            $(window).on("beforeunload", function () {
                $(".p-template-status-item_table").off("mouseenter");
                $(".p-template-status-item_table").off("mouseleave");
                $(".p-link-root-info-tooltip-tips").off("mouseenter");
                $(".p-link-root-info-tooltip-tips").off("mouseleave");
            });
        },
        computed: {},
        watch: {},
        methods: {
            // 获取表格数据（测点数据）
            getData: function getData() {
                this.loadingInstance.init();
                var _this = this;
                ajaxService.get(GET_CHILDREN_URL + this.resourceId, 20000).then(function (json) {
                    if (json.error_code == '00') {
                        var data = json.data ? json.data : [];
                        for (var i = 0; i < data.length; i++) {
                            var item = data[i];
                            if (item.ci_type == 5 && item.space_type > 6) {
                                continue;
                            }
                            if ((item.ci_type == 3 && item.spot_type != 4) || item.ci_type == 2) {
                                var spot = {
                                    resource_id: item.resource_id,
                                    name: item.name,
                                    unit: item.unit || '',
                                    value: '-',
                                    state: '-',
                                    time: '-',
                                    ci_type: item.ci_type,
                                    mapper: item.mapper,
                                    spot_type: item.spot_type,
                                    value_type: item.value_type,
                                    quality: '-',
                                    collect_time: '-',
                                    substitute_value: '-',
                                    substitute_time: '-'
                                };
                                _this.dataList.push(spot);
                            }
                        }
                        _this.tableInstance.update({dataSource: _this.dataList});
                        _this.updateCurrentData(); // 请求一次当前值
                        if (_this.intervalInstance) {
                            _this.intervalInstance = null;
                        }
                        function fn() {
                            // 定时器去更新数据
                            _this.intervalInstance = setTimeout(function () {
                                if(!_this.isControlling){
                                    _this.updateCurrentData();
                                }
                                fn();
                            }, 1000);
                        }
                        fn();
                        //页码处理
                        _this.spotTotalCount = data ? data.length : 0;
                        // Panigition(document.querySelector('#spot-panigition'), Math.ceil(_this.spotTotalCount / _this.pageSize), _this.changeData);
                        $("#totalCount").text(i18n.total + Math.ceil(_this.spotTotalCount / _this.pageSize) + i18n.page);
                    } else {
                        simpleDialog.warning(json.error_msg);
                    }
                    _this.loadingInstance.stopLoading();
                }).catch(function (err) {
                    _this.loadingInstance.stopLoading();
                    simpleDialog.error(i18n.getDataFailed);
                });
            },
            // 更新当前值
            updateCurrentData: function updateCurrentData() {
                var _this = this;
                var resultArr = this.getShowData();
                if (!resultArr || resultArr.length == 0) {
                    return;
                }
                var param = {
                    resource_id: this.resourceId,
                    spots: resultArr
                };

                ajaxService.post(GET_SPOT_STATUS_URL, param).then(function (json) {
                    if (json.error_code == "00") {
                        json = json.data ? json.data : [];
                        _this.dataList.forEach((i,index) => {
                            _this.dataList[index].status = 999;
                            _this.dataList[index].reason = 0;
                        })
                        json.forEach(function (j) {
                            var _index = _.findIndex(_this.dataList, {
                                resource_id: j.resource_id
                            });
                            if (_index > -1) {
                                _this.dataList[_index].value = j.real_value;
                                _this.dataList[_index].time = j.time_ms / 1000;
                                _this.dataList[_index].status = j.status;
                                _this.dataList[_index].quality = j.quality;
                                _this.dataList[_index].collect_time = j.timestamp;
                                _this.dataList[_index].substitute_value = j.substitute_value;
                                _this.dataList[_index].substitute_time = j.substitute_time;
                                _this.dataList[_index].reason = j?.reason || null;
                                if (j.unit !== undefined && j.unit !== null) {
                                    _this.dataList[_index].unit = j.unit;
                                }
                            }
                        });
                        _this.tableInstance.update({dataSource: _this.dataList});
                    } else {
                        _this.dataList.forEach(function(i){
                            i.value = i18n.getDataFailed;
                            i.time = "-";
                            i.collect_time = "-";
                            i.substitute_time = "-";
                        });
                        _this.tableInstance.update({dataSource: _this.dataList});
                    }
                }).catch(function (err) {
                    _this.dataList.forEach(function(i){
                        i.value = i18n.getDataFailed;
                        i.time = "-";
                        i.collect_time = "-";
                        i.substitute_time = "-";
                    });
                    _this.tableInstance.update({dataSource: _this.dataList});
                });
            },
            // 时间格式转换
            dataTime: function dataTime(text, ms_show) {
                var returnText = '-';
                if (text == 0 || isNaN(text)) {
                    return returnText;
                }
                var d = new Date(text * 1000);
                var y = d.getFullYear();
                var M = d.getMonth() + 1;
                var D = d.getDate();
                var h = d.getHours().toString().padStart(2, '0');
                var m = d.getMinutes().toString().padStart(2, '0');
                var s = d.getSeconds().toString().padStart(2, '0');
                var ms = d.getMilliseconds().toString().padStart(2, '0');
                ms = ms_show ? "." + ms : "";
                returnText = y + "-" + M + "-" + D + " " + h + ":" + m + ":" + s + ms;
                return returnText;
            },
            // 查询url中的数据接口
            getQueryString: function getQueryString(key) {
                var reValue = "";
                var url = document.URL;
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
            //分页回调
            changeData: function changeData(_currentPage) {
                this.currentPage = _currentPage;
                this.getData();
            },
            getPrevTdChild: function getPrevTdChild(_x) {
                var _again = true;

                _function: while (_again) {
                    var node = _x;
                    _again = false;

                    if (node && node.nodeName && node.nodeName === 'TD') {
                        return node.firstElementChild;
                    }
                    _x = node.parentNode;
                    _again = true;
                    // prevTd = undefined;
                    continue _function;
                }
            },
            // 点击设置的点击事件
            settingValue: function settingValue(node, obj, record, index) {
                var _this = this;
                AlertDialog.confirmBox({
                    title: i18n.confirm, //配置title内容，默认值为：确认框
                    detail: i18n.nsfycxsz, //显示的提示信息，可以传入html字符串
                    confirm: i18n.qd, //确认按钮文本默认确定
                    cancel: i18n.qx, //取消按钮文本默认不展示
                    confirmFn: function confirmFn() {
                        _this.handleSettingValue(node, obj, record, index);
                    }
                });
            },
            // 设置请求
            handleSettingValue: function handleSettingValue(node, obj, record, index) {
                var _this = this;
                this.isControlling = true;
                ajaxService.post(CONTROL_SPOT_URL, obj, 60000).then(function (json) {
                    _this.isControlling = false;
                    if(json.error_code == '00'){
                        // simpleDialog.success(i18n.submit + i18n.success);
                        simpleDialog.success(i18n.settingSuccess);
                        _this.updateCurrentData();
                    }else{
                        simpleDialog.warning(i18n.settingFail);
                    }
                }).catch(function (err) {
                    _this.isControlling = false;
                    if (err.responseText && typeof err.responseText.indexOf == 'function' && err.responseText.indexOf('12') >= 0) {
                        simpleDialog.error(i18n.cswk);
                    } else if (err.responseText && typeof err.responseText.indexOf == 'function' && err.responseText.indexOf('71') >= 0) {
                        simpleDialog.error(i18n.fwbky);
                    } else if (err.responseText && typeof err.responseText.indexOf == 'function' && err.responseText.indexOf('43') >= 0) {
                        simpleDialog.error(i18n.noSetting);
                    } else {
                        simpleDialog.error(i18n.submit + i18n.fail);
                    }
                });
            },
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
                }
            },
            /**
             * 定时局部刷新
             */
            getShowData: function getShowData(){
                var boxEl = $("#link-edit-spot-table .c-table__tbody");
                var trElList = boxEl.find("tr"); // 表格行数据
                var boxHeight = boxEl.height(); // 可视区域高度
                var spotArr = []; // 需要展示的测点的数据
                var maxLength = trElList.length; // 表格数据的总数量
                for (var i = 0; i < maxLength; i++) {
                    var item = $(trElList[i]);
                    var _offsetTop = item.offset().top; // 偏移高度
                    // 判断是否在可视区域中
                    if(_offsetTop > 0 && _offsetTop <= boxHeight + 40){
                        spotArr.push(this.dataList[i].resource_id);
                    }else{
                        if (spotArr.length > 0) {
                            break;
                        }
                    }
                }
                return spotArr;
            },
            // 节流函数
            throttle: function throttle (method ,context) {
                clearTimeout(method.tID);
                method.tID = setTimeout (function () {
                    method.call(context);
                }, 500);
            },
            renderSelect: function renderSelect(mapper, value) {
                if (mapper[mapper.length - 1] == ";") {
                    mapper = mapper.substring(0, mapper.length - 1);
                }
                var maps = mapper.split(';'),
                    options = maps.map(function (map) {
                        var arr = map.split('='),
                            selected = arr[0] == value ? 'selected' : '';
                        return '<option value="' + arr[0] + '" ' + selected + '>' + arr[1] + '</option>';
                    });
                return '<select class="p-control__select">' + options.join('') + '</select>';
            },
        }
    });
});