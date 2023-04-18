define([
    'jquery',
    'zTree',
    'i18n!page/engineering/nls/vars',
    'js/ht/util/xeditor.Const',
    // 'css!js/ht/css/xeditor.css',
    'alert_dialog',
    'simple_dialog',
    '/api/v2/system/info/env.js',
    'zTree-hide',
    'ajax_service'
], function ($, zTree, i18n, _, AlertDialog, SimpleDialog, env, zTreeHide, ajaxService) {
    var GET_CHILD_URL = "/api/v3/project/device/children?resource_id=";
    var GET_DEVICE_URL = "/api/v3/project/device/list"; //
    var CONTROL_STATUS_URL = "/api/v3/project/device/status/control"; // 启动/停止采集
    var GET_DEVICE_INFO_URL = "/api/v3/project/device/info?resource_id="; // 获取设备信息

    function LinkTree(element, options) {
        var _self = this;
        this.linktreeId = "xb_linktree";
        this.options = $.extend({}, options);
        this.treeObj = null;
        this.cmdbNodes = [];
        this.currentNode = null;

        function editLink(treeNode) {
            _self.currentNode = treeNode;
            var url = "";
            var toUrl = function () {
                $("#common_iframe").show();
                $("#ht_iframe").hide();
                _self.options.openWindow(url);
                _self.treeObj.selectNode(treeNode);
            };
            switch (true) {
                case treeNode.resource_id == "project_root":
                    // 根节点或者设备
                    url = "../link_edit_child_AU/link_edit_child.html?resource_id=" + treeNode.resource_id;
                    checkLeaveSafety(toUrl);
                    break;
                case treeNode.config_id && (treeNode.resource_id == treeNode.config_id):
                    // 特殊的服务节点（前端自己生成的）
                    url = '../link_root_service/peoject_root_service.html?config_id=' + treeNode.config_id;
                    checkLeaveSafety(toUrl);
                    break;
                case (treeNode.ci_type == xe.Const.CITYPE_SPACE && treeNode.resource_id.indexOf("0") != 0):
                    // 子系统空间
                    url = "../link_edit_AU/link_edit.html?isEdit=true&resource_id=" + treeNode.resource_id;
                    checkLeaveSafety(toUrl);
                    break;
                case treeNode.hasOwnProperty("ci_type") && treeNode.ci_type != '3' && treeNode.ci_type != '6' && treeNode.ci_type != xe.Const.CITYPE_SPACE:
                    // 非空间、测点、页面、分组节点
                    url = "../link_edit_AU/link_edit.html?isEdit=true&resource_id=" + treeNode.resource_id+"&hasDelete=true&is_collect=" + treeNode.is_collect;
                    checkLeaveSafety(toUrl);
                    break;
            }
            return false;
        }

        this.beforeEditName = function (treeId, treeNode) {
            return editLink(treeNode);
        };
        this.nodeClick = function (event, treeId, treeNode) {
            return editLink(treeNode);
        };
        this.addCallback = function (data) {
            var resource_id = data.resource_id;
            data.title = data.name;
            //新建的连接加入到刷新队列
            if (data) {
                _self.addAsyncGetCMDB(data);
                setTimeout(function () {
                    _self.executeGetCMDB();
                }, 5000);
            }
            var node = _self.treeObj.getNodeByParam("resource_id", resource_id);
            if (node) {
                var flag = false;
                if (data.hasOwnProperty("transfer")) {
                    flag = true;
                    if (getValueByKey(node.transfer, "transfer") === getValueByKey(data.transfer, "transfer")) {
                        getAllTransfers();
                        var transfer = getValueByKey(data.transfer, "transfer");
                        flag = false;
                        if (transfers[transfer] && transfers[transfer].group && transfers[transfer].group !== "") {
                            var transferGroup = transfers[transfer].group.split(",");
                            var transferGroupLength = transferGroup.length;
                            for (var k = 0; k < transferGroupLength; k++) {
                                if (getValueByKey(node.transfer, transferGroup[k]) !== getValueByKey(data.transfer, transferGroup[k])) {
                                    flag = true;
                                    break;
                                }
                            }
                        }
                    }
                }
                if (flag) {
                    _self.treeObj.removeNode(node);
                    _self.addBoard(data);
                }
                else {
                    for (var prop in data) {
                        node[prop] = data[prop];
                    }
                    node.title = getNodeName(node);
                    node.name = getNodeLimitName(node);
                    _self.treeObj.updateNode(node);
                }
                //dialog.floatTips("修改成功");
                SimpleDialog.showBox({
                    boxType: 'ok',
                    time: 2000,
                    text: i18n.xgcg
                });
            } else {
                _self.addBoard(data);
                //dialog.floatTips("创建成功");
                SimpleDialog.showBox({
                    boxType: 'ok',
                    time: 2000,
                    text: i18n.cjcg
                });
            }
        };

        //连接树节点操作项悬浮触发生成。
        this.addHover = function (treeId, treeNode) {
            if ((treeNode.level === 0 || treeNode.level === 1 || treeNode.level === 2) && treeNode.ci_type !== '2') {
                var tid = treeNode.tId;
                var spanObj = $("#" + tid + "_span");
                if ($("#stop_collect").length > 0) {
                    return;
                }
                /*
                 目前彩虹GU和AU连接树不需要创建连接的方式，先隐藏
                 */
                if (!(env.PLATFORM == 'embedded' || env.PRODUCT == 'au')) {
                    var spanBtnStr = "<span class='button add project_root'   id='addLinkBtn_" + tid + "' onfocus='this.blur();' ></span>";
                    spanObj.after(spanBtnStr);
                    var btn = $("span.project_root");
                    btn.attr("title", i18n.cjlj);
                    var addLinkbtn = $("#addLinkBtn_" + tid);
                    addLinkbtn.on("click", function (e) {
                        e.stopPropagation();
                        e.preventDefault();
                        var url = '/page/link_root_service/link_root_service.html?';
                        _self.options.openWindow(url);
                        // _self.currentTid = treeNode.tId;
                        // _self.currentNode = treeNode;
                        // $("#linkMenu ul li").hide();
                        // $("#add_link_opc").show();
                        // $("#linkMenu").show().css({
                        //     "top": event.clientY - 5 + "px",
                        //     "left": event.clientX + 15 + "px",
                        //     "visibility": "visible"
                        // });
                        // $("body").bind("mousedown", onBodyMouseDown1);
                        // return false;
                    });
                }
                var spanBtnStr = "<span class='button add'   id='start_collect' onfocus='this.blur();' ></span>";
                //spanObj = $("#addLinkBtn_" + tid);
                spanObj.after(spanBtnStr);
                var btn = $("#start_collect");
                btn.attr("title", i18n.qbqdcj);
                btn.css("background", "url('../../images/treeicon/link_start.png') no-repeat");
                spanBtnStr = "<span class='button add'   id='stop_collect' onfocus='this.blur();' ></span>";
                spanObj = $("#start_collect");
                spanObj.after(spanBtnStr);
                btn = $("#stop_collect");
                btn.attr("title", i18n.qbtzcj);
                btn.css("background", "url('../../images/treeicon/link_stop.png') no-repeat");
                initAllEvent(_self);
            }
            if (treeNode.is_subsystem == 1 && treeNode.ci_type == "7") {
                if ($("#refreshBtn_" + treeNode.tId).length > 0) return;
                var linkTid = treeNode.tId;
                var refreshspanObj = $("#" + linkTid + "_span");
                var refreshbtnHtml = "<span id='refreshBtn_" + linkTid + "' style='background: url(../../../images/treeicon/treerefresh-normal-press.png) 0 0 no-repeat;' onfocus='this.blur();' ></span>";
                refreshspanObj.after(refreshbtnHtml);
                var refreshBtn = $("#refreshBtn_" + linkTid);
                refreshBtn.css("display", "inline-block");
                refreshBtn.css("width", "18px");
                refreshBtn.css("height", "18px");
                refreshBtn.css("vertical-align", "top");
                refreshBtn.attr("title", i18n.refreshLink);
                //注册btn事件
                if (refreshBtn) {
                    refreshBtn.bind("click", function (event) {
                        event.preventDefault();
                        event.stopPropagation();
                        AlertDialog.confirmBox({
                            title: i18n.warning,
                            detail: i18n.confirmRefresh,
                            confirm: i18n.confirmBtn,
                            cancel: i18n.cancel,
                            confirmFn: function () {
                                $.ajax({
                                    url: "/api/v2/cmdb/resources/refresh",
                                    type: "POST",
                                    contentType: "*/*;charset=UTF-8",
                                    processData: false,
                                    data: JSON.stringify({
                                        resource_id: treeNode.resource_id
                                    }),
                                    success: function (data) {
                                        SimpleDialog.showBox({
                                            boxType: 'ok',
                                            time: 2000,
                                            text: i18n.ysxlj
                                        });
                                    },
                                    error: function (data) {
                                        SimpleDialog.showBox({
                                            boxType: 'error',
                                            time: 2000,
                                            text: i18n.sxsb
                                        });
                                    }
                                });
                            },
                            cancelFn: function () {

                            }
                        });
                    })
                }
            }
        };
        //板卡连接创建一个采集按钮项
        this.addHoverDom = function (treeId, treeNode) {
            if (treeNode.ci_type == "2" && treeNode.resource_id.indexOf("0_") == 0) {
                var tid = treeNode.tId;
                var spanObj = $("#" + tid + "_span");
                if ($("#addBtn_" + treeNode.tId).length > 0) {
                    return;
                }
                var spanBtnStr = "<span class='button add' id='addBtn_" + tid + "' onfocus='this.blur();' ></span>";
                spanObj.after(spanBtnStr);
                var btn = $("#addBtn_" + tid);
                if (treeNode.is_collect == 1) {
                    btn.attr("title", i18n.tzcj);
                    btn.css("background", "url('../../images/treeicon/link_stop.png') no-repeat");
                }
                else {
                    btn.attr("title", i18n.qdcj);
                    btn.css("background", "url('../../images/treeicon/link_start.png') no-repeat");
                }
                btn.on("click", function (e) {
                    if (treeNode.is_collect == 0) {
                        if (!isLinkReady(treeNode.resource_id)) {
                            dialog.floatTips(i18n.cannotstart);
                        }
                        else {
                            if(changeLinkArrayCollect([treeNode.resource_id], 1)){
                                treeNode.is_collect = 1;
                                btn.attr("title", i18n.tzcj);
                                btn.css("background", "url('../../images/treeicon/link_stop.png') no-repeat");
                                dialog.floatTips(i18n.cgqdcj);
                                var selectNode = _self.treeObj.getSelectedNodes();
                                if (selectNode && (treeNode.resource_id == selectNode[0].resource_id)) {
                                    var url = $($("#common_iframe").contents().find('iframe')[0]).attr('src');
                                    url =  setUrl(url, "is_collect", 1, true);
                                    $($("#common_iframe").contents().find('iframe')[0]).attr('src', url);
                                }
                            }else{
                                dialog.floatTips(i18n.startFail);
                            }
                        }
                    }
                    else {
                        if(changeLinkArrayCollect([treeNode.resource_id], 0)){
                            treeNode.is_collect = 0;
                            btn.attr("title", i18n.qdcj);
                            btn.css("background", "url('../../images/treeicon/link_start.png') no-repeat");
                            dialog.floatTips(i18n.cgtzcj);
                            var selectNode = _self.treeObj.getSelectedNodes();
                            if (selectNode && (treeNode.resource_id == selectNode[0].resource_id)) {
                                var url = $($("#common_iframe").contents().find('iframe')[0]).attr('src');
                                getValueByKey(url, 'is_collect');
                                url =  setUrl(url, "is_collect", 0, true);
                                $($("#common_iframe").contents().find('iframe')[0]).attr('src', url);
                            }
                        }else{
                            dialog.floatTips(i18n.stopFail);
                        }
                       
                    }
                    $("body").bind("mousedown", onBodyMouseDown1);
                    return false;
                });
            }
        };

        this.beforeRemove = function (treeId, treeNode) {
            if (!treeNode.resource_id) {
                return;
            }
            function confirmDelete() {
                AlertDialog.confirmBox({
                    title: i18n.scqr,
                    detail: i18n.deleteLinkConfrim,
                    confirm: i18n.confirmBtn,
                    cancel: i18n.qx,
                    confirmFn: function () {
                        $.ajax({
                            url: "/api/v2/cmdb/resources/link_delete",
                            type: "POST",
                            contentType: "*/*;charset=UTF-8",
                            processData: false,
                            data: JSON.stringify({
                                resource_id: treeNode.resource_id
                            }),
                            success: function (data) {
                                if (data && data.error_code == "00") {
                                    var treeObj = window.vm.$refs.spacetree.treeObj;
                                    if (treeNode.hasOwnProperty("children") && treeNode.ci_type == "2") {
                                        for (var children = 0; children < treeNode.children.length; children++) {  //对au连接树中设备进行遍历删除
                                            var node = treeObj.getNodeByParam("resource_id", treeNode.children[children].resource_id);
                                            treeObj.removeNode(node);
                                        }
                                    } else {
                                        var node = treeObj.getNodeByParam("resource_id", treeNode.resource_id);
                                        treeObj.removeNode(node);
                                    }
                                    _self.treeObj.removeNode(treeNode);
                                    //需要添加回调函数
                                    //dialog.floatTips("删除成功");
                                    SimpleDialog.showBox({
                                        boxType: 'ok',
                                        time: 2000,
                                        text: i18n.sccg
                                    });
                                } else {
                                    if (data.error_msg) {
                                        SimpleDialog.showBox({
                                            boxType: 'error',
                                            time: 2000,
                                            text: data.error_msg
                                        });
                                    } else {
                                        //dialog.floatTips("删除失败");
                                        SimpleDialog.showBox({
                                            boxType: 'error',
                                            time: 2000,
                                            text: i18n.scsb
                                        });
                                    }
                                }
                            },
                            error: function (data) {
                                SimpleDialog.showBox({
                                    boxType: 'error',
                                    time: 2000,
                                    text: i18n.scsb
                                });
                            }
                        });
                    }
                });
            }

            switch (true) {
                case (treeNode.ci_type == xe.Const.CITYPE_OPC && treeNode.resource_id.indexOf('_') < 0):
                    AlertDialog.confirmBox({
                        title: i18n.scqr,
                        detail: i18n.deleteLinkDetail,
                        confirm: i18n.confirmBtn,
                        cancel: i18n.qx,
                        confirmFn: function () {
                            setTimeout(function () {
                                confirmDelete();
                            }, 300);
                        }
                    });
                    break;
                case treeNode.resource_id == treeNode.config_id && treeNode.children && treeNode.children.length > 0:
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: i18n.hyzfw
                    });
                    break;
                case treeNode.resource_id == treeNode.config_id && (!treeNode.children || treeNode.children.length <= 0):
                    // 南向新增服务节点只有一个config_id信息，其余信息都是前端加的更config_id一样（name，title属性都跟config_id
                    // 一样）
                    AlertDialog.confirmBox({
                        title: i18n.scqr,
                        detail: i18n.deleteXbrokerServiceDetail,
                        confirm: i18n.confirmBtn,
                        cancel: i18n.qx,
                        confirmFn: function () {
                            deleteXbrokerConfig("xbroker/xsouth", treeNode.config_id).then(function (data) {
                                var treeObj = window.vm.$refs.spacetree.treeObj
                                if (treeNode.hasOwnProperty("children")) {
                                    for (var children = 0; children < treeNode.children.length; children++) {  //对au连接树中设备进行遍历删除
                                        var node = treeObj.getNodeByParam("resource_id", treeNode.children[children].resource_id);
                                        treeObj.removeNode(node);
                                    }
                                } else {
                                    var node = treeObj.getNodeByParam("resource_id", treeNode.resource_id);
                                    treeObj.removeNode(node);
                                }
                                _self.treeObj.removeNode(treeNode);
                                SimpleDialog.showBox({
                                    boxType: 'ok',
                                    time: 2000,
                                    text: i18n.sccg
                                });
                            });
                        }
                    });
                    break;
            }
            return false;
        };

        this.beforeAsync = function (treeId, treeNode){
          if(treeNode.resource_id == "project_root"){
              return false;
          }
        };

        this.removeHover = function (treeId, treeNode) {
            $("span.project_root").remove();
            $("#start_collect").remove();
            $("#stop_collect").remove();
            $("#refreshBtn_" + treeNode.tId).remove();
        };

        this.asyncEditDataFilter = function (treeId, parentNode, childNodes) {
            childNodes = childNodes.data;
            if (childNodes && childNodes.length > 0) {
                var nodes = [];
                //测点重新排序
                if ((typeof sortNodes) == 'function') {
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
                    if (type == xe.Const.CITYPE_SPOT) {
                        continue;
                    } else if (type == xe.Const.CITYPE_DEVICE) {
                        node.isParent = true;
                    } else if (type == xe.Const.CITYPE_SPACE) {
                        node.isParent = true;
                    }
                    setLinkTreeNodeIcon(node);
                    if (type == xe.Const.CITYPE_OPC) {
                        node.isParent = true;
                        node.icon = "../../images/treeicon/2.png";
                        // if (!node.parentId) {
                        //     //node.open = true;
                        //     node.isParent = true;
                        //     node.icon = "../../images/treeicon/proj.png";
                        // } else {
                        //     node.isParent = true;
                        //     if (node.updated == xe.Const.LINK_UPDATED || node.subsystem_type == 0) {
                        //         node.icon = "../../images/treeicon/opc.png";
                        //     } else {
                        //         node.icon = "../../images/treeicon/opc-refresh3.png";
                        //         //_self.addAsyncGetCMDB(node);
                        //     }
                        // }
                        setTimeout(function () {
                            _self.executeGetCMDB();
                        }, 5000);
                    }
                    node.icon = addNodeIcon(node);
                    nodes.push(node);
                }
                childNodes = nodes;
            } else {
                parentNode.open = false;
                parentNode.zAsync = false;
                _self.treeObj.updateNode(parentNode);
                setTimeout(function () {
                    _self.treeObj.expandNode(parentNode, false);
                }, 500);
            }
            return childNodes;
        };

        this.showRemoveBtn = function (treeId, treeNode) {
            if (treeNode.hasOwnProperty("subsystem_type") && treeNode.subsystem_type == 0) {
                return false;
            }
            var type = treeNode.ci_type;
            var resource_id = treeNode.resource_id;
            if (type == xe.Const.CITYPE_DEVICE) {
                return false;
            }
            return (type == xe.Const.CITYPE_OPC && resource_id.indexOf('_') < 0) || resource_id == treeNode.config_id;// 虚拟的南向服务节点只有一个config_id属性，其余属性都跟它一样
        };

        this.showRenameBtn = function (treeId, treeNode) {
            return treeNode.ci_type == xe.Const.CITYPE_DEVICE || treeNode.ci_type == xe.Const.CITYPE_OPC;
        };

        this.setting = {
            view: {
                //增加自定义固定按钮
                // addDiyDom: _self.addHoverDom,
                // addHoverDom: _self.addHover,
                selectedMulti: false,
                nameIsHTML: true,
                dblClickExpand: false,
                // removeHoverDom: _self.removeHover,
                showTitle: true
            },
            edit: {
                enable: true,
                drag: {
                    isCopy: false,
                    isMove: false
                },
                renameTitle: i18n.bj,
                removeTitle: i18n.sc,
                editNameSelectAll: true,
                //showRenameBtn: _self.showRenameBtn,
                showRenameBtn: false,
                showRemoveBtn: _self.showRemoveBtn
            },
            check: {
                enable: true
            },
            callback: {
                beforeEditName: _self.beforeEditName,
                onClick: _self.nodeClick,
                beforeRemove: _self.beforeRemove,
                beforeAsync: _self.beforeAsync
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
                url: ctx + GET_CHILD_URL,
                dataFilter: _self.asyncEditDataFilter,
                autoParam: ["resource_id=resource_id"],
            }
        };
    }

    LinkTree.prototype.createLinkTree = function (data) {
        this.treeObj = $.fn.zTree.init($("#link_tree"), this.setting, data);
        return this.treeObj;
    };

    LinkTree.prototype.refreshLinkTree = function () {
        var _self = this;
       return _self.init();
    };
    /**
     * 添加连接的回调
     * @param data
     */
    LinkTree.prototype.addBoardCallback = function (data) {
        if (data && typeof data === 'object' && typeof data.length === 'number' && typeof data.splice === 'function' && !(data.propertyIsEnumerable('length'))) {
            if (data.length == 0) {
                return;
            }
            for (var i in data) {
                this.addBoard(data[i]);
            }
            /*
             *当一次性创建多个设备连接的时候，重新初始化连接树。
             * 此方法待改进
             * 面临如下问题：
             * 1。初始化连接树的开销。
             * 2。接口返回延迟是否会造出影响。
             * 曾经尝试的做法：
             * 创建新连接的时候刷新父节点，经尝试行不通。
             */
            if (data.length >= 2) {
                var _self = this;
                setTimeout(function () {
                    _self.init();
                }, 4000);
            }
        } else {
            this.addBoard(data);
        }

        SimpleDialog.showBox({
            boxType: 'ok',
            time: 2000,
            text: i18n.cjcg
        });
    };
    /**
     * 添加连接
     */
    LinkTree.prototype.addBoard = function (node) {
        var _self = this;
        var clickNode = _self.treeObj.getNodeByParam("resource_id", "project_root");
        node.isParent = true;

        node.open = true;
        node.parent_id = "project_root";

        node.icon = "../../images/treeicon/2.png";
        node.title = getNodeName(node);
        node.name = getNodeLimitName(node);
        getAllTransfers();
        var transfer = getValueByKey(node.transfer, "transfer");
        if (transfer && transfers[transfer]) {
            var newNode = {};
            var transferNode = _self.treeObj.getNodeByParam("resource_id", transfer);
            if (!transferNode) {
                newNode.isParent = true;
                newNode.open = true;
                newNode.title = transfers[transfer].title;
                newNode.name = transfers[transfer].title;
                newNode.resource_id = transfer;
                newNode.parent_id = "project_root";
                _self.treeObj.addNodes(clickNode, newNode);

                setTimeout(function () {
                    var doubleNode;
                    var linkNodes = _self.treeObj.transformToArray(_self.treeObj.getNodes());
                    for (var i = 0; i < linkNodes.length; i++) {
                        if (linkNodes[i].resource_id == node.resource_id) {
                            doubleNode = linkNodes[i];
                            break;
                        }
                    }
                    _self.treeObj.removeNode(doubleNode);
                }, 500);

            }

            setTimeout(function () {
                var childrenNodes = _self.treeObj.transformToArray(_self.treeObj.getNodes());
                for (var i = 0; i < childrenNodes.length; i++) {
                    if (childrenNodes[i].resource_id == transfer) {
                        transferNode = childrenNodes[i];
                        break;
                    }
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
                        _self.treeObj.addNodes(transferNode, node);
                    }
                    else {
                        var transferGroupNode = _self.treeObj.getNodeByParam("resource_id", transferGroupValue);
                        if (!transferGroupNode) {
                            var subNode = {};
                            subNode.isParent = true;
                            subNode.open = true;
                            subNode.title = transferGroupName;
                            subNode.name = transferGroupName;
                            subNode.resource_id = transferGroupValue;
                            subNode.parent_id = transfer;
                            node.parent_id = transferGroupValue;
                            _self.treeObj.addNodes(transferNode, subNode);

                            setTimeout(function () {
                                var childrenNodes = _self.treeObj.transformToArray(_self.treeObj.getNodes());
                                for (var i = 0; i < childrenNodes.length; i++) {
                                    if (childrenNodes[i].resource_id == transferGroupValue) {
                                        transferGroupNode = childrenNodes[i];
                                        break;
                                    }
                                }
                                _self.treeObj.addNodes(transferGroupNode, node);
                                setTimeout(function () {
                                    node.open = true;
                                    _self.treeObj.updateNode(node);
                                }, 700);
                            }, 1000);
                        }
                        else {
                            node.parent_id = transferGroupValue;
                            _self.treeObj.addNodes(transferGroupNode, node);
                        }
                    }
                }
                else {
                    node.parent_id = transfer;
                    _self.treeObj.addNodes(transferNode, node);
                }
            }, 1000);

        }
        else {
            _self.treeObj.addNodes(clickNode, node);
        }
    };
    /**
     * 删除连接的回调
     */
    LinkTree.prototype.removeBoardCallback = function (resid) {
        var node = this.treeObj.getNodeByParam("resource_id", resid);
        if (node) {
            this.treeObj.removeNode(node);
        }
    };

    LinkTree.prototype.addAsyncGetCMDB = function (node) {
        this.cmdbNodes.push(node);
    };

    LinkTree.prototype.executeGetCMDB = function () {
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
                url: ctx + GET_DEVICE_INFO_URL + arrayId[0],
                type: "get",
                contentType: "*/*;charset=UTF-8",
                processData: false,
                success: function (data) {
                    if (data && data.error_code != "00") {
                        if (data.error_msg) {
                            dialog.floatTips(data.error_msg);
                        }
                        return;
                    }
                    if (data && data.data) {
                        data = data.data;
                        var len = data && data.length;
                        for (var i = len - 1; i >= 0; i--) {
                            var d = data[i].attributes;
                            // updated = d.updated;
                            var node = _self.treeObj.getNodeByParam("resource_id", d.resource_id);
                            if (node) {
                                //最新的设计中updated为2表示刷新完成
                                if (node.resource_id == xe.Const.LINK_UPDATED || node.subsystem_type == 0) {
                                    node.icon = "../../images/treeicon/2.png";
                                } else {
                                    node.icon = "../../images/treeicon/opc-refresh3.png";
                                    _self.cmdbNodes.push(node);
                                }
                                _self.treeObj.updateNode(node);
                            }
                        }
                    }
                    setTimeout(function () {
                        _self.executeGetCMDB();
                    }, 5000);
                }, error: function () {
                    setTimeout(function () {
                        _self.executeGetCMDB();
                    }, 5000);
                }
            });
        }

    };

    LinkTree.prototype.init = function (resolve, reject) {
        var _self = this;
        var htmlString = "<div ><i class='fa fa-spinner loading-icon'></i><div>" ;
        $("#link_tree").remove(); // 移除树
        $("#linkTree").remove();
        $("#" + _self.linktreeId).append(htmlString);

        var getLinkRootItems = function () {
            $.ajax({
                url: ctx + GET_DEVICE_URL,
                type: 'GET',// 需要同步返回,所以这里不用异步
                async: false,
                processData: false,
                contentType: "*/*;charset=UTF-8",
                success: function (json) {
                    if (json && json.error_code != "00") {
                        if (json.error_msg) {
                            //dialog.floatTips(json.error_msg);
                            SimpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: json.error_msg
                            });
                        }
                        return;
                    }
                    var data = [{
                        ci_type: "0",
                        icon: "../../images/treeicon/proj.png",
                        isParent: true,
                        name: "监控系统",
                        open: true,
                        resource_id: "project_root",
                        title: "监控系统"
                    }];
                    // var virtualServiceNodeList = [];
                    // for (var index = 0; index < virtualServiceNode.length; index++) {
                    //     if (virtualServiceNodeList.indexOf(virtualServiceNode[index].template_uri) == -1) {
                    //         var name = getTemplateConfig(virtualServiceNode[index].template_uri);
                    //         var newNode1 = {};
                    //         newNode1.isParent = true;
                    //         newNode1.name = name ? name : virtualServiceNode[index].template_uri;
                    //         newNode1.title = name ? name : virtualServiceNode[index].template_uri;
                    //         newNode1.resource_id = virtualServiceNode[index].template_uri;
                    //         newNode1.parent_id = "link_root";
                    //         data.push(newNode1);
                    //         virtualServiceNodeList.push(virtualServiceNode[index].template_uri);
                    //     }
                    //     if (virtualServiceNodeList.indexOf(virtualServiceNode[index].ID) == -1) {
                    //         var newNode1 = {};
                    //         newNode1.isParent = true;
                    //         newNode1.name = virtualServiceNode[index].name ? virtualServiceNode[index].name : virtualServiceNode[index].ID;
                    //         newNode1.title = virtualServiceNode[index].name ? virtualServiceNode[index].name : virtualServiceNode[index].ID;
                    //         newNode1.resource_id = virtualServiceNode[index].ID;
                    //         newNode1.parent_id = virtualServiceNode[index].template_uri;
                    //         newNode1.config_id = virtualServiceNode[index].ID;
                    //         data.push(newNode1);
                    //         virtualServiceNodeList.push(virtualServiceNode[index].ID);
                    //     }
                    // }
                    if (json && json.data) {
                        json = json.data.devices || [];
                        window.linkTreeData = JSON.parse(JSON.stringify(json));
                        var sortArray = [];
                        for (var i = 0; i < json.length; i++) {
                            sortArray.push(json[i]);
                        }
                        if ((typeof sortNodes) == 'function') {
                            sortArray = sortNodes(sortArray);
                        }
                        var idList = [];
                        var subsystem_nodes = [];
                        for (var i = 0, n = 0; i < sortArray.length; i++) {
                            var node = sortArray[i];
                            // if (!node.parent_id) {
                            //     node.open = true;
                            //     node.isParent = true;
                            //     node.icon = "../../images/treeicon/proj.png";
                            // } else {
                                if (window.customFilter && window.customFilter(node)){
                                    continue
                                }
                                node.isParent = true;
                                if (node.ci_type == xe.Const.LINK_UPDATED || node.subsystem_type == 0) {
                                    node.icon = "../../images/treeicon/2.png";
                                } else {
                                    node.icon = "../../images/treeicon/opc-refresh3.png";
                                    //_self.addAsyncGetCMDB(node);
                                }
                                if (node.is_subsystem == 1) {
                                    subsystem_nodes.push({
                                        resource_id: node.resource_id
                                    });
                                }
                                if (node.ci_type == '2') {
                                    getAllTransfers();
                                    var transfer = getValueByKey(node.transfer, "transfer");
                                    if (transfer && transfers[transfer] && transfer.indexOf("xbroker/xsouth") < 0) {
                                        var newNode = {};
                                        if (idList.indexOf(transfer) == -1) {
                                            newNode.isParent = true;
                                            newNode.name = transfers[transfer].title;
                                            newNode.title = newNode.name;
                                            newNode.resource_id = transfer;
                                            newNode.parent_id = "project_root";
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
                                    } else if (node.config_id && virtualServiceNodeList.indexOf(node.config_id) != -1) {
                                        node.parent_id = node.config_id;
                                    }
                                    node.isParent = false;
                                }
                            // }
                            node.title = getNodeName(node);
                            node.name = getNodeLimitName(node);
                            data.push(node);
                        }
                        var subsystem_node_status = getLinkNodeStatus(subsystem_nodes);
                        subsystem_node_status.forEach(function (item, index, array) {
                            for (var k = 0; k < data.length; k++) {
                                if (data[k].resource_id == item.resource_id && item.status == 0) {
                                    data[k].icon = "../../images/treeicon/opc-interrupt.png";
                                    break;
                                }
                            }
                        });
                        $(".loading-icon").remove();
                        $("#" + _self.linktreeId).append("<ul id='linkTree' class='ztree' style='height:100%;overflow:auto;'></ul>");
                        if (sortSpaces) {
                            data = sortSpaces(data);
                        }
                        _self.treeObj = $.fn.zTree.init($("#linkTree"), _self.setting, data);
                        setTimeout(function () {
                            _self.executeGetCMDB();
                            _self.treeObj.setting.callback.onClick(null, "linkTree", _self.treeObj.getNodes()[0]);
                        }, 200);
                    }
                    if (resolve) {
                        resolve(data);
                    }
                },
                error: function (json) {
                    if (json && json.error_msg) {
                        //dialog.floatTips(json.error_msg);
                        SimpleDialog.showBox({
                            boxType: 'error',
                            time: 2000,
                            text: json.error_msg
                        });
                        return;
                    }
                }
            });
        };
        getLinkRootItems();
        var linkMenu = document.createElement("div");
        linkMenu.setAttribute("id", "linkMenu");
        linkMenu.setAttribute("class", "tree-menu");
        linkMenu.style.display = "none";
        linkMenu.innerHTML = '<ul>\
            <li id="add_link_opc"><a>' + i18n.cjlj + '</a></li>\
			<li id="add_equip_batch"><a>' + i18n.sbplcj + '</a></li>\
			<li id="start_collect"><a>' + i18n.allstart + '</a></li>\
			<li id="stop_collect"><a>' + i18n.allstop + '</a></li>\
		</ul>';

        document.body.appendChild(linkMenu);
        $("#add_link_opc").on("click", function (e) {
            $("#common_iframe").show();
            $("#ht_iframe").hide();
            var node = _self.currentNode;
            var url = '/page/link_basic_AU/link_basic.html?parent_id=' + node.resource_id;
            _self.options.openWindow(url);
            $("#linkMenu").hide();
        });
        $("#add_equip_batch").on("click", function (e) {
            var node = _self.currentNode;
            window.open(ctx + "xeditor/batchAddEquip/" + node.resource_id);
            $("#linkMenu").hide();
        });
        initAllEvent(_self);
        return this.treeObj;
    };

    LinkTree.prototype.showTreeBySearch = function (key){
        var _self = this;
       var treeArr =  this.treeObj.getNodes();
        var showAll = !key || key.length == 0 ; // 没有关键字就展示全部
        key = key.toLocaleLowerCase(); // 全部转换成小写，用于不区分大小写
        setNodeShowStatus(treeArr, showAll);
        // 设置节点的展示状态
        function setNodeShowStatus(nodes, showAllFlag) {
            for (var i = 0; i < nodes.length; i++) {
                var node = nodes[i];
                if (node) {
                    var name = node.name.toLocaleLowerCase(); // 全部转换成小写，用于不区分大小写
                    // 设备节点&&名称包含搜索关键字，则展示，否则不展示
                    if (showAllFlag || (node.ci_type == '2' && name.indexOf(key) > -1) || (node.ci_type == '3' && ~name.indexOf(key))) {
                        _self.treeObj.showNode(node);
                        setParentNodeStatus(node, showAllFlag);
                        if (showAllFlag) {
                            // 只展开根节点
                            _self.treeObj.expandNode(node, node.resource_id == 'project_root');
                        }
                    } else {
                        _self.treeObj.hideNode(node);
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
                _self.treeObj.showNode(parentNode);
                if (!showAllFlag) {
                    _self.treeObj.expandNode(parentNode, true);
                }
                setParentNodeStatus(parentNode, showAllFlag);
            }
        }
    };

    /**
     * 获取所有符合的设备
     *  collectStatus - 采集状态
     */
    function getDeviceList(collectStatus) {
        var arr = []; // 用于存放对应的
        $.ajax({
            url: ctx + GET_DEVICE_URL,
            type: 'GET',
            async: false,
            success: function success(data) {
                if (data.error_code == "00") {
                    if (data.data && data.data.devices && data.data.devices.length > 0) {
                        data = data.data.devices;
                        data.forEach(function (i) {
                            // if (i.is_collect == collectStatus) {
                            //     arr.push(i.resource_id);
                            // }
                            arr[i.is_collect] = (arr[i.is_collect] || []).concat(i.resource_id)
                        });
                    }
                }else{
                    SimpleDialog.warning(data.error_msg);
                }
            },
            error: function error(err) {
                SimpleDialog.error(i18n.getDataFail);
            }
        });
        return arr;
    }

    function initAllEvent(_self){
        var collectStatus = {
            0: {
                is_collect: 0,
                title: i18n.tzcj,
                background: "url('../../images/treeicon/link_start.png') no-repeat"
            },
            1:{
                is_collect: 1,
                title: i18n.qdcj,
                background: "url('../../images/treeicon/link_stop.png') no-repeat"
            }
        };
        $("#start_collect").on("click", function (e) {
            const arr = getDeviceList(0);
            var collectArr =  arr[0]; // 停止采集的设备
            var collectArr1 = arr[1]; // 正在采集的设备
            var treeId = $(e.target).closest('li').get(0).id;
            var node = _self.treeObj.getNodeByTId(treeId);
            var hasUnCollectChild = false;
            if (node.level === 1 || node.level === 2) {
                collectArr = (collectArr || []).filter(function (id) {return (node.children||[]).some(function (n) { return (n.resource_id === id) || (n.children||[]).some(function (n) { return n.resource_id === id })})});
                if ((node.children||[]).some(function(n) { 
                    return (n.hasOwnProperty('is_collect') && !(collectArr1 || []).includes(n.resource_id)) || (n.children||[]).some(function(n) { return !(collectArr1 || []).includes(n.resource_id) })})) {
                    hasUnCollectChild = true;
                }
                if (!hasUnCollectChild) {
                    return
                }
            }
            if(collectArr.length == 0){
                setNodes( _self.treeObj.getNodes(), 1);
            }else{
                if(changeLinkArrayCollect(collectArr, 1)){
                    for (var i = 0; i < collectArr.length; i++) {
                        var treeNode = _self.treeObj.getNodeByParam("resource_id", collectArr[i]);
                        if (treeNode) {
                            setDeviceNodeParam(treeNode, 1);
                        }
                    }
                    dialog.floatTips(i18n.allcan);
                }else{
                    dialog.floatTips(i18n.startFail);
                }
            }
            $("#linkMenu").hide();
        });
        $("#stop_collect").on("click", function (e) {
            var arr = getDeviceList(1);
            var collectArr =  arr[1]; // 正在采集的设备
            var unCollectArr = arr[0];  // 停止采集的设备
            var treeId = $(e.target).closest('li').get(0).id;
            var node = _self.treeObj.getNodeByTId(treeId);
            var hasIsCollectChild = false;
            if (node.level === 1 || node.level === 2) {
                collectArr = (collectArr || []).filter(function (id) {
                    return (node.children||[]).some(function (n) { return (n.resource_id === id) || (n.children||[]).some(function (n) { return n.resource_id === id })})});
                if ((node.children||[]).some(function(n) { 
                    return (n.hasOwnProperty('is_collect') && !(unCollectArr || []).includes(n.resource_id)) || (n.children||[]).some(function(n) { return !(unCollectArr || []).includes(n.resource_id) })})) {
                    hasIsCollectChild = true
                }
                if (!hasIsCollectChild) {
                    return
                }
            }
            if(collectArr.length == 0){
                setNodes( _self.treeObj.getNodes(), 0);
            } else {
                if (changeLinkArrayCollect(collectArr, 0)) {
                    for (var i = 0; i < collectArr.length; i++) {
                        var treeNode = _self.treeObj.getNodeByParam("resource_id", collectArr[i]);
                        if (treeNode) {
                            setDeviceNodeParam(treeNode, 0);
                        }
                    }
                    dialog.floatTips(i18n.alllink);
                } else {
                    dialog.floatTips(i18n.stopFail);
                }
                $("#linkMenu").hide();
            }
        });

        function setDeviceNodeParam(node, status) {
            if (node && node.ci_type == '2') {
                node.is_collect = collectStatus[status].is_collect;
                var btn = $("#addBtn_" + node.tId);
                btn.attr("title", collectStatus[status].title);
                btn.css("background", collectStatus[status].background);
            }
        }

        function setNodes(nodes, status){
            var length = nodes.length;
            for (var o = 0; o < length; o++) {
                var _node = nodes[o];
                setDeviceNodeParam(_node, status);
                if(_node.children && _node.children.length > 0){
                    setNodes(_node.children, status);
               }
            }
        }
    }

    function onBodyMouseDown1(event) {
        if (!(event.target.id == "linkMenu" || $(event.target).parents("#linkMenu").length > 0)) {
            $("#linkMenu").css({"visibility": "hidden"});
        }
    }

    var config_ui_data = null;

    /* 连接是否可启动
     * true -- 可启动
     * false -- 不可启动
     * */
    function isLinkReady(linkId) {
        var isReady = true;
        var transfer = '';
        var transferParams = [];
        if (!config_ui_data) {
            getConfigUI();
        }
        $.ajax({
            url: ctx + GET_DEVICE_INFO_URL + linkId,
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                        transfer = data.data.transfer;
                }
            }
        });
        var communicateWay = "";
        // 判断是否所有参数均有值
        var tmp = transfer.split(";");
        for (var i = 0; i < tmp.length; i++) {
            var param = tmp[i].split("=");
            if (param.length < 2 && param[0] != "") {
                isReady = false;
                break;
            }
            if ((param[0] == "transfer") && (param[1] != "")) {
                communicateWay = param[1];
            }
            else if (param[1] == "") {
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
            node.icon = "../../images/treeicon/3.png"
        } else if (_type == 6) {
            node.icon = "/images/treeicon/6_1.png"
        }
    }

    //批量修改采集状态
    function changeLinkArrayCollect(linkArray, is_collect) {
        var arr = [];
        for (var linkLen = 0; linkLen < linkArray.length; linkLen++) {
            arr.push(linkArray[linkLen]);
        }
        var data = {
            resource_id: arr,
            is_collect: is_collect
        };
        var jData = JSON.stringify(data);
        var result = false;
        $.ajax({
            url: ctx + CONTROL_STATUS_URL,
            type: "PUT",
            contentType: "*/*;charset=UTF-8",
            data: jData,
            async: false,
            processData: false,
            success: function (data) {
                if (data.error_code == "00") {
                    result = true;
                    if($("#common_iframe").attr("src").indexOf('../link_edit_child_AU/link_edit_child.html?resource_id=project_root') > -1){
                        $("#common_iframe").attr("src", '../link_edit_child_AU/link_edit_child.html?resource_id=project_root');
                    }
                }
            }
        });
        return result;
    }

    /* 修改连接采集状态 */
    // function changeLinkCollect(linkId, is_collect) {
    //     var newLink = {
    //         "resource_id": linkId,
    //         "attributes": {
    //             "ci_type": "7",
    //             "is_collect": is_collect
    //         }
    //     };
    //     var data = {
    //         "resources": [],
    //         "relations": [],
    //         "resource_count": 1,
    //         "relation_count": 0
    //     };
    //     data.resources.push(newLink);
    //     var jData = JSON.stringify(data);
    //     $.ajax({
    //         url: ctx + CONTROL_STATUS_URL,
    //         type: "PUT",
    //         contentType: "*/*;charset=UTF-8",
    //         data: jData,
    //         async: false,
    //         processData: false,
    //         success: function (data) {
    //             if (data.error_code == "00") {
    //
    //             }
    //         }
    //     });
    // }

    /**
     * 设置url
     * @param url 需要设置的url
     * @param key 查找key
     * @param value 需要换成的Value
     * @param isFill 不存在时是否需要新增
     * @returns {*} 设置好的url
     */
    function setUrl(url, key, value, isFill){
        var _index = url.indexOf("?");
        if(_index > -1){
            var searchStr = url.slice(_index+1);
            var arr = searchStr.split("&");
            if(arr.length> 0){
                var keyIndex = -1;
                for(var i= 0; i< arr.length ;i++){
                    var _arr = arr[i].split("=");
                    if(_arr[0] == key){
                        keyIndex = i;
                        arr[i] = (key + "=" + value);
                        break;
                    }
                }
                if(keyIndex == -1){
                    arr.push([key + "=" + value]);
                }
                url = url.slice(0, _index + 1) + arr.join("&");
            }else{
                fillStr();
            }
        }else{
            fillStr();
        }

        function fillStr(){
            if(isFill){
                url += '?' + key + '=' + value;
            }
        }
        return url;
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
            if ((param[0] == key) && (param[1] != "")) {
                //找到匹配的的键,且值不为空
                reValue = param[1];
                break;
            }
        }

        return reValue;
    }

    var transfers = null;
    var config_sys_com = null;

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
            success: function (data) {
                if (data) {
                    config_sys_com = data.data;
                }
            }
        });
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

    /**
     * 获取连接视图下所有南向服务节点
     * @param uri
     * @returns {Promise}
     */
   //  function getConfigList(uri) {
   //      return new Promise(function (resolve, reject) {
   //          $.ajax({
   //              url:'/api/v2/configs/'+ uri +':list',
   //          type: 'GET',
   //              cache: false,
   //              async: true,
   //              timeout : 10000,
   //              contentType: "*/*;charset=UTF-8",
   //              dataType: "json",
   //              success: function (data) {
   //              if(data && data.error_code == "00"){
   //                  resolve(data.data.configs);
   //              }else{
   //                  reject();
   //              }
   //          },
   //          error: function () {
   //              reject();
   //          }
   //      });
   //  });
   // }

/**
 * 删除服务节点
 * @param uri
 * @param config_id
 * @returns {Promise}
 */
function deleteXbrokerConfig(uri, config_id) {
    return new Promise(function (resolve, reject) {
        $.ajax({
            url:'/api/v2/configs/'+ uri+ '/'+config_id ,
        type: 'DELETE',
            cache: false,
            async: true,
            timeout : 10000,
            contentType: "*/*;charset=UTF-8",
            dataType: "json",
            success: function (data) {
            if(data && data.error_code == "00"){
                resolve(data);
            }
        },
        error: function () {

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
        url: ctx + '/api/v2/templates/' + uri,
        type: 'GET',
        contentType: "*/*;charset=UTF-8",
        async: false,
        success: function (data) {
            if (data && data.error_code == "00" && data.data) {
                name = data.data.name;
            }
        },
        error: function (err) {
            SimpleDialog.showBox({
                boxType: 'error',
                time: 2000,
                text: i18n.getTemplateDataErr
            });
        }
    });
    return name;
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
        success: function (data) {
            if (data.error_code == "00") {
                status = data.data.resources;
            }
            ;
        },
        error: function () {
            console.error("last interface error");
        }
    });
    return status;
}
    return LinkTree;
}, function(err){
    console.log("err", err);
});