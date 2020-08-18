'use strict';

;(function (f) {
    // RequireJS
    if (typeof define === 'function' && define.amd) {
        define(['jquery', 'zTree', 'pointSort', 'css!js/component/renderTree/renderTree.css', 'css!../../../css/component/font-awesome/css/font-awesome.min.css'], f);
    } else {
        var g = undefined;
        if (typeof window !== 'undefined') {
            g = window;
        } else if (typeof global !== 'undefined') {
            g = global;
        } else if (typeof self !== 'undefined') {
            g = self;
        } else {
            g = this;
        }

        g.renderTree = f($);
    }
})(function ($) {
    var WORDS;
    if (navigator.language.indexOf('zh') != -1) {
        WORDS = {
            placeHolder: '搜索 空间/设备/测点',
            clear: '清除搜索记录',
            invalidateWord: '不能包含特殊字符',
            result: '搜索结果',
            result_0: "搜索结果 0 条",
            empty: '搜索结果为空',
            loadMore: '加载更多',
            noMoreResult: '无更多结果',
            all: '全选',
            checkNum: function checkNum(str) {
                return '已选择' + str + '条';
            },
            resultNum: function resultNum(str) {
                return '搜索结果' + str + '条';
            }
        };
    } else {
        WORDS = {
            placeHolder: 'Search Space/Device/Spot',
            clear: 'Clear',
            invalidateWord: 'Invalidate word',
            result: 'Result',
            result_0: "Result Empty",
            empty: 'Result Empty',
            loadMore: 'loadMore',
            noMoreResult: 'No more Data',
            all: 'All',
            checkNum: function checkNum(str) {
                return str + ' items have been selected';
            },
            resultNum: function resultNum(str) {
                return str + ' results';
            }
        };
    }
    var setProjTreeNodeIcon = function setProjTreeNodeIcon(node) {
        var _type = node.ci_type;
        var _group = node.space_type;
        if (_type == 5) {
            var img = _type + "_" + _group;
            node.icon = "/images/treeicon/" + img + ".png";
        } else if (_type) {
            // 机柜设备改图标
            if (_type == 2 && node.device_type && node.device_type.indexOf("1.6") == 0) {
                node.icon = "/images/treeicon/5_1.png";
            } else {
                node.icon = "/images/treeicon/" + _type + ".png";
            }
        } else {
            node.icon = "/images/treeicon/proj.png";
        }
    };
    return function ($el, obj) {
        var instance = null,
            historyList;
        if (!($el instanceof $)) {
            $el = $($el);
        };
        var obj = $.extend({
            id: "project_root",
            dataFilter: function dataFilter(treeId, parentNode, childNodes) {
                var children = [];
                if (childNodes) {
                    if (typeof sortNodes == 'function') {
                        childNodes = sortNodes(childNodes);
                    }
                    for (var i = 0; i < childNodes.length; i++) {
                        if (!(childNodes[i].ci_type == "5" && childNodes[i].space_type > 6 || childNodes[i].ci_type == "3" && childNodes[i].spot_type == 5)) {
                            childNodes[i].nocheck = true;
                            if (childNodes[i].ci_type != "3") {
                                childNodes[i].isParent = true;
                                if (childNodes[i].ci_type == "2") {
                                    childNodes[i].nocheck = false;
                                }
                                setProjTreeNodeIcon(childNodes[i]);
                                children.push(childNodes[i]);
                            } else if (childNodes[i].ci_type == "3" && childNodes[i].spot_type == "1") {
                                childNodes[i].nocheck = false;
                                var ss = childNodes[i].resource_id.substring(childNodes[i].parent_id.length, childNodes[i].resource_id.length);
                                ss = ss.replace('_', '');
                                childNodes[i].icon = addNodeIcon(childNodes[i]);
                                children.push(childNodes[i]);
                            }
                        }
                    }
                }
                return children;
            }, //异步加载时 CI项的过滤方法， 通过childNodes过滤返回我们需要的数据
            setNode: function setNode(node) {
                var type = node.ci_type;
                if (type == "2") {
                    node.isParent = true;
                } else if (type == "5" || type == "1") {
                    node.isParent = true;
                    node.nocheck = true;
                }
                if (type == "3") {
                    node.icon = addNodeIcon(node);
                } else {
                    setProjTreeNodeIcon(node);
                }
            }, //对CI项的 icon  isParent  noCheck 进行设置
            setting: null, // 自定义设置
            devicesIds: null, // 已勾选设备resource_id (回显需要)
            getCheckNodes: null, //自定义 勾选节点方法
            openedIds: null, // 需要展开的 resource_id 数组，需排序好  （回显需要）
            initCallback: null, //初始化后的回调函数
            callback: null, // 初始化/搜索后的回调函数,
            rootChecked: false, //根节点是否勾选
            placeHolder: WORDS.placeHolder,
            enableCheckedAll: true // 是否启用全选复选框及各项复选框
        }, obj);
        var setIcon = obj.setNode; //获取传递的参数;
        //默认设置
        var setting = {
            async: {
                enable: true,
                url: '/api/v2/cmdb/resources/relations',
                type: "GET",
                dataFilter: obj.dataFilter,
                autoParam: ["resource_id"],
                otherParam: {
                    attribute_name: "ci_type",
                    attribute_value: "2,3,5",
                    relation_code: "5",
                    output_format: "list"
                }
            },
            view: {
                selectedMulti: false
            },
            check: {
                enable: true,
                chkStyle: "checkbox",
                radioType: "all",
                chkboxType: {
                    "Y": "ps",
                    "N": "ps"
                }
            },
            data: {
                simpleData: {
                    enable: true,
                    idKey: "resource_id",
                    pIdKey: "parent_id"
                }
            },
            callback: {
                onCheck: function onCheck(event, treeId, treeNode) {
                    if (treeNode.checked) {
                        var pTreeNode = [].concat(treeNode);
                        asyncNodes(pTreeNode);
                    }
                },
                onAsyncSuccess: function onAsyncSuccess(event, treeId, treeNode, msg) {
                    if (treeNode.checked) {
                        asyncNodes(treeNode.children);
                    }
                }
            }
        };
        //如果有自定义配置，则合并，使用自定义配置
        if (!!obj.setting) {
            setting = $.extend({}, setting, obj.setting);
        }
        //获取过滤规则
        var asyncDataFilter = setting.async.dataFilter;
        //搜索框HTML
        var prefix = "ztree-" + new Date().getTime(); //增加 unqiue class前缀
        var prefixClass = '.' + prefix;
        var loc = $el.selector.slice(1) + location.pathname;
        var template = '<div class="' + prefix + '" id="search-input">\n                        <input type="text" id="search-value" placeholder="' + obj.placeHolder + '">\n                        <span id="search-input-btn" data-text>\n                            <i class="fa fa-search"></i>\n                        </span>\n                        <div id="search-history">\n                            <ul id="history-list">\n                            </ul>\n                        <div id="clear-history">' + WORDS.clear + '</div>\n                        </div>\n                    </div>';

        var checkedNum = 0; // 搜索结果中勾选的总数
        /**
         * 解决子节点未加载时选择父节点对应子节点不被选中问题
         */
        function asyncNodes(nodes) {
            var zTree = instance;
            for (var i = 0, l = nodes.length; i < l; i++) {
                zTree.checkNode(nodes[i], true, true);
                if (nodes[i].isParent) {
                    if (!nodes[i].zAsync) {
                        zTree.reAsyncChildNodes(nodes[i], "refresh", true);
                    } else {
                        asyncNodes(nodes[i].children);
                    }
                }
            }
        }
        //根据node.location 计算出祖先节点的 resource_id， 返回值为数组
        function getParentData(node) {
            return node.location.split("/").filter(function (i) {
                return !!i;
            });
        }

        //高效去重
        function unique(list) {
            var hash = {},
                result = [],
                len = list.length;
            for (var i = 0; i < len; i++) {
                if (!hash[list[i]]) {
                    hash[list[i]] = true;
                    result.push(list[i]);
                }
            }
            return result;
        }
        //根据设备ID回显
        function backDisplayDevice(treeObj, deviceIds) {
            /**
             * 逐层展开树
             * @param resArray
             * @param treeObj
             */
            function expandNodes(resArray, treeObj) {
                if (resArray.length == 0) {
                    return;
                }
                var timerId = setInterval(function () {
                    var lv2 = treeObj.getNodeByParam("resource_id", resArray[0]);
                    if (lv2) {
                        clearInterval(timerId);
                        treeObj.expandNode(lv2, true);
                        resArray.shift();
                        expandNodes(resArray, treeObj);
                    }
                }, 200);
            };
            deviceIds.forEach(function (id) {
                var resid = id;
                var rdata = {
                    "where": [{
                        "terms": [{
                            "field": "resource_id",
                            "operator": "eq",
                            "value": resid
                        }]
                    }]
                };
                $.ajax({
                    url: "/api/v2/cmdb/resources/items",
                    type: 'POST',
                    contentType: "*/*;charset=UTF-8",
                    processData: false,
                    data: JSON.stringify(rdata),
                    async: true,
                    success: function success(json) {
                        if (json && json.error_code != "00") {
                            if (json.error_msg) {
                                console.error(json.error_msg);
                            }
                            return;
                        }
                        if (json && json.data && json.data.resources && json.data.resources[0]) {
                            var index = json.data.resources[0].attributes.location.indexOf('project_root');
                            var _location = index > -1 ? json.data.resources[0].attributes.location.substring(json.data.resources[0].attributes.location.indexOf('project_root')) + '/' + resid : resid;
                            expandNodes(_location.split("/"), treeObj);
                        }
                    }
                });
            });
        };
        //根据展开的祖先节点ID回显
        function backDisplayOpened(treeObj, rids) {
            var count = 0;
            expandNodes();
            function expandNodes() {
                var lv2 = treeObj.getNodeByParam("resource_id", rids[count]);
                if (lv2) {
                    treeObj.expandNode(lv2, true, false, true);
                    count++;
                    if (count < rids.length) {
                        setTimeout(function () {
                            expandNodes();
                        }, lv2.zAsync ? 0 : 200);
                    }
                } else {
                    setTimeout(function () {
                        expandNodes();
                    }, 200);
                }
            }
        };
        $el.before(template);
        //搜索方法 searchTree， 调用 search 方法，并传入回调函数
        function searchTree() {
            var $btn = $(prefixClass + ' #search-input-btn');
            var value = $(prefixClass + ' #search-value').val();
            $btn.find("i").attr("class", "fa fa-spinner");
            search(value, function () {
                $btn.find("i").attr("class", "fa fa-search");
            });
        }
        $("body").on("keydown", prefixClass + ' #search-value', function (e) {
            if (e.keyCode == 13) {
                searchTree();
            }
        });
        $("body").on("click", prefixClass + ' #search-input-btn .fa', searchTree);
        $("body").on("focus", prefixClass + ' #search-value', function (e) {
            historyList = localStorage.getItem(loc);
            if (historyList) {
                var list = JSON.parse(historyList),
                    _html = '';
                list.reverse().forEach(function (i) {
                    _html += '<li>' + i + '</li>';
                });
                $(prefixClass).find("#history-list").html(_html);
                $(prefixClass).find("#search-history").show();
            }
        });
        // 删除搜索记录
        $("body").on("click", prefixClass + ' #clear-history', function (e) {
            $(prefixClass).find("#search-history").hide();
            localStorage.removeItem(loc);
        });
        // 点击记录搜索
        $('body').on("click", prefixClass + ' #history-list li', function (e) {
            $(prefixClass).find("#search-value").val(e.target.innerHTML);
            searchTree();
        });
        // 点击其他区域关闭
        $('body').on("click", function (e) {
            if (!(e.target.matches(prefixClass + ' #history-list li') || e.target.matches(prefixClass + ' #search-value'))) {
                $(prefixClass).find("#search-history").hide();
            }
        });
        //初始化方法
        function init() {
            var params = {
                "output": [],
                "where": [{
                    "terms": [{
                        "field": "resource_id",
                        "operator": "eq",
                        "value": "project_root"
                    }]
                }],
                "sorts": [],
                "page": {
                    "number": 1,
                    "size": 1
                }
            };
            $.ajax({
                url: "/api/v2/cmdb/resources/items",
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                processData: false,
                timeout: 10000,
                data: JSON.stringify(params),
                success: function success(json) {
                    var data = [];
                    if (json && json.error_code != "00") {
                        if (json.error_msg) {
                            alert(json.error_msg);
                        }
                        return;
                    }
                    if (json && json.data && json.data.resources) {
                        json = json.data.resources;
                        for (var i = 0, n = 0; i < json.length; i++) {
                            var node = json[i].attributes;
                            if (obj.rootChecked) node.checked = true;
                            node.oid = "";
                            node.title = node.resource_id + ":" + node.name;
                            setIcon(node);
                            data.push(node);
                        }
                    }
                    instance = $.fn.zTree.init($el, setting, data);

                    if (typeof obj.callback == "function") {
                        var f = obj.callback;
                        f();
                    }
                    if (typeof obj.initCallback == "function") {
                        var f = obj.initCallback;
                        f();
                    }
                    //根据 devicesIds || openedIds 来调用不同回显函数， 没有则不回显
                    if (!!obj.devicesIds) {
                        backDisplayDevice(instance, obj.devicesIds);
                    } else if (!!obj.openedIds) {
                        (function () {
                            var finishCheck = function finishCheck() {
                                _asyncFinish = obj.openedIds.every(function (i) {
                                    var _node = instance.getNodeByParam("resource_id", i);
                                    return !!_node && _node.zAsync;
                                });
                                if (_asyncFinish) {
                                    instance.setting.callback.onAsyncSuccess = _temp;
                                } else {
                                    setTimeout(finishCheck, 200);
                                }
                            };

                            var _temp = setting.callback.onAsyncSuccess;
                            instance.setting.callback.onAsyncSuccess = null;
                            backDisplayOpened(instance, obj.openedIds);
                            var _asyncFinish = undefined;
                            setTimeout(finishCheck, 1000);
                        })();
                    }
                }
            });
        };
        function search(keyword, callback) {
            var searchKeyword = keyword; // 用于搜索接口的关键字
            $(prefixClass).find("#search-history").hide();
            var offset = $el.offset();
            $(".search-result-box").remove();
            if (!keyword.trim()) {
                init();
                callback();
                $(prefixClass).find("#search-input-btn").attr("data-text", "");
                return false;
            }
            if (/[`~!@$%^&+<>:"{},\/|\\;'[\]]/im.test(keyword)) {
                $(prefixClass).find("#search-input-btn").attr("data-text", WORDS.invalidateWord);
                callback();
                return;
            }
            searchKeyword = searchKeyword.replace(/\*/g, '%'); // 将*变为%，为了兼容后端的通配符%
            var setHistory = function setHistory() {
                //读取localStorage
                historyList = localStorage.getItem(loc);
                if (historyList) {
                    var list = JSON.parse(historyList);
                    if (list[list.length - 1] == keyword) return;
                    list.push(keyword);
                    if (list.length > 10) {
                        list = list.slice(-10);
                    };
                    localStorage.setItem(loc, JSON.stringify(list));
                } else {
                    var list = [];
                    list.push(keyword);
                    localStorage.setItem(loc, JSON.stringify(list));
                }
            },
                showResultBox = function showResultBox() {
                //拖拽的DOM节点
                var searchResultDiv = '<div data-owner="' + $el.selector + '" style="top:' + (offset.top + 60) + 'px;left:' + (offset.left + 170) + 'px" class="search-result-box">\n                                                                <div id="drag-box" class="result-header" >\n                                                                    ' + WORDS.result + '                               \n                                                                    <span id="close-box">&times;</span>\n                                                                </div>\n                                                                <div class="result-operate">\n                                                                    <span>\n                                                                        <input type="checkbox" class="c-checkbox" id="checkedAllSearch">\n                                                                        <label class="c-checkbox__label" for="checkedAllSearch"></label>' + WORDS.all + '\n                                                                    </span>\n                                                                    <lable class="result-operate-num">' + WORDS.checkNum(0) + '</lable>\n                                                                </div>\n                                                                <div class="result-content-wrap">\n                                                                    <div class="result-content">\n                                                                    <ul class="list-unstyled">\n                                                                    \n                                                                    </ul>\n                                                                    </div>\n                                                                    <div class="resize-area"></div>\n                                                                    <div class="resize-right"></div>\n                                                                    <div class="resize-bottom"></div>\n                                                                </div>\n                                                             </div>';
                $("body").append(searchResultDiv);
                // 不启用全选复选框
                if (!obj.enableCheckedAll) {
                    $('.result-operate').remove();
                    $('.result-content-wrap').addClass('result-content-wrap-plus');
                }
                //拖拽窗的鼠标点下事件
                $("#drag-box").mousedown(function (e) {
                    drag(this.parentNode, e.originalEvent);
                });
                //关闭按钮，移除拖拽窗
                $("#close-box").click(function () {
                    $('.result-operate-num').text(WORDS.checkNum(0));
                    $(".search-result-box").remove();
                });
                reSize($(".resize-area")[0]);
                reSize($(".resize-right")[0], "x");
                reSize($(".resize-bottom")[0], "y");
                //拖拽函数，分别获取鼠标和DOM节点所在的位置，计算偏移量，并注册鼠标移动与抬起事件
                function drag(elementNode, event) {
                    var mousePointX = event.clientX;
                    var mousePointY = event.clientY;
                    var elementLeft = elementNode.offsetLeft;
                    var elementTop = elementNode.offsetTop;
                    var offsetX = mousePointX - elementLeft;
                    var offsetY = mousePointY - elementTop;
                    if (document.addEventListener) {
                        //注册事件
                        document.addEventListener("mousemove", moveHandle, true);
                        document.addEventListener("mouseup", upHandle, true);
                        document.body.addEventListener("mouseleave", upHandle);
                    }
                    if (event.stopPropagation) {
                        event.stopPropagation(); //阻止冒泡事件，停止派发
                    }
                    if (event.preventDefault) {
                        event.preventDefault(); //阻止默认事件
                    }
                    //鼠标移动事件，实时动态改变点击的DOM节点的父节点的位置
                    function moveHandle(event) {
                        if (!event) event = window.event;
                        elementNode.style.left = event.clientX - offsetX + "px";
                        elementNode.style.top = event.clientY - offsetY + "px";
                        event.stopPropagation();
                    }

                    //鼠标抬起事件，注销注册的点击事件与移动事件
                    function upHandle(event) {
                        document.removeEventListener("mousemove", moveHandle, true);
                        document.removeEventListener("mouseup", upHandle, true);
                        document.body.removeEventListener("mouseleave", upHandle);
                        event.stopPropagation();
                    }
                }
            };
            // 通过搜索结果回显树， operation用于区别回显后的操作，type= select表示回显高亮对应的节点，type=checked表示回显后勾选节点
            function toNode(treeObj, rids, id, operation) {
                operation = operation ? operation : { type: ['select'] };
                var count = 0;
                expandNodes();
                function expandNodes() {
                    var lv2 = treeObj.getNodeByParam("resource_id", rids[count]);
                    if (lv2) {
                        treeObj.expandNode(lv2, true, false, true);
                        count++;
                        if (count < rids.length) {
                            setTimeout(function () {
                                expandNodes();
                            }, lv2.zAsync ? 40 : 400);
                        } else if (count == rids.length) {
                            var intervalIndex = setInterval(function () {
                                if (lv2.zAsync !== false) {
                                    var node = treeObj.getNodeByParam("resource_id", id);
                                    if (node) {
                                        if (node.isParent) {
                                            //折叠
                                            treeObj.expandNode(node, false, false, true);
                                        }
                                        operation.type = typeof operation.type == 'string' ? [operation.type] : operation.type;
                                        if (operation.type.length > 1) {
                                            treeObj.checkNode(node, operation.checked, true, true);
                                            setTimeout(function () {
                                                treeObj.selectNode(node);
                                            }, 200);
                                            // if (node.nocheck) {
                                            //     treeObj.selectNode(node);
                                            // }
                                        } else {
                                                if (operation.type[0] == 'select') {
                                                    treeObj.selectNode(node);
                                                } else if (operation.type[0] == 'check') {
                                                    treeObj.checkNode(node, operation.checked, true, true);
                                                    if ("selectLastNode" in operation && operation.selectLastNode) {
                                                        setTimeout(function () {
                                                            treeObj.selectNode(node);
                                                        }, 200);
                                                    }
                                                }
                                            }

                                        var el = $el[0];
                                        var nodeEl = el.querySelector('#' + node.tId);
                                        var nodeOffset = nodeEl.offsetTop;
                                        console.info(nodeEl.offsetTop, el.scrollTop);
                                        if (el.scrollTop) {
                                            el.scrollTop = nodeEl.offsetTop - 100;
                                        }
                                    } else {
                                        console.log('ooups');
                                    }
                                    clearInterval(intervalIndex);
                                }
                            }, 200);
                        }
                    }
                }
            }
            function reSize(item, type) {
                item.onmousedown = function (e) {
                    var originX = e.pageX,
                        originY = e.pageY,
                        offsetL = item.offsetLeft,
                        offsetT = item.offsetTop,
                        marginT = originY - offsetT - 40,
                        marginL = originX - offsetL,
                        $box = $(".search-result-box"),
                        moveHandle = function moveHandle(e) {
                        if (!e) e = window.event;
                        switch (type) {
                            case "x":
                                $box.width(e.pageX - marginL);
                                break;
                            case "y":
                                $box.height(e.pageY - marginT);
                                break;
                            default:
                                $box.width(e.pageX - marginL).height(e.pageY - marginT);
                                break;
                        }
                        e.stopPropagation();
                    },
                        upHandle = function upHandle(e) {
                        document.removeEventListener("mousemove", moveHandle, true);
                        document.removeEventListener("mouseup", upHandle, true);
                        document.body.removeEventListener("mouseleave", upHandle);
                        e.stopPropagation();
                    };
                    document.addEventListener("mousemove", moveHandle, true);
                    document.addEventListener("mouseup", upHandle, true);
                    document.body.addEventListener("mouseleave", upHandle);
                    e.preventDefault();
                    e.stopPropagation();
                };
            }
            setHistory();
            var params = {
                "oid": "",
                "resource_id": "project_root",
                "where": {
                    "name": searchKeyword,
                    "ci_type": setting.async.otherParam.attribute_value.split(",")
                },
                "page": {
                    "number": 1,
                    "size": 500
                },
                "output_format": "list"
            };
            $.ajax({
                url: "/api/v2/view/tree/space/search",
                type: "POST",
                contentType: "*/*;charset=UTF-8",
                processData: false,
                timeout: 20000,
                data: JSON.stringify(params),
                success: function success(json) {
                    if (json && json.error_code == "00") {
                        if (json.error_msg) {
                            alert(json.error_msg);
                        }
                        return;
                    } else {
                        var resultLoadMore = function resultLoadMore() {
                            page++;
                            $("#search-result-loadmore").html("<i class='fa fa-spinner'>");
                            var params = {
                                "oid": "",
                                "resource_id": "project_root",
                                "where": {
                                    "name": searchKeyword,
                                    "ci_type": setting.async.otherParam.attribute_value.split(",")
                                },
                                "page": {
                                    "number": page,
                                    "size": 500
                                },
                                "output_format": "list"
                            };
                            $.ajax({
                                url: "/api/v2/view/tree/space/search",
                                type: "POST",
                                contentType: "*/*;charset=UTF-8",
                                processData: false,
                                timeout: 20000,
                                data: JSON.stringify(params),
                                success: function success(json) {
                                    var data = json.resources,
                                        more = hasMore(json.resource_count),
                                        data = asyncDataFilter(null, null, data),
                                        //前端过滤
                                    data = data.filter(function (i) {
                                        return !i._type;
                                    }),
                                        //过滤cep虚拟节点 （node._type = 1）
                                    items = "";
                                    var isCheckAll = $('#checkedAllSearch').prop('checked');
                                    var arr = [];

                                    if (obj.enableCheckedAll) {
                                        data.forEach(function (i) {
                                            items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="' + i.location + '">\n                                                            <p class="name">\n                                                                <span>\n                                                                    <input type="checkbox" class="c-checkbox search-result-item-checkbox" id="check' + i.resource_id + '">\n                                                                     <label class="c-checkbox__label" for="check' + i.resource_id + '"></label>\n                                                                </span>' + i.name + '\n                                                            </p>\n                                                            <p class="location" title="' + i._location_translated + '">' + i._location_translated + '</p></li>';

                                            if (isCheckAll) {
                                                arr = i.location.split("/").filter(function (j) {
                                                    return !!j;
                                                });
                                                toNode(instance, arr, i.resource_id, {
                                                    type: 'check',
                                                    checked: true
                                                });
                                            }
                                        });
                                    } else {
                                        data.forEach(function (i) {
                                            items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="' + i.location + '">\n                                                                 <p class="name">' + i.name + '</p>\n                                                                <p class="location" title="' + i._location_translated + '">' + i._location_translated + '</p></li>';
                                        });
                                    }

                                    var $list = $(".result-content>.list-unstyled");
                                    $("#search-result-loadmore").remove();
                                    $list.append(items);
                                    if (isCheckAll && obj.enableCheckedAll) {
                                        $('.search-result-item-checkbox').prop('checked', true);
                                        checkedNum = $('.search-result-item-checkbox:checked').length;
                                        $('.result-operate-num').text(WORDS.checkNum(checkedNum));
                                    }
                                    if (more) {
                                        $list.append('<li id="search-result-loadmore"> ' + WORDS.loadMore + ' </li>');
                                        $('#search-result-nomore').css('cursor', 'pointer');
                                    } else {
                                        $list.append('<li id="search-result-nomore"> ' + WORDS.noMoreResult + ' </li>');
                                        $('#search-result-nomore').css('cursor', 'auto');
                                    }
                                }
                            });
                        };

                        showResultBox();
                        var data = json.resources,
                            hasMore = function hasMore(len) {
                            return len == 500;
                        },
                            more = hasMore(json.resource_count),
                            data = asyncDataFilter(null, null, data),
                            //前端过滤
                        data = data.filter(function (i) {
                            return !i._type;
                        }),
                            //过滤cep虚拟节点 （node._type = 1）
                        items = "",
                            $list = $(".result-content>.list-unstyled");
                        if (data.length == 0) {
                            $(prefixClass).find("#search-input-btn").attr("data-text", WORDS.result_0);
                            $list.append('<li class="text-center"> ' + WORDS.empty + ' </li>');
                            $('.result-operate').hide(); // 隐藏全选复选框
                            callback();
                            return;
                        } else if (data.length <= 99) {
                            $(prefixClass).find("#search-input-btn").attr("data-text", WORDS.resultNum(data.length));
                            $('.result-operate').show(); // 显示全选复选框
                        } else {
                                $(prefixClass).find("#search-input-btn").attr("data-text", WORDS.resultNum('99+'));
                                $('.result-operate').show(); // 显示全选复选框
                            }
                        // 启用全选复选框
                        if (obj.enableCheckedAll) {
                            data.forEach(function (i) {
                                if (i.resource_id != "project_root") {
                                    items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="' + i.location + '">\n                                                <p class="name" title="' + i.name + '">\n                                                    <span>\n                                                        <input type="checkbox" class="c-checkbox search-result-item-checkbox" id="check' + i.resource_id + '">\n                                                        <label class="c-checkbox__label" for="check' + i.resource_id + '"></label>\n                                                    </span>\n                                                    ' + i.name + '</p>\n                                                <p class="location" title="' + i._location_translated + '">' + i._location_translated + '</p>\n                                              </li>';
                                } else {
                                    items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="project_root">\n                                                <p class="name" title="' + i.name + '">' + i.name + '</p>\n                                                <p class="location" title=""></p>\n                                                </li>';
                                }
                            });
                        } else {
                            data.forEach(function (i) {
                                if (i.resource_id != "project_root") {
                                    items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="' + i.location + '">\n                                                <p class="name" title="' + i.name + '">' + i.name + '</p>\n                                                <p class="location" title="' + i._location_translated + '">' + i._location_translated + '</p>\n                                              </li>';
                                } else {
                                    items += '<li class="search-result-item" data-id="' + i.resource_id + '" data-location="project_root">\n                                                <p class="name" title="' + i.name + '">' + i.name + '</p>\n                                                <p class="location" title=""></p>\n                                                </li>';
                                }
                            });
                        }

                        $list.append(items);
                        if (more) {
                            var page = 1;
                            $list.append('<li id="search-result-loadmore"> ' + WORDS.loadMore + ' </li>');
                            $list.on("click", "#search-result-loadmore", resultLoadMore);
                        }
                        $list.on("click", "li.search-result-item", function (e) {
                            // 点击的是复选框
                            if (e.target.matches('.c-checkbox__label') || e.target.matches('.c-checkbox')) {
                                return;
                            }
                            var arr = $(this).data("location").split("/").filter(function (i) {
                                return !!i;
                            }),
                                id = $(this).data("id");
                            toNode(instance, arr, id);
                        });
                        // 单个复选框点击事件
                        $list.on("click", ".search-result-item-checkbox", function (e) {
                            e.stopPropagation();
                            var $parentLiEl = $(this).parents(".search-result-item");
                            var arr = $parentLiEl.data("location").split("/").filter(function (i) {
                                return !!i;
                            }),
                                id = $parentLiEl.data("id");
                            toNode(instance, arr, id, {
                                type: ['check', 'select'],
                                checked: this.checked
                            });
                            var checkedList = $('.search-result-item-checkbox:checked');
                            if (this.checked) {
                                var hasCheckList = $('.search-result-item-checkbox');
                                if (hasCheckList.length == checkedList.length) {
                                    $("#checkedAllSearch").prop('checked', true); // 勾上全选复选框
                                }
                            } else {
                                    $("#checkedAllSearch").prop('checked', false); // 取消全选
                                }
                            $('.result-operate-num').text(WORDS.checkNum(checkedList.length));
                        });
                        // 全选按钮的点击事件
                        $('.result-operate').on("click", "#checkedAllSearch", function (e) {
                            $list.find('input').prop('checked', this.checked);
                            var checkedList = $('.search-result-item-checkbox');
                            var $parentLiEl = null,
                                arr = [],
                                id = '';
                            for (var i = 0; i < checkedList.length; i++) {
                                $parentLiEl = $(checkedList[i]).parents(".search-result-item");
                                arr = $parentLiEl.data("location").split("/").filter(function (i) {
                                    return !!i;
                                });
                                id = $parentLiEl.data("id");
                                if (i == checkedList.length - 1) {
                                    toNode(instance, arr, id, {
                                        type: 'check',
                                        checked: this.checked,
                                        selectLastNode: true
                                    });
                                } else {
                                    toNode(instance, arr, id, {
                                        type: 'check',
                                        checked: this.checked
                                    });
                                }
                            }
                            checkedNum = $('.search-result-item-checkbox:checked').length;
                            $('.result-operate-num').text(WORDS.checkNum(checkedNum));
                        });
                        callback();
                    }
                }
            });
        };
        init();
        return {
            init: init,
            getCheckNodes: obj.getCheckNodes || function (isPoint) {
                if (!instance) return [];
                var nodes = instance.getCheckedNodes(true);
                if (isPoint) {
                    nodes = nodes.filter(function (node) {
                        return node.ci_type === '3';
                    });
                    for (var i = 0; i < nodes.length; i++) {
                        var pNode = nodes[i].getParentNode();
                        var equipName = "";
                        var spaceName = "";
                        if (pNode.ci_type == '2') {
                            equipName = pNode.resource_id + ":" + pNode.name;
                        }
                        do {
                            if (pNode.ci_type == '5' || pNode.ci_type == '1') {
                                if (pNode) {
                                    spaceName = pNode.name + "/" + spaceName;
                                    pNode = pNode.getParentNode();
                                }
                            } else {
                                if (pNode) {
                                    pNode = pNode.getParentNode();
                                }
                            }
                        } while (pNode);
                        nodes[i].equipName = equipName;
                        nodes[i].spaceName = spaceName.substring(0, spaceName.length - 1);
                        nodes[i].spotName = nodes[i].resource_id + ":" + nodes[i].name;
                    }
                }
                var results = nodes.reduce(function (p, c) {
                    p.push(c.resource_id);
                    return p;
                }, []);
                var node = {
                    nodes: nodes,
                    results: results
                };
                return node;
            }, //默认的获取勾选节点函数

            clearTree: function clearTree() {
                instance.checkAllNodes(false);
            },
            search: search,
            getTree: function getTree() {
                return instance;
            },
            getCheckedNodes: function getCheckedNodes(arg) {
                return instance.getCheckedNodes(arg);
            }
        };
    };
});

//# sourceMappingURL=renderTree.js.map