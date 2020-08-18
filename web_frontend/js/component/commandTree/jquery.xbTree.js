;
(function ($, zTree, xbSearch) {
    var browserLang = navigator.browserLanguage ? navigator.browserLanguage : navigator.language;
    var en_us = browserLang.indexOf('zh') === -1;
    var vars = {};
    if (en_us) {
        vars = {
            placeHolderName: 'Please input spot name'
        }
    } else {
        vars = {
            placeHolderName: '请输入测点名称'
        }
    }
    var _setting = {
            searchSetting: {
                callback: {
                    onItemClick: null
                }
            },
            treeSetting: {},
            nodes: []
        },

        consts = {
            className: {
                xbTreeWrap: 'xb-tree-wrap',
                xbZtree: 'ztree xb-ztree'
            },
            setting: {},
            id: undefined,
            treeObj: null
        },

        view = {
            createNodes: function (obj) {
                obj.empty();
                view.makeMainNodeBefore(obj);
                view.insertSearch($("#" + consts.id + "_wrap"));
                view.makeMainNodeAfter($("#" + consts.id + "_wrap"));
                view.insertTree($("#" + consts.id + "_tree"));
            },

            makeMainNodeBefore: function (obj) {
                var html = [];
                html.push("<div class='", consts.className.xbTreeWrap, "' id='", consts.id, "_wrap'></div>");
                obj.append(html.join(""));
            },

            makeMainNodeAfter: function (obj) {
                var html = [];
                html.push("<ul class='", consts.className.xbZtree, "' id='", consts.id, "_tree'>", "</ul>");
                obj.append(html.join(""));
            },

            insertSearch: function (obj) {
                xbSearch.init(obj, consts.setting.searchSetting, vars.placeHolderName);
            },

            insertTree: function (obj) {
                consts.treeObj = zTree.init(obj, consts.setting.treeSetting, consts.setting.nodes);
            },

            expandNodeByStep: function (location) {
                if (!!tools.isString(location)) {
                    location = location.split("/");
                }
                //location.shift();
                view.loopLookUpNode(location);
            },

            loopLookUpNode: function (location) {
                if (location instanceof Array && location.length > 0) {
                    var timeId = setInterval(function () {
                        var node = consts.treeObj.getNodeByParam("id", location[0]);
                        if (node) {
                            if (location.length === 1) {
                                setTimeout(function () {
                                    consts.treeObj.selectNode(node);
                                }, 200);
                            }
                            clearInterval(timeId);
                            consts.treeObj.expandNode(node, true);
                            location.shift();
                            if (location.length > 0) {
                                view.loopLookUpNode(location);
                            }
                        }
                    }, 300);
                }
            }
        },

        tools = {
            /**
             * 创建Id
             * @return {[String]} id
             */
            createId: function () {
                return '' + Date.now() + Math.floor(Math.random() * 10000);
            },

            isString: function (str) {
                return Object.prototype.toString.call(str) === "[object String]" ? true : false;
            }
        },

        handler = {
            onItemClick: function (node) {
                view.expandNodeByStep(node.location + "/" + node.id);
            },
            selectNode: function (item) {
                if (!item) {
                    return;
                }
                var node = consts.treeObj.getNodeByParam("id", item.id, null);
                consts.treeObj.selectNode(node);
            }
        };

    $.fn.xbTree = {
        init: function (obj, zSetting) {
            consts = {
                className: {
                    xbTreeWrap: 'xb-tree-wrap',
                    xbZtree: 'ztree xb-ztree'
                },
                setting: {},
                id: undefined,
                treeObj: null
            },
                $.extend(true, consts.setting, _setting, zSetting);
            if (!consts.setting.searchSetting.callback.onItemClick) {
                consts.setting.searchSetting.callback.onItemClick = handler.selectNode;
            }
            consts.id = tools.createId();
            view.createNodes(obj);
            return {
                treeObj: consts.treeObj,
                onItemClick: handler.onItemClick
            };
        }
    };
})(jQuery, jQuery.fn.zTree, jQuery.fn.xbSearch);