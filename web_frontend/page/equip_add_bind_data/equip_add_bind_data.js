/**
 * Created by xieyanmei on 2016/5/3.
 */
require([
    'vue',
    'jquery',
    'fetch',
    'table',
    'alert_dialog',
    'util',
    'i18n!page/equip_add_bind_data/nls/vars',
    'underscore',
    'simple_dialog',
], function (Vue, $, fetch, Table, AlertDialog, Util, vars, _, simpleDialog) {
    var currentNew;
    var total;
    var tableFlag = false;
    var transferData;
    try {
        var table = null;//table表格对象
        window.spot_arr = [];//板卡下测点CI项。内容为数组。以设备分组
        window.relations_arr = [];//自身板卡及其下测点与相应CI项的关系。内容为数组。以设备分组
        window.board_arr = [];//设备拥有的板卡。内容为数组。以设备分组
        var allData = window.parent.frames["add_basicinfo"].deviceData;
        var available_spots = [];//展示的测点
        var lastBindTo = "";//记录最后一次绑定ID
        var lastValueSource = "";//记录最后一次绑定的valueSource
        for (var index in allData) {
            var device = allData[index];
            var c_spots = [];
            available_spots.push(c_spots);
            for (var index1 in device.spots) {
                var spot = device.spots[index1];
                if (spot.data_source == "0" && spot.ci_type == "3") {
                    c_spots.push(spot);
                }
            }
        }
        var deviceNames = allData.map(function (item) {
            return item.device.name
        });
        //标记某设备是否绑定自身板卡
        var isCreateLink = deviceNames.map(function () {
            return false;
        });
        //当前操作的测点CI项
        var curSpot = {};
        var config = {
            order: {startIndex: 1},
            columns: [
                {
                    title: vars.cdmc,//测点名称
                    dataIndex: 'name',
                    width: '30px'//当标题th的宽度
                },
                {
                    title: vars.cdlx,//测点类型
                    dataIndex: 'access',
                    width: '30px',//当标题th的宽度
                    render: function (text) {
                        return vars[text];
                    }//自定义该列每行数据显示逻辑，默认显示数据文本
                },
                {
                    title: vars.cz,//操作
                    dataIndex: 'bindto',
                    width: '30px',//当标题th的宽度
                    render: function (text, index, record) {
                        //当前测点的采集是否来自于自身板卡
                        var has = !vm ? false : hasRelativeItem(record);
                        var bindStyle = 'color: #666;text-decoration:line-through;pointer-events: none;';
                        var bdStyle = !has ? 'color: #057BDD' : bindStyle;
                        var bgStyle = !has ? 'color: #057BDD;margin-right: 20px;' : bindStyle + 'margin-right: 20px;';
                        var jbStyle = !has ? 'color: #057BDD' : bindStyle;
                        var option = [
                            '<a style="' + bdStyle + '" href="javascript: void(0)" data-type="bd">' + vars.bd + '</a>',
                            '<a style="' + bgStyle + '" href="javascript: void(0)" data-type="bg">' + vars.bg +
                            '</a>\<a style="' + jbStyle + '" href="javascript: void(0)" data-type="jb">' + vars.jb + '</a>'
                        ];
                        return text ? option[1] : option[0];
                    },
                    clickFn: function (text, index, record, ev) {
                        switch (ev.target.dataset.type) {
                            case 'bd':
                                //绑定操作
                                //缓存当前操作测点CI项r
                                curSpot = {
                                    resource_id: record.resource_id,
                                    option_type: 'bd',
                                    rowIndex: index
                                };
                                //打开绑定弹出框
                                renderDialog({
                                    'valuetype': record.value_type,
                                    'access': record.access,
                                    'resid': record.resource_id,
                                    'lastValueSource': lastValueSource,
                                    'lastBindTo': lastBindTo
                                });
                                break;
                            case 'bg':
                                //变更绑定操作
                                //缓存当前操作测点CI项
                                curSpot = {
                                    resource_id: record.resource_id,
                                    option_type: 'bg',
                                    rowIndex: index
                                };
                                //打开绑定弹出框
                                renderDialog({
                                    'valuetype': record.value_type,
                                    'access': record.access,
                                    'resid': record.resource_id,
                                    'bindto': record.bindto,
                                    'valuesource': record.value_source
                                });
                                break;
                            case 'jb':
                                //解绑操作
                                //删除之前的绑定关系
                                delete vm.relationObj[curSpot.resource_id];
                                var curObj = allData[vm.left.current];//当前操作设备CI项
                                var options = curObj['device'].board_options;//当前操作设备关联的非自身板卡
                                var spot = available_spots[vm.left.current][index];//当前操作的测点
                                spot.value_source = '';
                                spot.bindto = '';
                                var index = _.indexOf(options, spot.boardId);
                                if (index > -1) {
                                    options.splice(index, 1);
                                }
                                spot.boardId = '';
                                updateTable(vm.left.current);
                                break;
                        }
                    }
                }
            ]
        };
        var vm = new Vue({
            el: '.p-bind-data',
            data: {
                i18n: vars,
                left: {
                    current: 0,
                    isCreateLink: isCreateLink//标记设备是否已关联采集板卡
                },
                devices: allData,
                relationObj: {}//缓存手动绑定关系
            },
            computed: {
                //构建最终的手动绑定关系
                relations: {
                    cache: false,
                    get: function () {
                        var arr = [];
                        for (var key in this.relationObj) {
                            arr.push({
                                "resource_id1": key,
                                "resource_id2": this.relationObj[key],
                                "relation_code": 14
                            });
                        }
                        return arr;
                    }
                }
            },
            methods: {
                //左侧设备列表点击事件
                toggleItem: function (index) {
                    try {
                        this.left.current = index;
                        updateTable(index);
                        var current = index;
                        var equip_name = 'E' + allData[current].device["resource_id"].split("_")[1] + ':' + allData[current].device["name"];
                        if (this.left.isCreateLink[index]) {
                            //如果当前设备关联自身板卡
                            $(".c-checkbox__label").addClass("p-checked-label-blue")
                            $(".c-checkbox__label").append("<style>.c-checkbox__label::after{visibility: visible;}</style>");
                            $("#board-create").attr("checked", true);
                            $(".p-edit-btn").addClass("enable-btn").removeClass("disable-btn");
                            // css("background", "#4EA6ED");
                            $(".p-edit-btn").on("click", function () {
                                currentNew = vm.left.current;
                                total = vm.left.isCreateLink.length;
                                try {
                                    var resource_id = $(this).attr("resid");
                                    var _string;
                                    var size = [];
                                    _string = '../link_basic_AU/link_basic.html?isDeviceClick=true&resource_id=' + resource_id + '&deviceNo=' + current + '&equip_name=' + equip_name;
                                    size = [document.body.offsetWidth * 0.5, document.body.offsetHeight * 0.8];
                                    var url = decodeURIComponent(_string);
                                    AlertDialog.boardBox({
                                        title: vars.bjlj,
                                        detail: '<iframe src="' + url + '" name="link_basic"></iframe>',
                                        size: size
                                    });
                                } catch (error) {
                                    simpleDialog.showBox({
                                        boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                        time: 2000,
                                        text: vars.operateFailed
                                    });
                                    throw error;
                                }
                            });
                        } else {
                            //如果当前设备未关联自身板卡
                            $(".c-checkbox__label").removeClass("p-checked-label-blue")
                            $(".c-checkbox__label").append("<style>.c-checkbox__label::after{visibility: hidden;}</style>");
                            $("#board-create").attr("checked", false);
                            $(".p-edit-btn").unbind("click").addClass("disable-btn").removeClass("enable-btn");
                            // css("background", "grey");
                        }
                    } catch (error) {
                        simpleDialog.showBox({
                            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                            time: 2000,
                            text: vars.operateFailed
                        });
                        throw error;
                    }
                }
            },
            ready: function () {
                table = new Table(this.$els.table, config);
                updateTable(0);
            }
        });

        equipNameCut();

        brdIs() ? $(".p-add_way").css("display", "block") : $(".p-add_way").css("display", "none");

        window.vm = vm;

        window.saveCallback = function () {
            var k = 0;
            for (var i = currentNew + 1; i < total; i++) {
                //(1)标记当前设备已关联自身板卡
                vm.left.isCreateLink[i] = true;
                //(2)创建板卡及相应CI项、关系
                createBoardLink(i);
                var params = window.board_arr[currentNew][0].attributes.transfer.replace(/\=/g, ';');
                var paramsArr = params.split(";");
                if (paramsArr[1] == 'TcpTransfer' || paramsArr[1] == 'ComTransfer' || paramsArr[1] == 'XbmAgentTransfer') {
                    for (var m = 0; m < paramsArr.length; m = m + 2) {
                        if (paramsArr[m] == "addr") {
                            var n = parseInt(paramsArr[m + 1], 16) + 1 + k;
                            if (n < 10) {
                                n = parseInt("0" + n).toString(16);

                            }
                            if (n < 16) {
                                paramsArr[m + 1] = "0" + parseInt(n).toString(16);
                            } else {
                                paramsArr[m + 1] = parseInt(n).toString(16);
                            }
                        }
                    }
                    params = '';
                    for (var j = 0; j < paramsArr.length; j++) {
                        if (j % 2 == 0) {
                            params = params + paramsArr[j] + '=';
                        } else {
                            params = params + paramsArr[j] + ";";
                        }
                    }
                } else {
                    params = window.board_arr[currentNew][0].attributes.transfer.replace(/\;/g, '=');
                }
                window.board_arr[i][0].attributes.transfer = params.substr(0, params.length - 1);
                //采集间隔
                window.board_arr[i][0].attributes.limit_interval = window.board_arr[currentNew][0].attributes.limit_interval;
                k++;
            }
        };

        //注册板卡采集按钮的点击事件
        $("#board-create").on('click', function () {
            $(".c-checkbox__label").removeClass("p-checked-label-blue")
            parent.parent.loading.init({target: ".right-panel"})
            setTimeout(function () {  //TRY CARCH 耗费一定的性能，此处做延时处理
                try {
                    //拿到左边点击的是第几个设备
                    current = vm.left.current;
                    currentNew = vm.left.current;
                    total = vm.left.isCreateLink.length;
                    var equip_name = 'E' + allData[current].device["resource_id"].split("_")[1] + ':' + allData[current].device["name"];
                    if ($("#board-create").prop("checked") && !vm.left.isCreateLink[current]) {
                        //关联自身板卡
                        //(1)标记当前设备已关联自身板卡
                        vm.left.isCreateLink[current] = true;
                        //(2)创建板卡及相应CI项、关系
                        createBoardLink(current);
                        //(3)注册编辑板卡参数按钮的点击事件，将按钮置为可用颜色
                        $(".p-edit-btn").on("click", function () {
                            try {
                                //当前板卡ID
                                var resource_id = $(this).attr("resid");
                                var _string;
                                var size = [];
                                _string = '../link_basic_AU/link_basic.html?isDeviceClick=true&resource_id=' + resource_id + '&deviceNo=' + current + '&equip_name=' + equip_name;
                                size = [document.body.offsetWidth * 0.5, document.body.offsetHeight * 0.8];
                                var url = decodeURIComponent(_string);
                                var instance = AlertDialog.boardBox({
                                    title: vars.bjlj,
                                    detail: '<iframe src="' + url + '" name="link_basic"></iframe>',
                                    size: size
                                });
                            } catch (error) {
                                simpleDialog.showBox({
                                    boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                                    time: 2000,
                                    text: vars.operateFailed
                                });
                                throw error;
                            }
                        }).addClass("enable-btn").removeClass("disable-btn");
                        // css("background", "#4EA6ED");
                        //（4）全量更新表格展示
                        updateTable(current);
                        parent.parent.loading.stopLoading();
                    } else {
                        //取消自身板卡关联
                        //(1)删除自身板卡
                        deleteLink(current);
                        $("#board-create").attr("checked", false);
                        //    $(".c-checkbox__label").append("<style>.c-checkbox__label::after{visibility: hidden;}</style>");
                        //(2)标记当前设备未关联自身板卡
                        vm.left.isCreateLink[current] = false;
                        //(3)去除编辑板卡参数按钮的点击事件，将按钮置为不可用颜色
                        $(".p-edit-btn").unbind("click").addClass("disable-btn").removeClass("enable-btn");
                        // css("background", "grey");
                        //(4)全量更新表格展示
                        updateTable(current);
                        parent.parent.loading.stopLoading();
                    }
                } catch (error) {
                    simpleDialog.showBox({
                        boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
                        time: 2000,
                        text: error.message
                    });
                    parent.parent.loading.stopLoading();
                    throw error;
                }
            }, 1000)
        });
    } catch (error) {
        simpleDialog.showBox({
            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
            time: 2000,
            text: vars.operateFailed
        });
        throw error;
    }

    //手动绑定回调
    window.dialogCallback = function (resId, valuesource, boardId) {
        lastBindTo = resId;
        lastValueSource = valuesource;
        updateRelations(resId, parseInt(valuesource), boardId);
        removeAlertDialog();
    };


    //手动绑定回调处理方法
    function updateRelations(resId, valuesource, boardId) {
        var curDeviceIndex = vm.left.current;
        vm.relationObj[curSpot.resource_id] = resId;
        var boardOptions = allData[curDeviceIndex]['device'].board_options;
        var currentSpot = available_spots[curDeviceIndex][curSpot.rowIndex];
        if (boardId) {
            if (curSpot.option_type === 'bd') {
                var index = _.indexOf(boardOptions, boardId);
                if (index < 0) {
                    boardOptions.push(boardId);
                }
            }
            if (curSpot.option_type === 'bg') {
                var prevIndex = _.indexOf(boardOptions, currentSpot.boardId);
                if (prevIndex > 0) {
                    boardOptions.splice(prevIndex, 1);
                }
                boardOptions.push(boardId);
            }
        }
        currentSpot['bindto'] = resId;
        currentSpot['boardId'] = boardId;
        currentSpot['value_source'] = valuesource;
        updateTable(curDeviceIndex);
    }

    //全量更新表格
    function updateTable(index) {
        if (!tableFlag) {
            table.update({
                order: {
                    startIndex: 1
                },
                dataSource: available_spots[index].slice(0, 300)
            });
            available_spots[index].length > 300 && $("#loading-all-spots").length < 1 ? $("tbody").append("<span id='loading-all-spots' style='height:32px;text-align: center;display: block;width: 300%;line-height：32px'>加载全部测点</span>") : null;
            $("#loading-all-spots").click(function () {
                parent.parent.loading.init({target: ".right-panel"});
                setTimeout(function () {
                    table.update({
                        order: {
                            startIndex: 1
                        },
                        dataSource: available_spots[index]
                    });
                    $("#loading-all-spots").remove();
                    tableFlag = true;
                    parent.parent.loading.stopLoading();
                }, 500)
            });
        } else {
            table.update({
                order: {
                    startIndex: 1
                },
                dataSource: available_spots[index]
            });
        }
    }

    //构建请求参数列表
    function getParams(params) {
        var arr = [];
        for (var key in params) {
            arr.push(key + '=' + params[key]);
        }
        return arr.join('&');
    }

    //绑定与变更操作时，打开测点绑定弹出框
    function renderDialog(param) {
        var params = getParams(param);
        AlertDialog.boardBox({
            title: vars.bd,
            detail: '<iframe src="../space_edit_spot_bind/space_edit_spot_bind.html?' + params + '"></iframe>',
            size: [document.body.offsetWidth * 0.6, document.body.offsetHeight * 0.8]
        });
    }

    //判断是否存在.brd
    function brdIs() {
        var boardFile = allData[0].device.board_template[0].split(".").join("_");
        var boardFileName = boardFile + '.brd';
        var flag = true;
        $.ajax({
            url: ctx + "/device_template/drivers/" + boardFileName,
            type: 'GET',
            contentType: "*/*;charset=UTF-8",
            processData: false,
            async: false,
            success: function (data) {
                flag = true;
            },
            error: function (data) {
                flag = false;
            }
        })
        return flag;
    }

    //创建板卡连接
    function createBoardLink(deviceNo) {
        //(1)获取对应的板卡模板文件。TODO，每个设备自身可以拥有多个板卡。
        var boardFile = allData[deviceNo].device.board_template[0].split(".").join("_");
        var boardFileName = boardFile + '.brd';
        if (!transferData) {
            $.ajax({
                url: "/device_template/config_ui.json",
                type: "GET",
                contentType: "*/*;charset=UTF-8",
                async: false,
                processData: false,
                success: function (data) {
                    if (data.groups) {
                        transferData = data.groups[0].dialogs;
                    }
                },
                error: function (data) {
                    //console.log(data);
                }
            });
        }
        $.ajax({
            url: ctx + "/device_template/drivers/" + boardFileName,
            type: 'GET',
            contentType: "*/*;charset=UTF-8",
            processData: false,
            async: false,
            success: function (data) {
                if (!data) {
                    throw new Error(vars.operateFailed);
                }
                $.ajax({
                    url: ctx + "/api/v2/cmdb/resources/new_id?rule_name=device",
                    async: false,
                    data: {
                        "count": 1
                    },
                    success: function (no) {
                        if (no.error_code != "00") {
                            throw new Error(vars.operateFailed);
                        }
                        //(2)构建板卡CI项
                        var resid = '0_' + no.data.new_id[0];
                        data.board["resource_id"] = resid;
                        //把板卡ID缓存在编辑板卡参数按钮上，方便在编辑板卡参数时取数据
                        $(".p-edit-btn").attr("board-id", resid);
                        //每次创建前先置空本设备的板卡ID
                        allData[deviceNo].device["board_id"] = [];
                        allData[deviceNo].device["board_id"].push(resid);
                        data.board["parent_id"] = 'link_root';
                        data.board["is_collect"] = 1;
                        data.board["subsystem_type"] = 0;
                        data.board["location"] = data.board["parent_id"];
                        //板卡名称添加设备编号作为前缀
                        data.board["name"] = 'E' + allData[deviceNo].device["resource_id"].split("_")[1] + ':' + allData[deviceNo].device["name"];
                        //默认transfer。
                        var transferId = data.board["transfer"].split(",")[0];
                        for (var transferIndex = 0; transferIndex < transferData.length; transferIndex++) {
                            if (transferId == transferData[transferIndex].id) {
                                var transferParams = transferData[transferIndex].params;
                                var params = "";
                                for (var transferParamsIndex = 0; transferParamsIndex < transferParams.length; transferParamsIndex++) {
                                    if (transferParams[transferParamsIndex].key == "transfer") {
                                        params = params + transferParams[transferParamsIndex].key + '=' + transferId + ';';
                                    } /*else if (transferParams[transferParamsIndex].key == "com") {
                                     params = params + transferParams[transferParamsIndex].key + '=' + comList + ';';
                                     } */ else {
                                        params = params + transferParams[transferParamsIndex].key + '=' + transferParams[transferParamsIndex].default + ';';
                                    }
                                }
                                params = params.substring(0, params.length - 1);
                                data.board["transfer"] = params;
                                break;
                            }
                        }
                        board_arr[deviceNo] = [{
                            "resource_id": data.board["resource_id"],
                            "attributes": data.board
                        }];
                        //（3）构建父节点与板卡的5号关系，以及当前设备与板卡的14号关系
                        relations_arr[deviceNo] = [{
                            "resource_id1": data.board["parent_id"],
                            "resource_id2": data.board["resource_id"],
                            "relation_code": 5
                        }, {
                            "resource_id1": allData[deviceNo].device["resource_id"],
                            "resource_id2": data.board["resource_id"],
                            "relation_code": 14
                        }];
                        //(4)构建板卡下测点CI项及相应关系
                        for (var k in data.spots) {
                            data.spots[k].parent_id = resid;
                            data.spots[k].resource_id = resid + '_' + data.spots[k].id;
                            data.spots[k].location = data.board["location"] + '/' + data.spots[k].parent_id;
                        }
                        var resources_spot_list, relation_list, board_relation_list;
                        spot_arr[deviceNo] = [];
                        for (var j = 0; j < data.spots.length; j++) {
                            //(4.1)构建板卡下测点CI项
                            resources_spot_list = {
                                "resource_id": data.spots[j].resource_id,
                                "attributes": data.spots[j]
                            };
                            spot_arr[deviceNo].push(resources_spot_list);
                            //（4.2）构建板卡与其下测点的5号关系
                            relation_list = {
                                "resource_id1": data.spots[j].parent_id,
                                "resource_id2": data.spots[j].resource_id,
                                "relation_code": 5
                            };
                            relations_arr[deviceNo].push(relation_list);
                            //（4.3）构建设备测点与板卡测点的14号关系
                            for (var n in allData[deviceNo].spots) {
                                //某个设备下的测点，可以一部分来自于自身板卡(由map_ids来判定)，另一部分手动绑定。
                                if (data.spots[j].map_ids == allData[deviceNo].spots[n].id) {
                                    //对于可绑定自身板卡的测点，先去除之前的手动绑定关系。
                                    for (var m = 0; m < vm.relations.length; m++) {
                                        if (vm.relations[m].resource_id1 == allData[deviceNo].spots[n].resource_id) {
                                            delete vm.relationObj[vm.relations[m].resource_id1];
                                            break;
                                        }
                                    }
                                    //建立自动绑定关系
                                    board_relation_list = {
                                        "resource_id1": allData[deviceNo].spots[n].resource_id,
                                        "resource_id2": data.spots[j].resource_id,
                                        "relation_code": 14
                                    };
                                    relations_arr[deviceNo].push(board_relation_list);
                                    //测点的数据来源为采集。
                                    allData[deviceNo].spots[n]["value_source"] = 0;
                                    break;
                                }
                            }
                        }
                    },
                    error: function (data) {
                        throw new Error(vars.operateFailed);
                    }
                });
            },
            error: function (data) {
                throw new Error(vars.hqbkwjsb);
            }
        })
    }

    //删除当前操作设备自身的板卡
    function deleteLink(index) {
        /*//删除板卡CI项
         board_arr.splice(index, 1);
         //删除板卡下测点CI项
         spot_arr.splice(index, 1);
         //删除板卡相应的关系
         relations_arr.splice(index, 1);*/
        //删除板卡CI项
        delete board_arr[index];
        //删除板卡下测点CI项
        delete spot_arr[index];
        //删除板卡相应的关系
        delete relations_arr[index];
        allData[index].device["board_id"] = [];
    }

    //处理设备名称过长显示问题
    function equipNameCut() {
        for (var i = 0; i < $(".p-bind-data_left-item").length; i++) {
            var dName = $(".p-bind-data_left-item").eq(i).text().trim();
            if (dName.length > 5) {
                $(".p-bind-data_left-item").eq(i).text(dName.substring(0, 4) + "...");
                $(".p-bind-data_left-item").eq(i).attr("title", dName);
            }
        }
    }

    //判断表格中的某个测点是否采集于自身板卡
    function hasRelativeItem(record) {
        var curArr = relations_arr[vm.left.current];
        if (!curArr) return false;
        return curArr.some(function (item) {
            return item.resource_id1 === record.resource_id
        })
    }

    parent.parent.loading.stopLoading();
});