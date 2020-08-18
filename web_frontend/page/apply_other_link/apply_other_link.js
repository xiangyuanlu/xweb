/* 根据键值key，查找对应的QueryString */
function getQueryString(key) {
    var reValue = "";
    var url = document.URL;
    var ind = url.indexOf("?");
    if (ind > 0) {
        var tmp = url.substr(ind + 1).split("&");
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
    }
    return reValue;
}
/* 测点 resource_id */
var resid = getQueryString("resid");

require(['jquery', 'zTree', 'i18n!page/apply_other_link/nls/vars', 'simple_dialog', 'vue', '../../js/ht/util/pointsort.js', 'progressbar'], function ($, zTree, vars, simpleDialog, Vue, pointsort, Progressbar) {

    var residArr = []; //选中的设备的resid
    var linkPage = {}; //设备模板信息
    var selectLink = {};
    var transfers = null;
    var config_ui_data = null;
    var config_sys_com = null;
    var progressbar = null;
    var vm = new Vue({
        el: '#div',
        data: {
            i18n: vars
        }
    });
    try {
        //初始化空间设备树
        var spotTree = null;
        initSpotTree();
    } catch (error) {
        simpleDialog.showBox({
            boxType: 'error', //取值范围为：['ok', 'warn', 'confirm', 'error']
            time: 2000,
            text: vars.czsb
        });
        throw error;
    }
    //初始化空间设备树
    function initSpotTree() {
        var setting = {
            async: {
                enable: true,
                url: ctx + '/api/v2/cmdb/resources/relations',
                type: "GET",
                dataFilter: asyncDataFilter,
                autoParam: ["resource_id=resource_id"],
                otherParam: {
                    attribute_name: "ci_type",
                    attribute_value: "2,5,7",
                    relation_code: "5",
                    output_format: "list"
                }
            },
            view: {
                selectedMulti: true
            },
            check: {
                enable: true,
                chkStyle: "checkbox",
                radioType: "all"
            },
            data: {
                simpleData: {
                    enable: true,
                    idKey: "resource_id",
                    pIdKey: "parent_id"
                }
            },
            key: {
                check: "checked",
                chkboxType: {"Y": "ps", "N": "ps"}
            },
            callback: {
                onCheck: function (event, treeId, treeNode) {
                    if (treeNode.checked) {
                        var pTreeNode = [].concat(treeNode);
                        asyncNodes(pTreeNode);
                    }
                },
                onAsyncSuccess: function (event, treeId, treeNode, msg) {
                    if (treeNode.checked) {
                        asyncNodes(treeNode.children);
                    }
                }
            }
        };
        var spotTreeParams = {
            "output": [],
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": "link_root"
                }]
            }, {
                "terms": [{
                    "field": "parent_id",
                    "operator": "eq",
                    "value": "link_root"
                }]
            }],
            "sorts": []
        };
        $.ajax({
            url: ctx + "/api/v2/cmdb/resources/items",
            type: "POST",
            contentType: "*/*;charset=UTF-8",
            processData: false,
            async: false,
            data: JSON.stringify(spotTreeParams),
            success: function (json) {
                var data = [];
                if (json && json.error_code != "00") {
                    if (json.error_msg) {
                        SimpleDialog.showBox({
                            boxType: 'error',
                            time: 2000,
                            text: json.error_msg
                        });
                    }
                    return;
                }
                if (json && json.data && json.data.resources) {
                    json = json.data.resources;
                    var sortArray = [];
                    for (var i = 0; i < json.length; i++) {
                        sortArray.push(json[i].attributes);
                    }
                    if ((typeof sortNodes) == 'function') {
                        sortArray = sortNodes(sortArray);
                    }
                    var idList = [];
                    for (var i = 0, n = 0; i < sortArray.length; i++) {
                        var node = sortArray[i];
                        if (!node.parent_id) {
                            node.open = true;
                            node.isParent = true;
                            node.icon = "../../images/treeicon/proj.png";
                        } else {
                            node.isParent = true;
                            if (node.updated == 2 || node.subsystem_type == 0) {
                                node.icon = "../../images/treeicon/2.png";
                            } else {
                                node.icon = "../../images/treeicon/opc-refresh3.png";
                            }
                            if (node.ci_type == '7') {
                                if (node.subsystem_type != 0 || node.resource_id == resid) {
                                    continue;
                                }
                                if (node.is_collect == '0') {
                                    //node.chkDisabled = true;
                                }
                                node.isParent = false;
                                getAllTransfers();
                                var transfer = getValueByKey(node.transfer, "transfer");
                                if (transfer && transfers[transfer]) {
                                    var newNode = {};
                                    if (idList.indexOf(transfer) == -1) {
                                        newNode.isParent = true;
                                        newNode.name = transfers[transfer].title;
                                        newNode.title = newNode.name;
                                        newNode.resource_id = transfer;
                                        newNode.parent_id = "link_root";
                                        data.push(newNode);
                                        idList.push(transfer);
                                    }
                                    if (transfers[transfer].group && transfers[transfer].group != "") {
                                        var transferGroup = transfers[transfer].group.split(",");
                                        var transferGroupValue = "";
                                        var transferGroupName = "";
                                        var transferGroupLength = transferGroup.length;
                                        for (var k = 0; k < transferGroupLength; k++) {
                                            var transferValue = getValueByKey(node.transfer, transferGroup[k]);
                                            var transferName = transferValue;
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
                                        }
                                        else {
                                            if (idList.indexOf(transferGroupValue) == -1) {
                                                var subNode = {};
                                                subNode.isParent = true;
                                                subNode.name = transferGroupName;
                                                subNode.title = transferGroupName;
                                                subNode.resource_id = transferGroupValue;
                                                subNode.parent_id = transfer;
                                                node.parent_id = transferGroupValue;
                                                data.push(subNode);
                                                idList.push(transferGroupValue);
                                            }
                                            else {
                                                node.parent_id = transferGroupValue;
                                            }
                                        }
                                    }
                                    else {
                                        node.parent_id = transfer;
                                    }
                                }
                            }
                        }
                        node.title = getNodeName(node);
                        node.name = getNodeLimitName(node);
                        data.push(node);
                    }
                    spotTree = $.fn.zTree.init($("#spotTree"), setting, data);
                    var rootNode = spotTree.getNodeByParam("resource_id", "link_root");
                    //默认打开根节点
                    spotTree.expandNode(rootNode, true)
                }
            },
            error: function (data) {
                throw new Error(vars.czsb);
            }
        });
        //空间设备树过滤。
        function asyncDataFilter(treeId, parentNode, childNodes) {
            var nodes = [];
            childNodes = sortNodes(childNodes);
            if (childNodes) {
                for (var i = 0; i < childNodes.length; i++) {
                    var node = childNodes[i];
                    var type = node.ci_type;
                    var group = node.space_type;
                    var id = node.resource_id;
                    //space_type大于6的空间不展示
                    if (type == 5 && group > 6) {
                        continue;
                    }
                    if (type == '7') {
                        if (node.subsystem_type != 0 || id == resid) {
                            continue;
                        }
                        if (node.is_collect == '0') {
                            //node.chkDisabled = true;
                        }
                    }
                    if (type == 5) {
                        var img = type + "_" + group;
                        node.icon = "../../images/treeicon/" + img + ".png";
                        node.name = getNodeName(node);
                        node.isParent = true;
                    } else if (type == 2) {
                        node.icon = "../../images/treeicon/" + type + ".png";
                        node.isParent = true;
                        node.name = getNodeName(node);
                    }
                    nodes.push(node);
                }
            }
            return nodes;
        }
    }

    $("#btn").click(function () {
        var resid_checked = spotTree.getCheckedNodes();
        residArr = [];
        for (var i in resid_checked) {
            if (resid_checked[i].ci_type == 7) {
                residArr.push(resid_checked[i].resource_id);
            }
        }
        if (residArr.length == 0) {
            simpleDialog.showBox({
                boxType: 'warn', //取值范围为：['ok', 'warn', 'confirm', 'error']
                time: 2000,
                text: vars.qxzsb
            });
        } else {
            if (!$("input[name='selectItem']").is(':checked')) {
                simpleDialog.showBox({
                    boxType: 'warn',
                    time: 2000,
                    text: vars.items
                });
                return;
            } else {
                termsArray = [];
                for (var p = 0; p < residArr.length; p++) {
                    var terms = {};
                    terms.terms = [];
                    var object = {};
                    object.field = "resource_id";
                    object.operator = "eq";
                    object.value = residArr[p];
                    terms.terms.push(object);
                    termsArray.push(terms);
                }
                var data = {
                    "output": [],
                    "where": [{
                        "terms": [{
                            "field": "resource_id",
                            "operator": "eq",
                            "value": resid
                        }]
                    }]
                };
                data.where = data.where.concat(termsArray);
                progressbar = new Progressbar({
                    success: vars.yycg,
                    failed: vars.applyFailed,
                    text: vars.applying
                });
                progressbar.loading(0, 10);
                $.ajax({
                    url: "/api/v2/cmdb/resources/items",
                    type: "post",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(data),
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == '00') {
                            if (data.data && data.data.resources) {
                                for (var s = 0; s < data.data.resources.length; s++) {
                                    if (resid == data.data.resources[s].attributes.resource_id) {
                                        linkPage = data.data.resources[s].attributes;
                                    } else {
                                        selectLink[data.data.resources[s].attributes.resource_id] = data.data.resources[s].attributes;
                                    }
                                }
                            }
                        }
                    },
                    error: function (data) {
                        console.error(data);
                    }
                });
            }
            $("#btn").text(vars.yyz);
            $("#btn").attr("disabled", "true").css({"background-color": "grey"});
            setTimeout(function () {
                applyEquip(residArr);
            }, 1000)
        }
    });
    /**
     * 解决子节点未加载时选择父节点对应子节点不被选中问题
     */
    function asyncNodes(nodes) {
        var zTree = $.fn.zTree.getZTreeObj("spotTree");
        for (var i = 0, l = nodes.length; i < l; i++) {
            zTree.checkNode(nodes[i], true, true);
            if (nodes[i].isParent && !nodes[i].zAsync) {
                zTree.reAsyncChildNodes(nodes[i], "refresh", true);
            }
        }
    }

    /*应用到其他设备*/
    function applyEquip(arr) {
        var result = [];
        //关联组态模板
        for (var i = 0; i < residArr.length; i++) {
            var link_attribute = {};
            link_attribute.resource_id = residArr[i];
            var event_rules = linkPage.event_rules;
            var linkRules = [];
            if (selectLink[residArr[i]]) {
                linkRules = selectLink[residArr[i]].event_rules;
            }
            if ($("#s_interval").is(':checked')) {
                link_attribute.limit_interval = linkPage.limit_interval;
            }
            if ($("#s_number").is(':checked')) {
                if (selectLink[residArr[i]]) {
                    linkRules = getNewEventRules('times', linkRules, event_rules);
                    link_attribute.event_rules = linkRules;
                }
            }
            if ($("#s_name").is(':checked')) {
                if (selectLink[residArr[i]]) {
                    linkRules = getNewEventRules('content', linkRules, event_rules);
                    link_attribute.event_rules = linkRules;
                }
            }
            if ($("#s_level").is(':checked')) {
                if (selectLink[residArr[i]]) {
                    linkRules = getNewEventRules('level', linkRules, event_rules);
                    link_attribute.event_rules = linkRules;
                }
            }
            var resource = {
                "resource_id": residArr[i],
                "attributes": link_attribute
            };
            if (result.length > 0) {
                result[0].push(resource);
            } else {
                var array = [];
                array.push(resource);
                result.push(array);
            }
        }
        var flag = 0;
        // 保存当前数组长度
        var totalCount = result[0].length;
        progressbar.loading(0, totalCount);
        startRequestApplyEquip();
        function startRequestApplyEquip() {
            if (result.length > 0) {
                var data = {
                    resources: result[0],
                    relations: [],
                    resource_count: result[0].length,
                    relation_count: 0
                }
                $.ajax({
                    url: ctx + "/api/v2/cmdb/resources",
                    type: "PUT",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(data),
                    async: false,
                    processData: false,
                    success: function (data) {
                        if (data.error_code == "00") {
                            flag = flag + result[0].length;
                            if (flag == totalCount) {
                                // 进度条完成
                                progressbar.finished();
                                setTimeout(function () {
                                    $("#btn").text(vars.yy);
                                    $("#btn").removeAttr("disabled").css({"background-color": "#4EA6ED"});
                                    parent.removeAlertDialog();
                                    simpleDialog.showBox({
                                        boxType: 'ok', //取值范围为：['ok', 'warn', 'confirm', 'error']
                                        time: 2000,
                                        text: vars.yycg
                                    });
                                }, 2500)
                            }
                        }
                    },
                    error: function (msg) {
                        $("#btn").text(vars.yy);
                        $("#btn").removeAttr("disabled").css({"background-color": "#4EA6ED"});
                        progressbar.failed();
                    }
                });
            } else {
                $("#btn").text(vars.yy);
                $("#btn").removeAttr("disabled").css({"background-color": "#4EA6ED"});
                progressbar.finished();
            }
        }
    }

    function getNewEventRules(key, preEventRules, eventRules) {
        if (preEventRules && eventRules) {
            var preArray = preEventRules[0].split(';');
            var rulesArray = eventRules[0].split(';');
            for (var i = 0; i < rulesArray.length; i++) {
                if (rulesArray[i].indexOf(key) > -1) {
                    for (var p = 0; p < preArray.length; p++) {
                        if (preArray[p].indexOf(key) > -1) {
                            preArray[p] = rulesArray[i];
                            break;
                        }
                    }
                }
            }
            var array = [];
            array.push(preArray.join(';'));
            return array;
        } else {
            return preEventRules;
        }
    }

    function getValueByKey(kv, key) {
        var reValue = "";
        var tmp = kv.split(";");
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
        return reValue;
    }

    /**
     * 获取 config_sys_com.json 文件
     */
    function getConfigSysCom() {
        $.ajax({
            url: ctx + "/device_template/config_sys_com.json",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (data) {
                if (data) {
                    config_sys_com = data;
                }
            }
        });
    }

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
            url: ctx + "/device_template/config_ui.json",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (data) {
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
})
;

