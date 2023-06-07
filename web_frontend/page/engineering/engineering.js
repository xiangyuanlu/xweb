require([
    'vue',
    'jquery',
    'i18n!page/engineering/nls/vars',
    'loading',
    './components/xv-link-tree.js',
    'simple_dialog',
    'alert_dialog',
], function (Vue, $, i18n, Loading, linkTree, simpleDialog, alertDialog) {
    //延迟移动对象
    var delayedExeFunc = {};
    // 从接口中获取产品信息
    var isGu = true;
    var x_product = getProductInfo();
    if (x_product == "au") {
        isGu = false;
    }
    var isSort = false;
    var ROOT_PROJECT = 'project_root';
    loading = new Loading();
    var oldUrl = '../../page/project_edit_AU/project_edit.html?resource_id=project_root';
    var This = "";
    // Main panel
    Vue.component('xv-panel', {
        template: '<div class="xv-panel">' +
        '<slot name="xv-left-panel"></slot>' +
        '<div class="panel-split-bar"></div>' +
        '<div class="panel-mask-layer" v-show="dragging"></div>' +
        '<slot name="xv-right-panel"></slot>' +
        '</div>',
        data: function () {
            return {
                dragging: false
            }
        },
        ready: function () {
            var self = this;
            var $element = $(this.$el);
            var $document = $(document);
            var $rightPanel = $('.right-panel', $element);
            $('.panel-split-bar', $element).on('mousedown', function (e) {
                e.preventDefault();

                self.dragging = true;
                var draggingBar = $('<div>',
                    {
                        class: 'dragging-bar',
                        css: {
                            height: $rightPanel.outerHeight(),
                            top: $rightPanel.offset().top,
                            left: $rightPanel.offset().left
                        }
                    }).appendTo('body');

                $document.on('mousemove', function (e) {
                    draggingBar.css("left", limitLeftPanelWidth(e.pageX) + 2);
                });
                $document.on('mouseup', function (e) {
                    onMouseUp(e, 0);
                });
                $document.on('mouseleave', function (e) {
                    onMouseUp(e, 0);
                });
            });

            function onMouseUp(e, offset) {
                if (self.dragging) {
                    var xPosition = limitLeftPanelWidth(e.pageX);
                    $('.left-panel', $element).css("width", offset + xPosition + 1); // 1px for border
                    $('.right-panel', $element).css("left", offset + xPosition + 2);
                    $('.panel-split-bar', $element).css("left", offset + xPosition + 2);
                    $('.dragging-bar').remove();
                    $document.unbind('mousemove');
                    $document.unbind('mouseup');
                    self.dragging = false;
                }
            }

            function limitLeftPanelWidth(xPosition) {
                //return Math.min(Math.max(xPosition, 20), $document.width() - 100);
                return Math.min(Math.max(xPosition, 20), 500);
            }
        }
    });

    // Left navigation trees
    Vue.component('xv-left-panel', {
        template: '<div class="left-panel"><slot></slot></div>'
    });

    // Right main content
    var template = "";
    if (isGu) {
        template = '<div class="right-panel"><div class="editCanvas" style="width: 100%;height: 100%;position:absolute;display: none;top:0px;left:0px;"></div><iframe id="common_iframe" class="right-iframe" :src="url" frameborder="0"></iframe><iframe id="ht_iframe" style="display: none;" class="right-iframe" src="../../page/ht_edit/ht_edit.html" frameborder="0"></iframe></div>';
    } else {
        template = '<div class="right-panel"><div class="editCanvas" style="width: 100%;height: 100%;position:absolute;display: none;top:0px;left:0px;"></div><iframe id="common_iframe" class="right-iframe" :src="url" frameborder="0"></iframe></div>';
    }
    Vue.component('xv-right-panel', {
        template: template,
        data: function () {
            return {
                url: '../../page/link_edit_child_AU/link_edit_child.html?resource_id=link_root'
            };
        },
        methods: {
            changeContentSrc: function (url) {
                if (oldUrl == url) {
                    loading.stopLoading();
                } else {
                    oldUrl = url;
                }
                this.url = url;
            }
        }
    });

    // Left accordion control
    Vue.component('xv-accordion', {
        template: '<ul class="xv-accordion"><slot></slot></ul>',
        data: function () {
            return {};
        },
        ready: function () {
            var count = $('>li', this.$el).length;
            var totalHeight = $(this.$el).parent().height();
            var height = totalHeight - 32 * count;
            $('.content', this.$el).css('height', height);

            $('.title', this.$el).on('click', function () {
                var currentLi = $(this).parents('li');
                var currentTitle = currentLi.children(":first");
                var currentSpan = currentTitle.children("span");
                var collapseLi = currentLi.siblings('li');
                collapseLi.removeClass('expand').addClass('collapse');
                $(".title").css("background", "white");
                $(".flag").css("color", "black");
                collapseLi.find('.content').slideUp();
                if (currentLi.hasClass("collapse")) {
                    currentLi.removeClass('collapse').addClass('expand');
                    //currentTitle.css("background", "#057cdd");
                    //currentSpan.css("color", "white");
                    currentLi.find('.content').slideDown();
                } else {
                    currentLi.removeClass('expand').addClass('collapse');
                    //currentTitle.css("background", "#057cdd");
                    //currentSpan.css("color", "white");
                    currentLi.find('.content').slideUp();
                }
            });
        }
    });

    var timer = null;
    // Vue instance
    window.vm = new Vue({
        el: '#app',
        data: {
            isGu: isGu,
            i18n: i18n,
            // spaceTreeSetting: spaceTreeSetting,
            tasks: {},
            linktree: {}
        },
        ready: function () {
            this.linktree = this.$refs.linktree;
        },
        methods: {
            changeMainContentUrl: function (url) {
                this.$refs.rightpanel.changeContentSrc(url);
            },
            _addTask: function (resourceId, taskFn) {
                if (!this.tasks[resourceId]) {
                    this.tasks[resourceId] = [];
                }
                this.tasks[resourceId].push(taskFn);
            },
            _getNodeItemsByAjax: function (resource_id) {
                if (!resource_id) {
                    return;
                }
                var nodeData = null;
                var url = "/api/v2/cmdb/resources/items";
                var option = {
                    "where": [{
                        "terms": [{
                            "field": "resource_id",
                            "operator": "eq",
                            "value": resource_id
                        }]
                    }]
                };
                $.ajax({
                    url: url,
                    type: "POST",
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify(option),
                    async: false,
                    processData: false,
                    success: function (response) {
                        if (response.error_code == "00" && response.data.resource_count == 1) {
                            nodeData = response.data.resources[0].attributes
                        }
                    },
                    error: function (data) {

                    }
                });
                return nodeData;
            },
            selectNode: function (resourceId) {
                this.$refs.linktree.selectNode(resourceId);
                var node = this.$refs.linktree.getNode(resourceId);
                if(node){
                    switchLinkTreeNode(node);
                }
            },
            nextLinkTreeNode: function (resourceId) {
                var nextNode = this.$refs.linktree.selectNextNode(resourceId);
                if (nextNode) {
                    switchLinkTreeNode(nextNode);
                }
            },
            changeLinkNodeName: function (resourceId, newName) { //修改设备名字时修改板卡名字，目前逻辑不严密
                this.$refs.linktree.changeNodeName(resourceId, newName);
            },
            prevLinkTreeNode: function (resourceId) {
                var prevNode = this.$refs.linktree.selectPreNode(resourceId);
                if (prevNode) {
                    switchLinkTreeNode(prevNode);
                }
            },
            addLinkTreeNode: function (nodeData, autoSelected) {
                var linkTree = this.$refs.linktree;
                linkTree.addCallback(nodeData);
                if (autoSelected) {
                    switchLinkTreeNode(nodeData);
                    //选择项为新增连接
                    setTimeout(function () {
                        linkTree.selectNode(nodeData.resource_id);
                    }, 2000);
                }
            },
            updateLinkTreeNode: function (nodeData, autoSelected) {
                var linkTree = this.$refs.linktree;
                if (autoSelected) {
                    //选择项为更新连接参数
                    setTimeout(function () {
                        linkTree.selectNode(nodeData.resource_id);
                    }, 1000);
                }
            },
            addBoardCallback: function (data) {
                this.$refs.linktree.addBoardCallback(data);
            },
            removeBoardCallback: function (resourceId) {
                this.$refs.linktree.removeBoardCallback(resourceId);
            },
            _getLinkTreeSelectedNode: function () {
                var linkTree = this.$refs.linktree;
                var nodes = linkTree.treeObj.getSelectedNodes();
                if (typeof nodes.length === 'number' && nodes.length > 0) {
                    return nodes[0];
                }

                return null;
            },
            //刷新当前设备树展开的节点
            refreshLinkTreeNodes: function (event) {
                var linkTree = this.$refs.linktree;
                linkTree.refreshLinkTree();
                if(event){
                    event.stopPropagation();
                }
            },
            // toNode: function (rids, id) {
            //     if (id && rids) {
            //         var spaceTree = this.$refs.spacetree;
            //         if (spaceTree && spaceTree.treeObj) {
            //             var count = 0;
            //             expandNodes();
            //             function expandNodes() {
            //                 var lv2 = spaceTree.treeObj.getNodeByParam("resource_id", rids[count]);
            //                 if (lv2) {
            //                     spaceTree.treeObj.expandNode(lv2, true);
            //                     count++;
            //                     if (count < rids.length) {
            //                         setTimeout(function () {
            //                             expandNodes();
            //                         }, lv2.zAsync ? 40 : 400);
            //                     } else if (count == rids.length) {
            //                         setTimeout(function () {
            //                             var node = spaceTree.treeObj.getNodeByParam("resource_id", id);
            //                             if (node.isParent) {
            //                                 spaceTree.treeObj.expandNode(node, false, false, true);
            //                             }
            //                             spaceTree.treeObj.selectNode(node);
            //                         }, 400)
            //                     }
            //                 }
            //             }
            //         }
            //     }
            // }
            // test:function () {
            //     this.$refs.spacetree.addNode('project_root', {resource_id: '12_3',ci_type: 2, name: 'testnode', space_type: 2})
            // },
            // test2:function () {
            //     this.$refs.spacetree.removeNode('12_3')
            // },
            // test3:function () {
            //     this.$refs.spacetree.changeNodeName(null, 'aaaa');
            // }
        },
        events: {
            'LINK-TREE-OPEN-URL': function (url) {
                var id = new Date().getTime + Math.ceil(Math.random() * 100000);
                url = url + '&id=' + id;
                this.changeMainContentUrl(url);
            }
        }
    });

    function getMousePosition() {
        var right_content = window.frames[1];
        var evt = window.event;
        var cls = evt.target.getAttribute("class");
        if (cls != 'editCanvas') {
            return null;
        }
        var dropX = evt.offsetX - 40;
        var dropY = evt.offsetY - 100;
        if (!dropX && !dropY) {
            dropX = evt.layerX - 40;
            dropY = evt.layerY - 100;
        }
        dropX -= right_content.g2d.tx();
        dropY -= right_content.g2d.ty();
        return {x: dropX, y: dropY};
    }

    function parseTemplateType(templateType) {
        var result = 0;
        if (templateType) {
            if (templateType.indexOf("0_0_") == 0) {
                result = 0;
            } else if (templateType.indexOf("1_0_") == 0) {
                result = 1;
            } else if (templateType.indexOf("0_1_") == 0) {
                result = 2;
            } else if (templateType.indexOf("1_1_") == 0) {
                result = 3;
            }
        }
        return result;
    }

    function getUrl(path, params) {
        var tmpUrl = [];
        if (typeof params === 'object') {
            for (var paramName in params) {
                tmpUrl.push('&', paramName, '=', encodeURIComponent(params[paramName] ? params[paramName].toString() : ""));
            }
            tmpUrl.shift();
            tmpUrl.unshift('?');
        }

        tmpUrl.unshift(path);
        return tmpUrl.join('');
    }

    function switchLinkTreeNode(treeNode) {
        var id = new Date().getTime + Math.ceil(Math.random() * 100000);
        var url = "";
        switch (true){
            case treeNode.resource_id == "link_root":
                // 根节点或者设备
                url = getUrl('../link_edit_child_AU/link_edit_child.html', {id: id, resource_id: treeNode.resource_id});
                break;
            case treeNode.config_id && (treeNode.resource_id == treeNode.config_id):
                // 特殊的服务节点（前端自己生成的）
                url = getUrl('../link_root_service/link_root_service.html', {id: id, config_id: treeNode.config_id});
                break;
            case (treeNode.ci_type == 5 && treeNode.resource_id.indexOf("0") != 0):
                // 子系统空间
                url = getUrl('../link_edit_AU/link_edit.html', {id: id, isEdit: true, resource_id: treeNode.resource_id});
                break;
            case treeNode.hasOwnProperty("ci_type") && treeNode.ci_type != '3' && treeNode.ci_type != '6' && treeNode.ci_type != 5:
                // 非空间、测点、页面、分组节点
                url = getUrl('../link_edit_AU/link_edit.html', {id: id, isEdit: true, resource_id: treeNode.resource_id, hasDelete: 1, is_collect: treeNode.is_collect});
                break;
        }
        vm.$refs.rightpanel.changeContentSrc(url);
    }

    function showErrMoveMsg(errMsg) {
        simpleDialog.showBox({
            boxType: 'error',//取值范围为：['ok', 'warn', 'confirm', 'error']
            time: 2000,
            text: errMsg
        });
    }

    // 获取产品信息
    function getProductInfo() {
        var x_product = "";
        $.ajax({
            url: ctx + "/api/v2/system/info/env.js",
            type: 'GET',
            async: false,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function (info) {
                x_product = info.match(/PRODUCT:'(.+)',/);
                if (x_product && x_product.length > 1) {
                    x_product = x_product[1];
                } else {
                    x_product = "gu";
                }
            },
            error: function (json, textStatus) {
                x_product = "gu";
            }
        });
        return x_product;
    }

    function onClickTreeNode(event, treeId, treeNode, flag) {
        clearTimeout(timer);
        timer = setTimeout(function () {
            loading.stopLoading();
            $("#common_iframe").show();
            $("#ht_iframe").hide();
            loading.init({
                target: '.right-panel'
            });

            clearXEditorContext();
            switchSpaceTreeNode(treeNode);
        }, 200);
    }

    function clearXEditorContext() {
        if (window.frames && window.frames[1] && window.frames[1].xeditor) {
            window.frames[1].xeditor && window.frames[1].xeditor.resetContext && window.frames[1].xeditor.resetContext();
        }
    }

    window.checkLeaveSafety = function (callback) {
        if (window.frames && window.frames[1] && window.frames[1].xeditor && window.frames[1].xeditor.leaveSafely) {
            window.frames[1].xeditor.leaveSafely(alertDialog, i18n, function () {
                if (callback) {
                    window.frames[1].xeditor && window.frames[1].xeditor.resetContext && window.frames[1].xeditor.resetContext();
                    callback();
                }
            });
        } else if (callback) {
            callback();
        }
    };
    window.onresize = function () {
        var height = $(".left-panel").height() - 32 * 3;
        $('.content', $("#accordion")).css('height', height);
    };
    $(document).on('mouseleave', function (e) {
        $(document).trigger('mouseup');
    });
} , function(err){
    console.log("err");
});