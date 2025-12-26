define([
    'vue',
    'jquery',
    'zTree',
    'i18n!page/engineering/nls/vars',
    'js/ht/util/xeditor.Const',
    'css!js/ht/css/xeditor.css',
    'page/engineering/components/linkTree',
], function (Vue, $, zTree, i18n, _, _, LinkTree) {
    Vue.component('xv-link-tree', function (resolve, reject) {
        var linkTree = new LinkTree('xb_linktree', {});
        linkTree.init(function (data) {
            resolve({
                template: '<div id="xb_linktree" class="xv-link-tree"><div class="search-box"><input type="text" id="search-value" placeholder="'+ i18n.linkPlaceHolder+'" v-model="searchKey" @keyup.enter="searchDeviceEvent"> <i class="fa fa-search" id="searchBtn" title="'+ i18n.linkPlaceHolder +'" @click="searchDeviceEvent"></i> </div><ul id="link_tree" class="ztree"></ul></div>',
                data: function () {
                    return {
                        treeObj: null,
                        linkTreeObj: null,
                        searchKey: ''
                    }
                },
                ready: function () {
                    var self = this;
                    this.linkTreeObj = linkTree;
                    this.treeObj = linkTree.createLinkTree(data);
                    linkTree.options.openWindow = function (url) {
                        if (!window.disabledOpenWindow) {
                            self.$dispatch('LINK-TREE-OPEN-URL', url);
                        }
                        window.disabledOpenWindow = false;
                    }
                },
                methods: {
                    selectNextNode: function (currentResourceId) {
                        var node = this.getNode(currentResourceId);
                        if (node) {
                            var nextNode = node.getNextNode();
                            if (nextNode) {
                                this.treeObj.selectNode(nextNode);
                                return nextNode;
                            }
                        }

                        return null;
                    },
                    selectPreNode: function (currentResourceId) {
                        var node = this.getNode(currentResourceId);
                        if (node) {
                            var preNode = node.getPreNode();
                            if (preNode) {
                                this.treeObj.selectNode(preNode);
                                return preNode;
                            }
                        }

                        return null;
                    },
                    getNode: function (resourceId) {
                        var node = null;
                        if (typeof resourceId === 'string') {
                            node = this.treeObj.getNodeByParam("resource_id", resourceId);
                        }

                        if (!node) {
                            var nodes = this.treeObj.getSelectedNodes();
                            if (nodes.length > 0) {
                                node = nodes[0];
                            }
                        }

                        return node;
                    },
                    getTreeObj: function(){
                        return this.treeObj;
                    },
                    getSelectedNodes: function () {
                        return this.treeObj.getSelectedNodes();
                    },
                    addCallback: function (data) {
                        linkTree.addCallback(data);
                    },
                    addBoard: function (data) {
                        linkTree.addBoard(data);
                    },
                    addBoardCallback: function (data) {
                        linkTree.addBoardCallback(data);
                    },
                    removeBoardCallback: function (resourceId) {
                        linkTree.removeBoardCallback(resourceId);
                    },
                    selectNode: function (resourceId) {
                        var node = this.getNode(resourceId);
                        this.treeObj.selectNode(node);
                    },
                    changeNodeName: function(resourceId,newName){
                        var node = this.getNode(resourceId);
                        if(node){
                            node.name = newName;
                            node.title = newName;
                            node.name = getNodeLimitName(node);
                            this.treeObj.updateNode(node);
                        }
                    },
                    refreshLinkTree: function(){
                        this.treeObj = linkTree.refreshLinkTree();
                    },
                    searchDeviceEvent: function(){
                        linkTree.showTreeBySearch(this.searchKey);
                    }
                }
            });
        });
    });


}, function(err){
    console.log("err", err);
});