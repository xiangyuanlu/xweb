/**
 * Created by wangyuanyi on 2017/3/7.
 */
//节点名称的长度限制在20字符之内。
function getNodeLimitName(treeNode) {
    var treeNodeName = null;
    if (treeNode) {
        if (treeNode.title) {
            treeNodeName = treeNode.title;
        } else {
            treeNodeName = treeNode.name;
        }
    }
    return treeNodeName;
}
//获取完整的节点名称
function getAllName(treeNode) {
    return treeNode.resource_id + ":" + treeNode.name;
}
//根据测点类型（参数，控制，状态）替换不同图标
function addNodeIcon(treeNode) {
    var treeNodeIcon = null;
    if (treeNode && (treeNode.ci_type == '3') && treeNode.spot_type) {
        //spot_type：1,2,3,4,5 对于参数，状态，控制，告警和配置
        if (treeNode.spot_type == '1') {
            treeNodeIcon = "/images/treeicon/param.png";
        } else if (treeNode.spot_type == '2') {
            treeNodeIcon = "/images/treeicon/status.png";
        } else if (treeNode.spot_type == '3') {
            treeNodeIcon = "/images/treeicon/control.png";
        } else if (treeNode.spot_type == '4') {
            treeNodeIcon = "/images/treeicon/break.svg";
        } else {
            treeNodeIcon = treeNode.icon;
        }
    } else {
        treeNodeIcon = treeNode.icon;
    }
    return treeNodeIcon;
}
//修改的名称的节点展示
function getChangeNode(treeNode, name) {
    if (treeNode && name) {
        //区域
        if (treeNode.ci_type == '5') {
            treeNode.name = treeNode.resource_id + ":" + name;
            treeNode.title = treeNode.resource_id + ":" + name;
        }
        //设备
        else if (treeNode.ci_type == '2') {
            treeNode.name = treeNode.resource_id + ":" + name;
            treeNode.title = treeNode.resource_id + ":" + name;
        }
        //测点
        else if (treeNode.ci_type == '3') {
            //V6导入测点
            if (treeNode.resource_id.indexOf('S0E') >= 0) {
                treeNode.name = treeNode.resource_id + ":" + name;
                treeNode.title = treeNode.resource_id + ":" + name;
            } else {
                // 1、resource_id不以 0 开头（子系统测点），截取测点方式为：resource_id - org_pid; 2、本系统测点（以 0 开头），截取测点方式：resource_id - parent_id
                if (treeNode.resource_id.indexOf('0') != 0) {
                    var ss = treeNode.resource_id.substring(treeNode.org_pid ? treeNode.org_pid.length : 0, treeNode.resource_id.length);
                } else {
                    var ss = treeNode.resource_id.substring(treeNode.parent_id ? treeNode.parent_id.length : 0, treeNode.resource_id.length);
                }
                ss = ss.replace('_', '');
                treeNode.name = ss + ":" + name;
                treeNode.title = ss + ":" + name;
            }
        }
        //根节点
        else if (treeNode.ci_type == '1') {
            treeNode.name = name;
            treeNode.title = name;
        } else {
            treeNode.name = treeNode.resource_id + ":" + name;
            treeNode.title = treeNode.resource_id + ":" + name;
        }
        return treeNode;
    } else {
        return treeNode;
    }
}
//自定义节点名称展示
function getNodeName(treeNode) {
    if (treeNode) {
        var treeNodeName = null;
        //区域
        if (treeNode.ci_type == '5') {
            if (treeNode.title) {
                treeNodeName = treeNode.resource_id + ":" + treeNode.title;
            } else {
                treeNodeName = treeNode.resource_id + ":" + treeNode.name;
            }
        }
        //设备
        else if (treeNode.ci_type == '2') {
            if (treeNode.title) {
                treeNodeName = treeNode.resource_id + ":" + treeNode.title;
            } else {
                treeNodeName = treeNode.resource_id + ":" + treeNode.name;
            }
        }
        //测点
        else if (treeNode.ci_type == '3') {
            var ss = "";
            if (treeNode.resource_id.indexOf("0_0") == 0) {
                //本系统根节点resource_id规则更改（根节点下测点以0_0打头）
                ss = treeNode.resource_id.substring(3, treeNode.resource_id.length);
            } else if (treeNode.parent_id && treeNode.parent_id.indexOf('_') == -1) {
                //连接视图中如果测点为子系统根节点下的测点，则展示该测点的resource_id + name（这里是由于根节点的特殊性--根节点命名规则是以0_0打头，方便工程人员查看）
                ss = '_' + treeNode.resource_id;
            } else {
                // 1、resource_id不以 0 开头（子系统测点），截取测点方式为：resource_id - org_pid; 2、本系统测点（以 0 开头），截取测点方式：resource_id - parent_id
                if (treeNode.resource_id.indexOf('0_') > 0) {
                    if (treeNode.org_pid) {
                        ss = treeNode.resource_id.substring(treeNode.org_pid.length, treeNode.resource_id.length);
                    } else if (treeNode.parent_id) {
                        ss = treeNode.resource_id.substring(treeNode.parent_id.length, treeNode.resource_id.length);
                    } else {
                        ss = treeNode.resource_id.substring(0, treeNode.resource_id.length);
                    }
                } else {
                    ss = treeNode.resource_id.substring(treeNode.parent_id ? treeNode.parent_id.length : 0, treeNode.resource_id.length);
                }
            }
            // ss = ss.replace('_', '');
            if (treeNode.title) {
                treeNodeName = ss + ":" + treeNode.title;
            } else {
                treeNodeName = ss + ":" + treeNode.name;
            }
        }
        //连接
        else if (treeNode.ci_type == '7') {
            if (treeNode.title) {
                if (treeNode.title.indexOf(treeNode.resource_id + ":") == 0) {
                    treeNodeName = treeNode.resource_id + ":" + treeNode.title.replace(treeNode.resource_id + ":", "");
                } else {
                    treeNodeName = treeNode.resource_id + ":" + treeNode.title;
                }
            } else {
                if (treeNode.name && treeNode.name.indexOf(treeNode.resource_id + ":") == 0) {
                    treeNodeName = treeNode.resource_id + ":" + treeNode.name.replace(treeNode.resource_id + ":", "");
                } else {
                    treeNodeName = treeNode.resource_id + ":" + treeNode.name;
                }
            }
        }
        //页面
        else if (treeNode.ci_type == '6') {
            if (treeNode.title) {
                treeNodeName = treeNode.resource_id + ":" + treeNode.title.replace(treeNode.resource_id + ":", "");
            } else {
                treeNodeName = treeNode.resource_id + ":" + treeNode.name.replace(treeNode.resource_id + ":", "");
            }
        } else {
            if (treeNode.title) {
                treeNodeName = treeNode.title;
            } else {
                treeNodeName = treeNode.name;
            }
        }
        return treeNodeName;
    } else {
        return null;
    }
}
//自定义排序方式
compareInt = function (l, r) {
    if (parseInt(l) < parseInt(r)) {
        return -1;
    }
    else if (parseInt(l) > parseInt(r)) {
        return 1;
    }

    return 0;
}
//空间节点排序
sortSpaces = function (spaces) {
    if (spaces.length < 2) {
        return spaces;
    }
    var orderFlag = false;
    if (spaces && spaces.length > 0) {
        for (var i = 0; i < spaces.length; i++) {
            if (spaces[i].hasOwnProperty('order_num')) {
                orderFlag = true;
                break;
            }
        }
    }
    if (orderFlag) {
        return spaces;
    } else {
        var charReg = /[a-zA-Z]+/;
        //递归比较
        this.compareWay = function (lname, rname) {
            if (lname.charAt(0) == rname.charAt(0)) {
                var childlname = lname.replace(lname.charAt(0), '');
                var childrname = rname.replace(rname.charAt(0), '');
                if (childlname == '') {
                    return -1;
                } else if (childrname == '') {
                    return 1;
                } else {
                    return sortResult(childlname, childrname);
                }
            } else {
                return lname.charAt(0).localeCompare(rname.charAt(0), ['zh-Hans-CN-u-co-pinyin']);
            }
        };
        this.sortResult = function (lname, rname) {
            //数字开头优先
            if (!isNaN(parseInt(lname))) {
                if (!isNaN(parseInt(rname))) {
                    //数字开头递归比较子项
                    if (parseInt(lname) == parseInt(rname)) {
                        var childlname = lname.replace(lname.charAt(0), '');
                        var childrname = rname.replace(rname.charAt(0), '');
                        if (childlname == '') {
                            return -1;
                        } else if (childrname == '') {
                            return 1;
                        } else {
                            return sortResult(childlname, childrname);
                        }
                    } else {
                        //处理存在"-"和"+"的情况，把"-"和"+"当做字符，不为正负号。
                        if (lname.charAt(0) == '-' || lname.charAt(0) == '+') {
                            if (rname.charAt(0) == '-' || rname.charAt(0) == '+') {
                                return compareWay(lname, rname);
                            } else {
                                return 1;
                            }
                        } else {
                            return compareInt(parseInt(lname), parseInt(rname));
                        }
                    }
                } else {
                    return -1;
                }
            } else if (lname.search(charReg) == 0) {
                if (!isNaN(parseInt(rname))) {
                    return 1;
                }
                //字母开头递归比较子项
                if (rname.search(charReg) == 0) {
                    return compareWay(lname, rname);
                } else {
                    return -1;
                }
            } else {
                if (!isNaN(parseInt(rname))) {
                    return 1;
                } else if (rname.search(charReg) == 0) {
                    return 1;
                } else {
                    //非数字和字母开头的递归比较子项
                    return compareWay(lname, rname);
                }
            }
        };
        return spaces.sort(function (l, r) {
            if (l.name == undefined) {
                return -1;
            } else if (r.name == undefined) {
                return 1;
            } else {
                return sortResult(l.name, r.name);
            }
        });
    }
}
// 根据测点id排序, 板卡连接上的测点先通过类型排序
sortSpots = function (spots) {
    if (spots.length < 2) {
        return spots;
    }
    var orderFlag = false;
    if (spots && spots.length > 0) {
        for (var i = 0; i < spots.length; i++) {
            if (spots[i].attributes && spots[i].attributes.hasOwnProperty('order_num')) {
                orderFlag = true;
                break;
            }
        }
    }
    if (orderFlag) {
        return spots;
    } else {
        return spots.sort(function (l, r) {
            var lid = l.resource_id.split('_');
            var rid = r.resource_id.split('_');
            lid = lid.length > 2 ? lid.slice(2).join('_') : lid[lid.length - 1].replace('S0E', '');
            rid = rid.length > 2 ? rid.slice(2).join('_') : rid[rid.length - 1].replace('S0E', '');

            var ltpos = lid.search(/[ADdS]/);
            var rtpos = rid.search(/[ADdS]/);
            if (ltpos != -1 || ltpos != -1) {
                var ltype = ltpos != -1 ? lid.match(/[ADdS]/)[0] : '';
                var rtype = rtpos != -1 ? rid.match(/[ADdS]/)[0] : '';
                if (ltype.localeCompare(rtype) != 0) {
                    return ltype.localeCompare(rtype);
                }

                lid = lid.replace(/[ADdS]/, '');
                rid = rid.replace(/[ADdS]/, '');
            }

            lid = lid.split('_');
            rid = rid.split('_');
            var len = lid.length > rid.length ? rid.length : lid.length;
            for (var i = 0; i < len; i++) {
                if (compareInt(lid[i], rid[i]) != 0) {
                    return compareInt(lid[i], rid[i]);
                }
            }

            return compareInt(lid.length, rid.length);
        })
    }
}

// 测点排序处理, 其他类型不处理
sortNodes = function (nodes) {
    var orderFlag = false;
    if (nodes && nodes.length > 0) {
        for (var i = 0; i < nodes.length; i++) {
            if (nodes[i].hasOwnProperty('order_num')) {
                orderFlag = true;
                break;
            }
        }
    }
    if (orderFlag) {
        return nodes;
    } else {
        var spaces = nodes.filter(function (item) {
            return item.ci_type === '5';
        });
        if (spaces != undefined) {
            spaces = sortSpaces(spaces);
        }
        var devices = nodes.filter(function (item) {
            return item.ci_type === '2';
        });
        if (devices != undefined) {
            devices = sortSpaces(devices);
        }
        var simulatorSpots = nodes.filter(function (item) {
            if (item.ci_type === '3') {
                return item.spot_type == '1';
            }
        });
        if (simulatorSpots != undefined) {
            simulatorSpots = sortSpots(simulatorSpots);
        }
        var statusSpots = nodes.filter(function (item) {
            if (item.ci_type === '3') {
                return item.spot_type == '2';
            }
        });
        if (statusSpots != undefined) {
            statusSpots = sortSpots(statusSpots);
        }
        var setSpots = nodes.filter(function (item) {
            if (item.ci_type === '3') {
                return item.spot_type == '3';
            }
        });
        if (setSpots != undefined) {
            setSpots = sortSpots(setSpots);
        }
        var spots = nodes.filter(function (item) {
            if (item.ci_type === '3') {
                return (item.spot_type != '1' && item.spot_type != '2' && item.spot_type != '3');
            }
        });
        if (spots != undefined) {
            spots = sortSpots(spots);
        }
        var boards = nodes.filter(function (item) {
            return item.ci_type === '7';
        })
        if (boards != undefined) {
            boards = sortSpaces(boards);
        }
        var page = nodes.filter(function (item) {
            return item.ci_type === '6';
        })
        var root = nodes.filter(function (item) {
            return item.ci_type === '1';
        })
        //连接树根节点的ci_type为0
        var linkroot = nodes.filter(function (item) {
            return item.ci_type === '0';
        })
        return linkroot.concat(root.concat(boards.concat(spaces.concat(devices.concat(page.concat(simulatorSpots.concat(statusSpots.concat(setSpots.concat(spots)))))))));
    }
}