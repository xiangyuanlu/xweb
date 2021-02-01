/**
 * Created by caijinguo on 2016/5/5.
 */
require(['jquery','tab','i18n!page/link_edit_child_AU/nls/vars', 'simple_dialog', 'alert_dialog'], function($, tab, vars, simpleDialog, alertDialog){
    var url = decodeURIComponent(window.location.href);//父窗口地址
    var resource_id = getQueryString(url,"resource_id");
    var DELETE_DEVICE_URL = "/api/v3/project/device/delete?resource_id=";
    /*解析url获取对应的参数*/
    function getQueryString(url,key) {
        var reValue = "";
        var ind = url.indexOf("?");
        if (ind > 0) {
            var tmp = url.substr(ind + 1).split("&");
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
        }
        return reValue;
    }
    //创建tab
    if(resource_id && resource_id == "project_root"){
        var param = {
            tabNames : [vars.linkInfo],
            tabContent : [
                {
                    contentType : "url",
                    content :'../link_root_info/link_root_info.html'
                }
            ],
            parentsDiv :".p-tab-box",//必填
            tabDirection : "cross" //标签方向，cross横向（默认），column纵
            //tabSkin: ,//皮肤
        };
    }else if(resource_id && resource_id.indexOf("0_") == 0){
        //以0_打头的是本系统设备，本系统设备tag为实时值、调试连接
        var param = {
            tabNames : [vars.ssz,vars.tslj],
            tabContent : [
                {
                    contentType : "url",
                    content :'../link_spot_AU/link_spot.html?resource_id='+resource_id
                },
                {
                    contentType : "url",
                    content : '../link_test_AU/link_test.html?resource_id='+resource_id
                }
            ],
            parentsDiv :".p-tab-box",//必填
            tabDirection : "cross" //标签方向，cross横向（默认），column纵
            //tabSkin: ,//皮肤
        };
    }else{
        //非0_打头的为子系统导入的设备，只显示实时值tag
        var param = {
            tabNames : [vars.ssz],
            tabContent : [
                {
                    contentType : "url",
                    content :'../link_spot_AU/link_spot.html?resource_id='+resource_id
                }
            ],
            parentsDiv :".p-tab-box",//必填
            tabDirection : "cross" //标签方向，cross横向（默认），column纵
            //tabSkin: ,//皮肤
        };
    }
    new tab(param);
    $(".pointButton").appendTo($(".c-tab__title"));
    $(".c-tab__title").css("height","50px");

    $(".toTop").click(function(){
        parent.vm.prevLinkTreeNode();
    });

    $(".toBottom").click(function(){
        parent.vm.nextLinkTreeNode();
    });

    $(".mainDiv_tab").css("border","0");
    $("#delDevice").text(vars.delDevice);
    $("#createDevice").text(vars.createDevice);
    $("#createDevice").click(function(){
        parent.vm.changeMainContentUrl("../equip_add/equip_add.html?parent_id=project_root");
    });

    function delDevice (resource_id) {
        var ret;
        $.ajax({
            url: DELETE_DEVICE_URL + resource_id,
            type: "DELETE",
            async: false, // 同步删除，避免采集器性能撑不住
            success: function (data) {
                if (data.error_code == "00") {
                    ret = 1;
                }else{
                    simpleDialog.error(data.error_msg);
                }
            },
            error: function () {
                simpleDialog.error(vars.operateFailed);
            }
        });
        return ret;
    }

    $('#delDevice'). on('click', function (e) {
        var selectedIds = ($(this).attr('ids') || '').split('^');
        if (!$(this).attr('ids') || selectedIds.length < 1) {
            simpleDialog.warning(vars.mustChoose);
        }

        alertDialog.confirmBox({
            title: vars.prompt,
            detail: vars.deleteContent, //显示的提示信息，可以传入html字符串
            confirm: vars.confirm, //确认按钮文本默认确定
            cancel: vars.cancel, //取消按钮文本默认不展示
            confirmFn: function confirmFn() {
                return;
                var ret;
                selectedIds.map(function (id) {
                    ret = delDevice(id)
                });
                parent.parent &&  parent.parent.vm && parent.vm.refreshLinkTreeNodes();
            }
        });
        
    });

    // 监听来源描述
    // postMessage from link_root_info.js (code line 297 && 308  ==> to Check )
    window.addEventListener('message', function(e) {
        // console.log(e)
        if (e.data) {
            var data = JSON.parse(e.data);

            if (data.deviceNumber != undefined) {
                $('.showDataInfo .d').text(vars.deviceNum + " : " + data.deviceNumber)
            }

            if (data.spotNumber != undefined) {
                $('.showDataInfo .s').text(vars.spotNum + " : " + data.spotNumber)
            }
        }
        $('.showDataInfo').show()

    }, false);
});