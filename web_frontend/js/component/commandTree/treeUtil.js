var treeUtil = (function () {
    var iconPathPrefix = '/imgs/';
    var browserLang = navigator.browserLanguage ? navigator.browserLanguage : navigator.language;
    var en_us = browserLang.indexOf('zh') === -1;
    var vars = {};
    if (en_us) {
        vars = {
            allCommand: "All",
            command: "Command"
        };
    } else {
        vars = {
            allCommand: "全部",
            command: "命令"
        };
    }
    var nodesData = [];
    return {
        addIcon: function (node) {
            if (node.ciType) {
                switch (node.ciType) {
                    case "5":
                        var spaceType = node.spaceType;
                        node.icon = [iconPathPrefix, "5_", spaceType, ".png"].join("");
                        break;
                    case "2":
                        node.icon = [iconPathPrefix, node.ciType, ".png"].join("");
                        break;
                    default:
                        node.icon = [iconPathPrefix, "1.png"].join("");
                        break;
                }
            }
        },
        dataFilter: function (treeId, parentNode, childNodes) {
            var nodes = [];
            if (!!childNodes) {
                for (var i in childNodes) {
                    var node = childNodes[i];
                    if (node.ciType == "5" || node.ciType == "1") {
                        node.isParent = true;
                        node.nocheck = true;
                        treeUtil.addIcon(node);
                        nodes.push(node);
                    } else if (node.ciType == "2") {
                        treeUtil.addIcon(node);
                        nodes.push(node);
                    }
                }
            }
            return nodes;
        },
        getTree: function (board_type, url ,commands) {
            if (!board_type) {
                return [];   
            }
            if (!url) {
                url = "/api/v2/driver/debug?debug_id=" + board_type;
            } else {
                url = url + "?debug_id=" + board_type;
            }
            var nodes = new Array();
            var treeData = commands;
            if (!treeData) {
                return
            }
            nodes.push({
                id: "root",
                name: vars.allCommand,
                title: vars.allCommand,
                open: true,
                pid: 'parent'
            });
            if (Array.isArray(commands)) {
                commands.forEach((item) => {
                    const node = {id: item.id, pid: 'root', name: item.desc, resource: JSON.parse(JSON.stringify(item))};
                    nodes.push( node );
                    const spots = item.spots && item.spots.length ? item.spots : [];
                    spots.forEach((spot, i) => {
                        nodes.push({id: spot + '__' + i, pid: node.id, name: spot, nocheck: true}) ;
                    });
                });
            }
            nodesData = nodes;
            return nodes;
        },
        getTreeData: function (board_type, url) {
            if (!board_type) {
                return [];
            }
            if (!url) {
                url = "/api/v2/driver/debug?debug_id=" + board_type;
            } else {
                url = url + "?debug_id=" + board_type;
            }
            var nodes = new Array();
            nodesData = [];
            $.ajax({
                url: url,
                type: "GET",
                contentType: "*/*;charset=UTF-8",
                async: false,
                processData: false,
                success: function (data) {
                    if (data.error_code == "00") {
                        // 规整树数据
                        var treeData = data.data.commands;
                        if (!treeData) {
                            return
                        }
                        nodes.push({
                            id: "root",
                            name: vars.allCommand,
                            title: vars.allCommand,
                            open: true
                        });
                        for (var i in treeData) {
                            nodes.push({
                                id: "c_" + treeData[i].id,
                                title: treeData[i].desc,
                                parent_id: "root",
                                name: treeData[i].desc
                            });
                            for (var j in treeData[i].spots) {
                                nodes.push({
                                    id: "c_" + treeData[i].id + "_" + treeData[i].spots[j].id,
                                    parent_id: "c_" + treeData[i].id,
                                    name: treeData[i].spots[j].desc,
                                    title: treeData[i].spots[j].desc,
                                    location: vars.allCommand + '/' + treeData[i].desc,
                                    nocheck: true
                                });
                                nodesData.push({
                                    id: "c_" + treeData[i].id + "_" + treeData[i].spots[j].id,
                                    parent_id: "c_" + treeData[i].id,
                                    name: treeData[i].spots[j].desc,
                                    title: treeData[i].spots[j].desc,
                                    location: vars.allCommand + '/' + treeData[i].desc,
                                    nocheck: true
                                });
                            }
                        }

                    }
                },
                error: function () {

                }
            });
            return nodes;
        },
        getCTreeDefaultSetting: function (board_type, url ,commands) {
            var _self = this;
            return {
                treeSetting: {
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
                            idKey: "id",
                            pIdKey: "pid"
                        }
                    },
                    key: {
                        check: "checked",
                        chkboxType: {"Y": "ps", "N": "ps"}
                    }
                },
                nodes: _self.getTree(board_type, url ,commands),
                searchSetting: {
                    async: {
                        enable: false,
                        filterMethod: _self.filterArray
                    }
                }
            }
        },
        filterArray: function (val) {
            var searchResult = [];
            for (var i in nodesData) {
                if (nodesData[i].name.toLowerCase().search(val.toLowerCase()) >= 0) {
                    searchResult.push({
                        name: nodesData[i].name,
                        locationName: nodesData[i].location,
                        id: nodesData[i].id,
                        location: nodesData[i].location
                    });
                }
            }
            return searchResult;
        }
    }
})();