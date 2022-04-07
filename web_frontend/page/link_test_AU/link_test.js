/**
 * Created by caijinguo on 2016/5/5.
 */
require(['jquery', 'i18n!page/link_test_AU/nls/vars','fetch','vue','underscore', 'alert_dialog'], function($,vars,fetch,Vue,_,AlertDialog) {

    var GET_DEVICE_INFO = "/api/v3/xboard/device/info?resource_id="; // 获取设备信息(采集)
    var DEBUG_URL = "/api/v3/project/device/debug?resource_id=";

    function language(vars) {
        var _vars = $("[data-i18n]");
        for(var i =0;i<_vars.length;i++){
            var key = $(_vars[i]).attr("data-i18n");
            $(_vars[i]).text(vars[key]);
        }
    }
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
    function Fetch(url, option) {
        return fetch(url, option)
            .then(function(response) {
                if (response.ok) {
                    return response.json();
                } else {
                    var error = new Error(response.statusText);
                    error.response = response;
                    throw error;
                }
            })
            .catch(function (error) {
                return console.error(error);
            });
    }
    function init() {
        language(vars);
        if (getCollectStatus() == 1) {
            registerEvent();
        }
        else {
            $(".p-link-test-start").toggleClass("btn-disabled");
            $(".p-link-test-clear").toggleClass("btn-disabled");
            $(".p-link-test-output").toggleClass("btn-disabled");
        }
    }
    var url = decodeURIComponent(window.location.href);//父窗口地址
    var resource_id = getQueryString(url,"resource_id");
    var commands = [];
    var debug_id ,
        top = 398;//最后一个列表项离顶部的位置
    var ctx = interface_base_path;
    Vue.component('loading', {
        template: '<div class="loading" v-show="show" transition="loading">\
                        <div>\
                            <span v-for="i in 8"></span>\
                        </div>\
                    </div>',
        props: {
            show: {
                type: Boolean,
                required: true,
                twoWay: true
            }
        }
    });
    var vm = new Vue({
        el:".p-link-test",
        data: {
            i18n: vars,
            isLoading:false,
            commands: [],
            counter:0
        },
        computed: {
            leaveTimes : function () {
                return (100 - this.counter) > 0 ? (100 - this.counter) : vars.ytz ;
            }
        },
        methods: {

        },
        ready: function() {
        },
        compiled : function () {
        }
    });
    Vue.config.debug = true;
    window.vm  = vm;
    // function getDebugId(resource_id) {
    //     return Fetch(DEBUG_URL + resource_id, {
    //         method: 'GET',
    //         credentials:'include'
    //     }).then(function(json) {
    //         if(json.data =="-1"){
    //             AlertDialog.confirmBox({
    //                 title: vars.ts,//配置title内容，默认值为：确认框
    //                 detail: vars.sb,//显示的提示信息，可以传入html字符串
    //                 confirm: vars.qd,//确认按钮文本默认确定
    //                 cancel: ''//取消按钮文本默认不展示
    //                 //confirmFn: //确认事件需执行的函数
    //                 //cancelFn: //取消事件需执行的函数
    //             });
    //             $(".p-link-test-start").attr("data-status", "1");
    //             $(".p-link-test-start").text(vars.qdts);
    //             return;
    //         }else {
    //             debug_id = json.data.debug_id;
    //             return {
    //                 resource_id: resource_id,
    //                 debug_id: debug_id
    //             };
    //         }
    //     })
    // }
    // function handleTestData(data) {
    //     if(stopFlag && vm.leaveTimes >0){
    //         getTestData(data).then(
    //             function (items) {
    //                 if (items.data.commands.length > 0) commands.push(items.data.commands);
    //                 vm.commands = _.flatten(commands);
    //                 vm.isLoading = true;
    //                 vm.counter++;
    //                 setTimeout(function(){
    //                     handleTestData(data);
    //                     vm.isLoading = false;
    //                     setTimeout(function () {//此处设置定时器是为了保证操作dom的时候视图已经刷新
    //                         if($(".p-link-test-item:last").length){
    //                             top = $(".p-link-test-item:last").offset().top+top ;
    //                         }
    //                         $(".p-link-test-consle-board ul").scrollTop(top);
    //                     },500);
    //                 },9000);
    //             });
    //     }
    //     if(stopFlag && vm.leaveTimes <= 0){
    //         $(".p-link-test-start").trigger('click');
    //     }
    // }
    /*启动调试*/
    function startLinkTest(resource_id) {
        window.stopFlag = true;
        // getDebugId(resource_id).then(
        //     function (data) {
        //         handleTestData(data);
        //     })
        startDebug(resource_id);
    }
    function stopDebug() {
        vm.isLoading = false;
        stopFlag = false;
        $(".p-link-test-start").attr("data-status", "1");
        $(".p-link-test-start").text(vars.qdts);
    }
    function startDebug(resource_id){
        if (vm.counter > 100) {
            stopDebug();
            return;
        }

        var _url = DEBUG_URL + resource_id;
        if(debug_id){
            _url += "&debug_id=" + debug_id;
        }else {
            _url += "&debug_id=" + parseInt(new Date().getTime()/1000);
        }
        Fetch(_url, {
            method: 'GET',
            credentials:'include'
        }).then(function(json) {
            if(json.error_code == "00"){
                debug_id = json.data.debug_id;
                if (json.data.commands.length > 0) commands.push(json.data.commands);
                vm.commands = _.flatten(commands);
                vm.isLoading = true;
                vm.counter++;
                if(stopFlag){
                    setTimeout(function(){
                        startDebug(resource_id);
                        vm.isLoading = false;
                        setTimeout(function () {//此处设置定时器是为了保证操作dom的时候视图已经刷新
                            if($(".p-link-test-item:last").length){
                                top = $(".p-link-test-item:last").offset().top+top ;
                            }
                            $(".p-link-test-consle-board ul").scrollTop(top);
                        },300);
                    },3000);
                }else{
                    vm.isLoading = false;
                }
                return {
                    resource_id: resource_id,
                    debug_id: debug_id
                };
            }else {
                AlertDialog.confirmBox({
                    title: vars.ts,//配置title内容，默认值为：确认框
                    detail: vars.sb,//显示的提示信息，可以传入html字符串
                    confirm: vars.qd,//确认按钮文本默认确定
                    cancel: ''//取消按钮文本默认不展示
                    //confirmFn: //确认事件需执行的函数
                    //cancelFn: //取消事件需执行的函数
                });
                $(".p-link-test-start").attr("data-status", "1");
                $(".p-link-test-start").text(vars.qdts);
            }
        }).catch(function(err){
            AlertDialog.confirmBox({
                title: vars.ts,//配置title内容，默认值为：确认框
                detail: vars.sb,//显示的提示信息，可以传入html字符串
                confirm: vars.qd,//确认按钮文本默认确定
                cancel: ''//取消按钮文本默认不展示
            });
            $(".p-link-test-start").attr("data-status", "1");
            $(".p-link-test-start").text(vars.qdts);
        });
    }

    /*导出调试信息*/
    function outPutDebugInfo(debug_id, resource_id) {
        if(!!debug_id !== false && !!resource_id !== false) {
            //保存功能实现
            var content = '', _length = vm.commands.length;
            for (var i = 0; i < _length; i++) {
                var item = vm.commands[i];
                content += vm.i18n.tsml + item.command_id +"\r\n" ;
                content += 'error_code:' + item.error_code +"\r\n" ;
                content += 'error_msg:' + item.error_msg +"\r\n" ;
                var interact = item.interact;
                for(var j = 0;j< interact.length ; j++){
                    var iItem = interact[j];
                    content += iItem.packet +"\r\n" ;
                }
                var spots = item.spots;
                for(var o=0;o< spots.length; o++){
                    var spot =  spots[o];
                    content += vm.i18n.cd + spot.resource_id + spot.name + spot.value + "\r\n" ;
                }
            }
            var blob = new Blob([content]);
            var a = document.querySelector("#download_save");
            a.href = window.URL.createObjectURL(blob);
            a.click();
        } else {
            AlertDialog.confirmBox({
                title: vars.ts,//配置title内容，默认值为：确认框
                detail: vars.noDebugInfo,//显示的提示信息，可以传入html字符串
                confirm: vars.qd,//确认按钮文本默认确定
                cancel: ''//取消按钮文本默认不展示
                //confirmFn: //确认事件需执行的函数
                //cancelFn: //取消事件需执行的函数
            });
        }
    }
    function registerEvent() {
        $(".p-link-test-clear").on('click',function () {
           vm.commands =[];
            commands = [];
        });
        $(".p-link-test-output").on('click',function () {
            outPutDebugInfo(debug_id, resource_id);
        });
        $(".p-link-test-start").on('click',function () {
            if ($(".p-link-test-start").attr("data-status") == "1") {
                $(".p-link-test-start").attr("data-status", "0");
                $(".p-link-test-start").text(vars.tzts);
                vm.counter = 0;
                stopFlag = true;
                startLinkTest(resource_id);
            }
            else {
                stopFlag = false;
                $(".p-link-test-start").attr("data-status", "1");
                $(".p-link-test-start").text(vars.qdts);

            }
        });
    }

    /**
     * 获取采集状态
     * 0-启动，1-停止
     */
    function getCollectStatus() {
        var is_collect = 1;
        $.ajax({
            url:ctx+ GET_DEVICE_INFO + resource_id,
            type:"GET",
            contentType:"*/*;charset=UTF-8",
            async:false,
            processData:false,
            success:function(data){
                if (data) {
                    is_collect = data.is_collect;
                }
            },
            error: function error(err){
                console.log(err);
            }
        });
        return is_collect;
    }
    init();
    
});