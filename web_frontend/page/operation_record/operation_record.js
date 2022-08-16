'use strict';

require(['jquery', 'i18n!page/operation_record/nls/vars', 'vue', 'xbDataTables', 'datePicker', 'alert_dialog', 'simple_dialog', 'loading', 'easyui', '../../js/component/panigition/panigition'], function ($, vars, Vue, xbDataTables, datePicker, AlertDialog, SimpleDialog, loading, easyui, Panigition) {
    $(document).keydown(function () {
        if (event.keyCode == 13) {
            vm.search();
            return false;
        }
    });

    $(window).resize(function () {
        $("#op_table").datagrid('resize', {
            width: $("#opSearch").width() - 8,
            height: $("#opSearch").height() - 80
        });
    });

    var loadingTable = new loading();
    var paging = null;

    var searchCondition = {
        "where": [{
            "terms": []
        }],
        "sorts": [{
            "field": "time",
            "type": "DESC"
        }],
        "page": {
            "number": 1,
            "size": 20
        }
    };

    var OP_TYPE = ['<label>' + vars.unknown + '</label>', '<label>' + vars.add + '</label>', '<label>' + vars['delete'] + '</label>', '<label>' + vars.modification + '</label>', '<label>' + vars.login + '</label>', '<label>' + vars.logout + '</label>', '<label>' + vars.move + '</label>', '<label>' + vars.enable + '</label>', '<label>' + vars.disable + '</label>', '<label>' + vars.binding + '</label>', '<label>' + vars.unBinding + '</label>'];

    var columns = [
        {field: "user", title: vars.czry, align: "center", sortable: true, width: 140},
        {
            field: "module",
            title: vars.fwmk,
            align: "center",
            width: 140,
            formatter: function formatter(value, row, index) {
                if (vars[value]) {
                    return vars[value];
                } else {
                    return value;
                }
            }
        }, {
            field: "type", title: vars.czlx, align: "center", width: 140,
            formatter: function formatter(value, row, index) {
                //return OP_TYPE[value];
                if (vars[value]) {
                    return vars[value];
                } else {
                    return value;
                }
            }
        }, {field: "desc", title: vars.cznr, align: "center", width: 140},{field: "time", title: vars.czsj, align: "center", sortable: true, width: 140}, {
            field: "ip",
            title: vars.lfdz,
            align: "center",
            width: 140
        },  {
            field: "result", title: vars.czjg, align: "center", width: 80,
            formatter: function formatter(value, row, index) {
                if (value == '0') {
                    return vars.success;
                } else if (value == '1') {
                    return vars.fail;
                }
                return value;
            }
        }];

    // {field: "id", title: vars.param, align : "center", width: 80,
    //     formatter(value, row, index){
    //         return "<a href=\"#\" onclick=\"detail('"+ index + "')\" style=\"color: #1F93F1; text-decoration: none;\">"+vars.detail+"</a>";
    //     }}
    var vm = new Vue({
        el: "#opSearch",
        data: {
            i18n: vars,
            content: "",
            startDate: "",
            endDate: "",
            opUser: "",
            recordTotal: 0,
            totalPage: 0,
            initDefault: false,
            item: {
                itemNums: [10, 20, 50],
                itemN: 20
            },
            exportGuid: "", // 导出所需变量，唯一标志
            disableSign: false // 导出按钮是否可点击样式标志
        },
        methods: {
            search: function search() {
                if (this.content.length > 20) {
                    SimpleDialog.warning(vars.cznrcgzj);
                    return;
                }
                if (this.opUser.length > 20) {
                    SimpleDialog.warning(vars.czrycgzj);
                    return;
                }
                if (!new RegExp(/^[^~`!@$￥#%\^&*=+{}\[\]:;'"<>,\?|\/\\]*$/).test(this.opUser)) {
                    SimpleDialog.warning(vars.czrytszf);
                    return;
                }

                this.initDefault = true;
                searchCondition.where[0].terms = [];
                if (this.content.trim() != "") {
                    searchCondition.where[0].terms.push({
                        "field": "desc",
                        "operator": "like",
                        "value": this.content.trim()
                    });
                }
                if (this.startDate != "" && this.endDate != "") {
                    var startDate = this.startDate + " 00:00:00";
                    var endDate = this.endDate + " 23:59:59";
                    searchCondition.where[0].terms.push({
                        "field": "time",
                        "operator": "gt",
                        "value": startDate
                    });
                    searchCondition.where[0].terms.push({
                        "field": "time",
                        "operator": "lt",
                        "value": endDate
                    });
                } else if (this.startDate == "" && this.endDate != "") {
                    SimpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: vars.qsrkssj
                    });
                    return;
                } else if (this.startDate != "" && this.endDate == "") {
                    SimpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: vars.qsrjssj
                    });
                    return;
                }
                if (this.opUser.trim() != "") {
                    searchCondition.where[0].terms.push({
                        "field": "user",
                        "operator": "like",
                        "value": this.opUser.trim()
                    });
                }
                searchCondition.page.number = 1;
                searchCondition.page.size = this.item.itemN;
                getData(searchCondition, 1, this, true);
                loadingTable.init();
            },
            clear: function clear() {
                this.content = "";
                this.startDate = "";
                this.endDate = "";
                this.opUser = "";
            },
            toggleLeft: function toggleLeft() {
                $(".datagrid-body").css("opacity", "0");
                var width = $(document).width() - 40;
                if ($(".left__toggle").hasClass("left__toggle--close")) {
                    $(".opRecord").css("width", "33%");
                    $("#opSearchForm").css("display", "block");
                    $(".left__toggle").css("left", "calc(100% - 8px)");
                    $("#op_table_wrapper").css("width", "67%");
                    $(".left__toggle").removeClass("left__toggle--close");
                    width = $(document).width() * 0.67 - 25;
                } else {
                    $(".opRecord").css("width", "8px");
                    $(".left__toggle").css("left", "calc(100% - 8px)");
                    $("#opSearchForm").css("display", "none");
                    $(".left__toggle").addClass("left__toggle--close");
                    $("#op_table_wrapper").css("width", "calc( 100% - 9px)");
                    $("#op_table").css("width", "calc( 100% - 9px)");
                }
                $("#op_table").datagrid({
                    width: width
                });
                getData(searchCondition, searchCondition.page.number, this);
            },
            exportLogs: function exportLogs() {
                // 导出日志
                exportLogsEvent(this);
            }
        },
        ready: function ready() {
            init(this);
        },
        watch: { // 增加watch是为了解决输入中文时校验不及时的问题
            'content': function content(val) {
                checkInput();
            },
            'opUser': function opUser(val) {
                checkInput();
            }
        }
    });

    vm.$watch('item.itemN', function (val) {
        searchCondition.page.size = val;
        searchCondition.page.number = 1;
        getData(searchCondition, 1, vm);
    });

    function init(vueData) {
        var tableHeight = $("#opSearch").height() - 80;
        $("#op_table").height(tableHeight);
        $("#op_table").datagrid({
            striped: true,
            autoRowHeight: false,
            emptyMsg: vars.noData,
            fitColumns: true,
            frozenColumns: [[{field: "seq", title: vars.seq, align: "center", width: 50}]],
            columns: [columns],
            onSortColumn: function onSortColumn(sort, order) {
                searchCondition.sorts = [{
                    "field": sort,
                    "type": order
                }];
                getData(searchCondition, 1, vueData);
            },
            onClickRow: function onClickRow(rowIndex, rowData) {
                $(this).datagrid("unselectRow", rowIndex);
            }
        });
        $("#op_table").datagrid('loadData', []);
        $("td").each(function (index, domEle) {
            $(domEle).attr("title", domEle.innerText);
        });
        $("th").each(function (index, domEle) {
            $(domEle).attr("title", domEle.innerText);
        });
        paging = new Panigition(vueData.$els.panigition, 1, toPage);
    }

    function getData(condition, index, vueData) {
        index = (index - 1) * vueData.item.itemN + 1;
        $.ajax({
            url: '/api/v2/system/op_record',
            type: 'POST',
            processData: false,
            contentType: "*!/!*;charset=UTF-8",
            timeout: 10000,
            data: JSON.stringify(condition),
            success: function success(dataSource) {
                vueData.recordTotal = dataSource.data.page.total;
                vueData.totalPage = Math.ceil(vueData.recordTotal / vueData.item.itemN);
                dataSource.data.records.forEach(function (item) {
                    item.seq = index;
                    index++;
                });
                $("#op_table").datagrid('loadData', dataSource.data.records);
                $("td").each(function (index, domEle) {
                    $(domEle).attr("title", domEle.innerText);
                });
                $("th").each(function (index, domEle) {
                    $(domEle).attr("title", domEle.innerText);
                });
                loadingTable.stopLoading();
                $(".datagrid-body").css("opacity", "1");
                console.log(toPage,vueData.totalPage)
                try{
                    paging.update({current: dataSource.data.page.number,pageSum:vueData.totalPage})    
                } catch(e) {
                    paging.update({current: 1,pageSum:1})
                }
                
            },
            error: function error(json, textStatus) {
                if (textStatus == "timeout") {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.timeout
                    });
                } else {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.searchError
                    });
                }
                loadingTable.stopLoading();
            }
        });
    }

    function toPage(index) {
        searchCondition.page.number = index;
        searchCondition.page.size = vm.item.itemN;
        getData(searchCondition, index, vm);
    }

    function detail(index) {
        var param = $("#op_table").datagrid('getRows')[index];
        $.ajax({
            url: '/api/v2/system/op_record/parameter?id=' + param.id,
            type: "GET",
            async: true,
            processData: false,
            timeout: 10000,
            success: function success(json) {
                var parameter = json.data.parameter;
                parameter = parameter.replace(/u'/g, '"');
                parameter = parameter.replace(/'/g, '"');
                try {
                    parameter = parameter.replace(/:None/g, ':"None"');
                    parameter = parameter.replace(/:True/g, ':"True"');
                    parameter = parameter.replace(/: None/g, ':"None"');
                    parameter = parameter.replace(/: True/g, ':"True"');
                    parameter = JSON.parse(parameter);
                } catch (e) {
                    parameter = json.data.parameter;
                }
                var detail = JSON.stringify(parameter, null, 4);
                if (param.desc.length > 10) {
                    param.desc = param.desc.substring(0, 10) + "...";
                }
                AlertDialog.boardBox({
                    title: vars.paramDetail + param.desc, // 配置title内容，默认值为：确认框
                    detail: "<div style='text-align: left; padding: 5px; overflow: auto; width: 410px; height: 270px'><textarea style='width: 402px; height: 259px; resize:none' readonly>" + detail + "</textarea></div>", // 显示的提示信息，可以传入html字符串
                    size: [420, 333] // 设置弹框大小，可选项有：large，normal，mini;也可传入指定尺寸：[1024/*宽*/,800/*高*/]
                });
            },
            error: function error(json, textStatus) {
                if (textStatus == "timeout") {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.timeout
                    });
                } else {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.searchError
                    });
                }
            }
        });
    }

    $(".inputTest").on("input propertychange", function () {
        checkInput();
    });

    // 对日志内容、操作人员进行实时校验
    function checkInput() {
        if (vm.content.length > 20) {
            SimpleDialog.showBox({
                boxType: 'warn',
                time: 2000,
                text: vars.cznrcgzj
            });
        }
        if (vm.opUser.length > 20) {
            SimpleDialog.showBox({
                boxType: 'warn',
                time: 2000,
                text: vars.czrycgzj
            });
        }
        if (!new RegExp(/^[^~`!@$￥#%\^&*=+{}\[\]:;'"<>,\?|\/\\]*$/).test(vm.opUser)) {
            SimpleDialog.showBox({
                boxType: 'warn',
                time: 2000,
                text: vars.czrytszf
            });
            return;
        }
    }

    /**
     * 导出日志事件
     * @param vue
     */
    function exportLogsEvent(vue) {
        var queryData = {};
        queryData.where = searchCondition.where;
        queryData.sorts = searchCondition.sorts;
        vars['export'] = vars.exporting;
        $("#exportButton").attr("disabled", "disabled");
        $("#exportButton").css('width', '120px');
        vue.disableSign = true;
        $.ajax({
            type: "GET",
            url: "/api/v3/system/oplog/export",
            dataType: "json",
            // async: true,
            // data: JSON.stringify(queryData),
            contentType: "application/json",
            success: function success(json) {
                vue.exportGuid = json.data;
                // getExportProgress(vue.exportGuid);
            },
            error: function error() {
                vars['export'] = vars.exported;
                $("#exportButton").attr("disabled", false);
                $("#exportButton").css('width', '100px');
                vue.disableSign = false;
                SimpleDialog.showBox({
                    boxType: 'error',
                    time: 2000,
                    text: vars.exportFail
                });
            }
        });
    }

    /**
     * 获取导出进度
     * @param guid 唯一的标志
     */
    function getExportProgress(guid) {
        $.ajax({
            url: "/api/v2/progress",
            type: "post",
            data: JSON.stringify({
                "task_id": guid
            }),
            contentType: "application/json",
            success: function success(json) {
                if (json.data.total) {
                    //避免出现NaN的问题
                    var progress = json.data.total == 0 ? 0 : parseInt(json.data.has_export / json.data.total * 100);
                    vars['export'] = vars.exporting + progress + "%";
                }

                if (json.data.status == "0" || json.data.status == "1") {
                    //0--未开始，1--进行中
                    setTimeout(function () {
                        getExportProgress(guid);
                    }, 2000);
                } else if (json.data.status == "2") {
                    //2--完成
                    window.location = json.data.filename;
                    vars['export'] = vars.exported;
                    $("#exportButton").attr("disabled", false);
                    $("#exportButton").css('width', '100px');
                    vm.disableSign = false;
                    SimpleDialog.showBox({
                        boxType: 'ok',
                        time: 3000,
                        text: json.data.total < 65535 ? vars.exportSuccess : vars.exportSuccessMax
                    });
                } else {
                    //3--失败，4--没有此任务
                    vars['export'] = vars.exported;
                    $("#exportButton").attr("disabled", false);
                    $("#exportButton").css('width', '100px');
                    vm.disableSign = false;
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.exportFail
                    });
                }
            },
            error: function error() {
                vars['export'] = vars.exported;
                $("#exportButton").attr("disabled", false);
                vm.disableSign = false;
                SimpleDialog.showBox({
                    boxType: 'error',
                    time: 2000,
                    text: vars.exportFail
                });
                clearInterval(timer);
            }
        });
    }

    window.detail = detail;
});