/**
 * Created by hubin on 2016/12/12.
 */
var url = document.URL;
var resid = /resid=(\w+)/.exec(url) ? /resid=(\w+)/.exec(url)[1] : '';
var pId = /pId=(\w+)/.exec(url) ? /pId=(\w+)/.exec(url)[1] : '';
var importType = /importType=(\w+)/.exec(url) ? /importType=(\w+)/.exec(url)[1] : '';
require(['jquery', 'validationEngine', 'underscore', 'alert_dialog', 'i18n!page/equip_edit_basic_AU/nls/vars', 'vue', 'simple_dialog', 'base64'], function ($, validation, _, AlertDialog, vars, Vue, SimpleDialog, base64) {
    var groups = getGroups();//对应groups_dev.json文件
    var parent_citem = getParentCItem(pId);//父节点CI项
    var all_info = {};
    var spots_array = [];
    var device_type;
    var selectFlag = 0;
    var x_product = document.cookie.match(/X_PRODUCT=([^;]+);{0,1}/);
    if (x_product && x_product.length > 1) {
        x_product = x_product[1];
    } else {
        x_product = "gu";
    }
    if (x_product != "gu") {
        $("#equip-edit-basic-sbmb").css("display", "none");
    }

    language(vars);
    getDeviceInfo(); //获取设备信息

    var vm = new Vue({
        el: '.equip-edit-basic',
        data: {
            i18n: vars,
            spots: all_info.spots_info,
            templatePage: [false, false, false, false, false, false],
            showClearBtn: false
        },
        methods: {
            selectOut: function () {
                if (selectFlag == 0) {
                    $("#select-custom").css("display", "block");
                    selectFlag = 1;
                    if (event && event.preventDefault()) {
                        event.preventDefault();
                    } else {
                        window.event.returnValue = false;
                    }
                    return false;
                } else {
                    $("#select-custom").css("display", "none");
                    selectFlag = 0;
                    if (event && event.preventDefault()) {
                        event.preventDefault();
                    } else {
                        window.event.returnValue = false;
                    }
                    return false;
                }
            },
            //自定义select选中
            selectIn: function (event) {
                $("#select-custom").css("display", "none");
                selectFlag = 0;
            },
            clearTemplate: function () {
                window.selectNode = {
                    resource_id: "",
                    name: ""
                };
                $("#equip-mbbs").val("");
                $('.btn-save').removeAttr("disabled").removeClass("disable-btn").addClass("enable-btn");
                this.showClearBtn = false;
            }
        },
        watch: {
            templatePage: function (value, oldValue) {
                var valueFlag = 0;
                var text = [vars.yxylt, vars.gyxx, vars.cszt, vars.gjjl, vars.zcxx, vars.sbkz];
                var val = '';
                for (var i in value) {
                    if ((typeof(value[i]) == "boolean") && value[i]) {
                        val += text[i] + "/"
                        valueFlag = 1;
                    }
                }
                if (!valueFlag) {
                    val = vars.none;
                } else {
                    val = val.substring(0, val.length - 1);
                }
                if (selectFlag) {
                    $('.btn-save').removeAttr("disabled").removeClass("disable-btn").addClass("enable-btn");
                    // .css("background-color", "#4EA6ED");
                }
                $("#equip-template-page").val(val);
                $("#equip-template-page").attr("title", val);
            }
        },
        ready: function ready() {
        }
    });

    device_type = all_info.device_info.attributes.device_type;
    //资产名称
    $("#equip_zcmc").val(all_info.device_info.attributes.name);
    //检测条
    $("#equip_jct").val(all_info.device_info.attributes.u_monit || '0');
    //分类信息
    $("#equip_flxx").val([[getGroupValue(buildDeviceLevelId(device_type, 1)), getGroupValue(buildDeviceLevelId(device_type, 2)), getGroupValue(buildDeviceLevelId(device_type, 3))].join("/")].join("/"));
    //厂家信息
    $("#equip_cjxx").val([getGroupValue(buildDeviceLevelId(device_type, 4)), getGroupValue(buildDeviceLevelId(device_type, 5)), getGroupValue(buildDeviceLevelId(device_type, 6)), getGroupValue(buildDeviceLevelId(device_type, 7))].join("/"));
    //分类信息
    $("#equip_flxx").attr("title", [[getGroupValue(buildDeviceLevelId(device_type, 1)), getGroupValue(buildDeviceLevelId(device_type, 2)), getGroupValue(buildDeviceLevelId(device_type, 3))].join("/")].join("/"));
    $("#equip_cjxx").attr("title", [getGroupValue(buildDeviceLevelId(device_type, 4)), getGroupValue(buildDeviceLevelId(device_type, 5)), getGroupValue(buildDeviceLevelId(device_type, 6)), getGroupValue(buildDeviceLevelId(device_type, 7))].join("/"));
    //上架部署位置
    $("#equip_sjbswz").val(all_info.device_info.attributes._location_translated);
    $("#equip_sjbswz").attr("title", all_info.device_info.attributes._location_translated);
    //描述
    $("#description").text(all_info.device_info.attributes.description);
    //设备模板
    var tmpEquipType = all_info.device_info.attributes.ref_device;
    var tmpEquipName = getParentCItem(tmpEquipType);
    if (tmpEquipName) {
        tmpEquipName = tmpEquipName.name;
        vm.showClearBtn = true;
    } else {
        tmpEquipName = "";
    }
    $("#equip-mbbs").val(tmpEquipName);
    vm.templatePage = stringToBool(all_info.device_info.attributes.template_page.templateType.replace(/1/g, "true").replace(/0/g, "false").split("_"));

    //占用机柜位,起始U位填充
    $("#zyuw").length > 0 ? $("#zyuw").val(all_info.old_begin_u) : null;

    $(document).on("click", function (e) {
        if (!(e.originalEvent.target.matches(".mul-select") || e.originalEvent.target.parentNode.matches(".mul-select") || e.originalEvent.target.parentNode.parentNode.matches(".mul-select"))) {
            $("#select-custom").hide();
            selectFlag = 0;
        }
    });
    changeLimit(); //某些字段不允许修改

    //国际化
    function language(vars) {
        var _vars = $("[data-i18n]");
        for (var i = 0; i < _vars.length; i++) {
            var key = $(_vars[i]).attr("data-i18n");
            $(_vars[i]).text(vars[key]);
        }
    }

    //获取设备及相关CI项信息
    function getDeviceInfo() {
        //(1)查询设备CI项
        var data = {
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": resid
                }]
            }],
            "translate": 1
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/items",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(data),
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    all_info.device_info = data.data.resources[0];
                    window.selectNode = {};
                    window.selectNode.resource_id = all_info.device_info.attributes.ref_device ? all_info.device_info.attributes.ref_device : "";
                }
            },
            error: function (msg) {
                console.error(msg);
            }
        });
        //(2)查询设备下测点CI项
        data = {
            "resource_id": resid,
            "relation_code": "5"
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/relations",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(data),
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    all_info.spots_info = []
                    for (var i in data.data.resources) {
                        if (data.data.resources[i].attributes.group == '10') {
                            all_info.spots_info.push(data.data.resources[i]);
                        }
                    }
                }
            },
            error: function (msg) {
                console.error(msg);
            }
        });
        if (all_info.device_info.attributes.device_type.indexOf("2.2") == 0) {
            //(3)对于机柜，查询机柜空间CI项,机柜与机柜空间为8号关系
            data = {
                "resource_id": resid,
                "relation_code": "8"
            };
            $.ajax({
                url: ctx + "/api/v2/cmdb/resources/relations",
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: false,
                processData: false,
                success: function (data) {
                    if (data.error_code == "00" && data.data.resource_count > 0) {
                        all_info.jgkj_info = data.data.resources[0];
                    }
                },
                error: function (msg) {
                    console.error(msg);
                }
            });
            if (all_info.jgkj_info && all_info.jgkj_info.resource_id) {
                //(4)对于机柜，查询机柜空间下测点CI项
                data = {
                    "resource_id": all_info.jgkj_info.resource_id,
                    "relation_code": "5"
                };
                $.ajax({
                    url: ctx + "/api/v2/cmdb/resources/relations",
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(data),
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            all_info.jgkj_spots_info = [];
                            for (var i in data.data.resources) {
                                if (data.data.resources[i].attributes.group == '10') {
                                    all_info.jgkj_spots_info.push(data.data.resources[i]);
                                }
                            }
                        }
                    },
                    error: function (msg) {
                        console.error(msg);
                    }
                });
                if (parent_citem.space_type == 6) {
                    //(5)如果父节点为机柜列，查询当前机柜空间占用的机柜位。占用的机柜位与机柜空间为7号关系。
                    var data = {
                        "resource_id2": [all_info.jgkj_info.resource_id],
                        "relation_code": "7"
                    };

                    $.ajax({
                        url: ctx + "/api/v2/cmdb/resources/multi_relations",
                        type: "POST",
                        contentType: "*/*;charset=UTF-8",
                        data: JSON.stringify(data),
                        async: false,
                        processData: false,
                        success: function (data) {
                            if (data.error_code === "00") {
                                all_info.old_jgw = data.data.relations[0].resource_id1;
                            }
                        }
                    });
                }
            }
        }

        if (parent_citem.ci_type == "2" && parent_citem.device_info.indexOf("2.2") == 0) {
            //(6)如果编辑的设备父节点是机柜，查询该设备占用的所占用U位空间7号关系,
            data = {
                "resource_id2": all_info.device_info.resource_id,
                "relation_code": "7",
                "sorts": [{
                    "field": "resource_id",
                    "type": "ASC"
                }]
            };
            $.ajax({
                url: ctx + "/api/v2/cmdb/resources/multi_relations",
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                data: JSON.stringify(data),
                async: false,
                processData: false,
                success: function (data) {
                    if (data.error_code === "00") {
                        all_info.uwkj_info = data.data.relations;
                        all_info.old_begin_u = data.data.relations[0].resource_id1;
                    }
                }
            });
        }

        //(7)过滤机柜下可编辑的测点
        for (var index in all_info.spots_info) {
            var one_spot = all_info.spots_info[index];
            if (one_spot.attributes.data_source == "1") {
                spots_array.push(one_spot);
            }
        }
        //(8)过滤出机柜空间下可编辑的测点
        var jgkj_spots_array = [];
        for (var index in all_info.jgkj_spots_info) {
            var one_space_spot = all_info.jgkj_spots_info[index];
            for (var index1 in spots_array) {
                if (one_space_spot.attributes.alias == spots_array[index1].attributes.alias + "_free") {
                    jgkj_spots_array.push(one_space_spot);
                    break;
                }
            }
        }
        all_info.spots_info = spots_array;
        all_info.jgkj_spots_info = jgkj_spots_array;
        //(10)渲染编辑页面结构
        createDynamicRow(all_info);
        //(11)填充编辑页面数据
    }

    /* 获取 groups_dev.json 文件 */
    function getGroups() {
        var groups = null;
        $.ajax({
            url: ctx + "/device_template/groups_dev.json",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (data) {
                groups = data;
            }
        });
        return groups;
    }

    //获取父节点CI项
    function getParentCItem(resource_id) {
        if (!resource_id) {
            return;
        }
        var parent_citem = null;
        var rData = {
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": resource_id
                }]
            }]
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/items",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(rData),
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00" && data.data.resource_count > 0) {
                    parent_citem = data.data.resources[0].attributes;
                }
            }
        });
        return parent_citem;
    }

    //根据父节点获取所有的U位,通过父节点(机柜)8号关系查机柜空间，机柜空间的6号关系查U位
    function getAllUw(pId, p_device_type) {
        var jgkj = null;
        var all_uw = [];
        //当父节点不为机柜时，无U位空间
        if (!p_device_type || (p_device_type && p_device_type.indexOf("2.2") != 0)) {
            return all_uw;
        }
        var rData = {
            "resource_id": pId,
            "relation_code": "8"
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/relations",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(rData),
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    jgkj = data.data.resources[0];
                }
            }
        });
        rData = {
            "resource_id": jgkj.resource_id,
            "relation_code": "6"
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/relations",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(rData),
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    all_uw = data.data.resources;
                }
            }
        });
        return all_uw;
    }

    /* 根据分类 id 获取分类名称 */
    function getGroupValue(id) {
        for (var i = 0; i < groups.length; i++) {
            if (groups[i].id == id) {
                return groups[i].value;
            }
        }
    }

    //构建厂家信息与分类信息
    function buildDeviceLevelId(device_type, level) {
        var dTypes = device_type.split(".");
        var levelId = [];
        for (var i = 0; i < level; i++) {
            if (i < dTypes.length) {
                levelId.push(dTypes[i]);
            }
        }
        return levelId.join(".");
    }

    //U位是否被占用
    function isInclude(resource_id) {
        var cur_uwkjs = all_info.uwkj_info;
        for (var index in cur_uwkjs) {
            var uwkj = cur_uwkjs[index];
            if (uwkj.resource_id1 == resource_id) {
                return true;
            }
        }
        return false;
    }

    //动态创建行结构
    function createDynamicRow(data) {
        //(1)如果父级节点为机柜列，则机柜空间需要关联机柜位。目前并不允许修改
        if (parent_citem.space_type == 6) {
            var jgw = '<div class="equip-edit-basic-name"><label for="jgkj">' + vars.zyjgw + '</label><span class="colon">:</span></div><div class="equip-edit-basic-content"><select class="equip-edit-basic-input-short" id="jgkj" style="width: 322px;padding-left: 5px">'
            jgw += '</select></div>';
            $(".cut-line").after(jgw);
            //如果设备已上架则不能进行相应的机柜位修改
            if (data.device_info.attributes.status != '0') {
                fillSelect(data.old_jgw, true);
                $("#jgkj").attr("disabled", "disabled");
            } else {
                var all_jgw = [];
                //获取机柜列的机柜位使用情况
                var Data = {
                    "resource_id": parent_citem.resource_id,
                    "relation_code": "6"
                };
                $.ajax({
                    url: "/api/v2/cmdb/resources/relations",
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(Data),
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            all_jgw = data.data.resources;
                        } else {
                            throw new Error("查询机柜位失败");
                        }
                    },
                    error: function (data) {
                        throw new Error("查询机柜位失败");
                    }
                });
                if (all_jgw && all_jgw.length > 0) {
                    var option = '';
                    for (var i = 0; i < all_jgw.length; i++) {
                        if (all_jgw[i].attributes.resource_id == data.old_jgw) {
                            option += '<option selected="selected" value="' + all_jgw[i].attributes.resource_id + '">' + all_jgw[i].attributes.name + '</option>';
                        } else {
                            if (all_jgw[i].attributes.status == '1') {
                                option += '<option value="' + all_jgw[i].attributes.resource_id + '">' + all_jgw[i].attributes.name + '</option>';
                            }
                        }
                    }
                    $("#jgkj").append(option);
                }
            }
        }
        //(2)如果父级节点为机柜，则添加的设备需要占用U位。目前并不允许修改
        if (parent_citem.device_type && parent_citem.device_type.indexOf("2.2") == 0) {
            var all_uw = getAllUw(pId, parent_citem.device_type);//所有的U位
            var uw = '<div class="equip-edit-basic-name"><label for="jgkj">' + vars.zyuw + '</label><span class="colon">:</span></div><div class="equip-edit-basic-content"><select class="equip-edit-basic-input-short" id="zyuw" style="width: 322px;padding-left: 5px">'
            for (var index in all_uw) {
                var one_uw = all_uw[index];
                if (one_uw.attributes.status == 1 || isInclude(one_uw.resource_id)) {
                    uw += '<option value="' + one_uw.resource_id + '">' + one_uw.attributes.name + '</option>';
                }
            }
            uw += '</select></div>';
            $(".cut-line").after(uw);
        }
    }

    //保存
    $(".btn-save").click(function () {
        if (!$("#equip-edit-form").validationEngine("validate")) {
            parent.parent.loading.stopLoading();
            return;
        }
        saveEquip();
    });

    function saveEquip() {
        for (var index in all_info.jgkj_spots_info) {
            var jgkj_spot_info = all_info.jgkj_spots_info[index];
            for (var i in all_info.spots_info) {
                if (jgkj_spot_info.attributes.alias == all_info.spots_info[i].attributes.alias + "_free" || jgkj_spot_info.attributes.alias == all_info.spots_info[i].attributes.alias + "_capacity") {
                    jgkj_spot_info.attributes.default = parseFloat(jgkj_spot_info.attributes.default) + parseFloat(all_info.spots_info[index].attributes.default) - parseFloat(spots_array[index].attributes.default);
                }
            }
        }
        if (all_info.old_jgw) {
            if ($("#jgkj").val() && all_info.old_jgw != $("#jgkj").val()) {
                //机柜位变更，先解除机柜位和机柜空间的7号关系
                var param = "id1=" + all_info.old_jgw + "&id2=" + all_info.jgkj_info.resource_id + "&relation_code=7",
                    url = "/api/v2/cmdb/resources/relations?" + param;
                $.ajax({
                    url: url,
                    type: 'DELETE',
                    contentType: "*/*;charset=UTF-8",
                    processData: false,
                    async: false,
                    success: function (data) {
                    },
                    error: function (data) {
                        console.error('解除机柜位和机柜空间7号关系失败');
                    }
                });
                //变更机柜空间对机柜位的占用
                var resourseArr = [];
                var relationArr = [];
                relationArr.push({
                    "resource_id1": $("#jgkj").val(),
                    "resource_id2": all_info.jgkj_info.resource_id,
                    "relation_code": 7
                });
                resourseArr.push({
                    "resource_id": all_info.old_jgw,
                    "attributes": {
                        status: "1"
                    }
                });
                resourseArr.push({
                    "resource_id": $("#jgkj").val(),
                    "attributes": {
                        status: "2"
                    }
                });
                var jData = {
                    "resources": resourseArr,
                    "relations": relationArr,
                    "resource_count": resourseArr.length,
                    "relation_count": relationArr.length
                };
                $.ajax({
                    url: ctx + "/api/v2/cmdb/resources",
                    type: "PUT",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(jData),
                    async: false,
                    processData: false,
                    success: function (data) {

                    },
                    error: function (data) {
                        throw new Error("变更机柜位占用关系");
                    }
                });
            }
        }
        //更新历史履历
        var operateRecord = {
            "time": "",
            "operator": "",
            "changes": {}
        };
        //获取操作者
        var account = document.cookie.match(/ACCOUNT=([^;]+);{0,1}/);
        account = Base64.decode(account[1].split(';')[0]);
        $.ajax({
            type: "GET",
            url: '/api/v2/auth/employee?account=' + account,
            dataType: "json",
            async: false,
            success: function (res) {
                if (res.error_code == "00") {
                    if (res.data && res.data.name) {
                        operateRecord.operator = res.data.name;
                    }
                } else {
                    throw new Error();
                }
            },
            error: function (res) {
                throw new Error();
            }
        });
        operateRecord.time = new Date().getTime();
        if (all_info && all_info.device_info && all_info.device_info.attributes) {
            var attributes = all_info.device_info.attributes;
            if (attributes.name != $("#equip_zcmc").val()) {
                operateRecord.changes.name = {};
                operateRecord.changes.name.from = attributes.name;
                operateRecord.changes.name.to = $("#equip_zcmc").val();
            }
            if (attributes.description != $("#description").val()) {
                operateRecord.changes.description = {};
                operateRecord.changes.description.from = attributes.description;
                operateRecord.changes.description.to = $("#description").val();
            }
        }
        //若存在机柜空间，则同步更新机柜空间信息
        if (all_info.jgkj_info && all_info.jgkj_info.resource_id) {
            var updateData = {
                "resources": [],
                "relations": []
            };
            var updateResource = {};
            updateResource.resource_id = all_info.jgkj_info.resource_id;
            updateResource.attributes = {};
            updateResource.attributes.name = $("#equip_zcmc").val();
            updateResource.attributes.description = $("#description").val();
            updateData.resources.push(updateResource);
            updateData.resource_count = 1;
            updateData.relation_count = 0;
            var updateData = JSON.stringify(updateData);
            $.ajax({
                url: ctx + "/api/v2/cmdb/resources",
                type: "PUT",
                contentType: "*/*;charset=UTF-8",
                data: updateData,
                async: false,
                processData: false,
                success: function (data) {

                },
                error: function (msg) {
                    console.error(msg);
                }
            });
        }
        //(1)当前设备与板卡建立关联
        var board = getDeviceBoardId();
        all_info.device_info.attributes.board_id = board.boardId;
        all_info.device_info.attributes.board_options = board.boardOptions;
        //all_info.new_jgw = $("#jgkj").val();


        //(2)根据修改后的数据，构建请求参数
        var data = {
            "resources": [],
            "relations": []
        };
        //页面上可修改的部分包括设备下测点(联动修改机柜空间下对应测点)、设备本身
        all_info.device_info.attributes.name = $("#equip_zcmc").val();
        all_info.device_info.attributes.hasOwnProperty("u_monit") ? all_info.device_info.attributes.u_monit = $("#equip_jct").val() : null;
        all_info.device_info.attributes.ref_device = "selectNode" in window ? window.selectNode.resource_id : $("#equip-mbbs").val();
        all_info.device_info.attributes.template_page.equipType = "selectNode" in window ? window.selectNode.resource_id : $("#equip-mbbs").val();
        all_info.device_info.attributes.template_page.templateType = vm.templatePage.join("_").replace(/true/g, "1").replace(/false/g, "0");
        all_info.device_info.attributes.description = $("#description").val();
        var resources = data.resources.concat(all_info.spots_info).concat(all_info.jgkj_spots_info);
        data.resources = resources;
        all_info.device_info.operate_record = operateRecord;
        data.resources.push(all_info.device_info);
        var boards = [];
        if (all_info.device_info.resource_id) {
            if (all_info.device_info.resource_id.indexOf('0_') == '0') {
                if (all_info.device_info.attributes.board_id) {
                    for (var i = 0; i < all_info.device_info.attributes.board_id.length; i++) {
                        //构建用于回调连接树的数据集
                        var boardAttr = {
                            "ci_type": "7",
                            "resource_id": all_info.device_info.attributes.board_id[i],
                            "name": "E" + resid.substring(resid.indexOf("_") + 1) + ":" + all_info.device_info.attributes.name
                        };
                        boards.push(boardAttr);
                        //修改设备名称时，同时修改关联板卡的名称
                        var board = {
                            "resource_id": all_info.device_info.attributes.board_id[i],
                            "attributes": boardAttr
                        };
                        data.resources.push(board);
                    }
                }
            }
        }
        data.resource_count = data.resources.length;
        //(6)统一更新。更新成功后回调设备空间树与连接树。
        data.relation_count = data.relations.length;
        var jData = JSON.stringify(data);
        console.info(jData);
        $.ajax({
                url: ctx + "/api/v2/cmdb/resources",
                type: "PUT",
                contentType: "*/*;charset=UTF-8",
                data: jData,
                async: false,
                processData: false,
                success: function (data) {
                    if (data.error_code == "00") {
                        SimpleDialog.showBox({
                            boxType: 'ok',
                            time: 2000,
                            text: vars.bcsg
                        });
                        $('.btn-save').attr('disabled', 'true').addClass("disable-btn").removeClass("enable-btn");
                        // css("background-color", "#e0e0e0");
                        parent.parent.vm.changeNodeName(resid, $("#equip_zcmc").val());
                        if (!device_type.import_type || device_type.import_type && device_type.import_type == 0) {
                            for (var i in all_info.device_info.attributes.board_id) {
                                parent.parent.vm.changeLinkNodeName(all_info.device_info.attributes.board_id[i], "E" + resid.substring(2) + ":" + $("#equip_zcmc").val());
                            }
                        }
                    }
                },
                error: function (msg) {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.bcsb
                    });
                    console.error(msg);
                }
            }
        );
    }


    /* 获取设备板卡*/
    function getDeviceBoardId() {
        var board = {
            "boardId": [],
            "boardOptions": []
        };
        var data = {
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": resid
                }]
            }]
        };
        var jData = JSON.stringify(data);
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/items",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: jData,
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    board.boardId = data.data.resources[0].attributes.board_id;
                    board.boardOptions = data.data.resources[0].attributes.board_options;
                }
            }
        });
        return board;
    }


    function fillSelect(resid, flag) {
        //(1)查询设备CI项
        var data = {
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": resid
                }]
            }]
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/items",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            data: JSON.stringify(data),
            async: true,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    if (flag) {
                        var option = '<option value="' + resid + '">' + data.data.resources[0].attributes.name + '</option>';
                        $("#jgkj").append(option);
                    } else {

                    }
                }
            },
            error: function (msg) {
                console.error(msg);
            }
        });
    }

//什么不可以修改
    function changeLimit() {
        //编辑的是AU接入设备时
        if (importType == 3 || importType == 2) {
            $('#equip_zcmc').attr("disabled", "disabled")
            $('#description').attr("disabled", "disabled")
        }
        //U位高度,占用U位,占用机柜位不允许修改
        $("#u").attr("disabled", "disabled")
        $("#zyuw").attr("disabled", "disabled")
        //机柜位允许修改
        //$("#jgkj").attr("disabled", "disabled")
        //只有机柜存在检测条
        device_type.indexOf("2.2") != 0 ? !function () {
            $('.jct').css("display", "none")
        }() : null;
    }

    $(".equip-edit-basic").on("input", function () {
        $('.btn-save').removeAttr("disabled").removeClass("disable-btn").addClass("enable-btn");
        // .css("background-color", "#4EA6ED");
    });

    /**
     * 初始化校验
     */
    function initValidation() {
        var re = /^[^~`!@$\^*=+{}\[\]:;'"<>,\?|\/\\]*$/;
        $.validationEngineLanguage.allRules["normal"] = {
            'regex': re,
            'alertText': vars.tszf
        };
        $("#equip-edit-form").validationEngine({
            'validationEventTrigger': 'keyup blur'
        });
    }

    initValidation();

    //字符串false转bool
    function stringToBool(arr) {
        for (var i in arr) {
            if (arr[i] == "false") {
                arr[i] = false;
            }
            if (arr[i] == "true") {
                arr[i] = true;
            }
        }
        return arr;
    }

    // 选择模板标识
    $("#equip-mbbs").click(function () {
        var templateId = all_info.device_info.attributes.ref_device;
        AlertDialog.boardBox({
            title: vars.xzmb,
            detail: '<iframe src="../choose_template/choose_template.html?resource_id=' + templateId + '"></iframe>',
            size: 'normal'
        });
        // AlertDialog.confirmBox({
        //     title: vars.xzmb,
        //     detail: '<iframe src="../choose_template/choose_template.html?resource_id='+templateId+'"></iframe>',
        //     size: [document.body.offsetWidth * 0.4, document.body.offsetHeight * 0.6],
        //     confirm:vars.qr,
        //     //cancel:vars.qx,
        //     confirmFn: function () {
        //         $('.btn-save').removeAttr("disabled").removeClass("disable-btn").addClass("enable-btn");
        //             // .css("background-color", "#4EA6ED");
        //         if("selectNode" in window){
        //             $("#equip-mbbs").val(window.selectNode.name);
        //         }
        //     },
        //     cancelFn: function () {
        //         window.selectNode = {
        //             resource_id: all_info.device_info.attributes.template_page.equipType,
        //             name: $("#equip-mbbs").val(),
        //         }
        //     }
        // });
    });

    // 使能保存按钮
    window.changeTemplateData = function () {
        $('.btn-save').removeAttr("disabled").removeClass("disable-btn").addClass("enable-btn");
        if ("selectNode" in window) {
            $("#equip-mbbs").val(window.selectNode.name);
            if ($("#equip-mbbs").val()) {
                vm.showClearBtn = true;
            } else {
                vm.showClearBtn = false;
            }
        }
    };

    parent.parent.loading.stopLoading();
});