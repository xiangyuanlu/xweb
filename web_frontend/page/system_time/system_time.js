/**
 * Created by yangsanmei on 2016/12/9.
 */
'use strict';

require(['jquery', 'i18n!page/system_time/nls/vars', 'jquery-form', 'simple_dialog', 'alert_dialog',  "vue",  'ajax_service'], function ($, vars, jForm, simpleDialog, AlertDialog, Vue, ajax) {

    var zoneInfos = (navigator.language || navigator.browserLanguage).toLowerCase() == "zh-cn" ? windowsTime : windowsTimeEn;

    // 系统时间模块,包括获取当前系统时间信息，日期/时间按钮的点击事件--将当前时间信息赋值给更改日期和时间弹窗
    var system_time = new Vue({
        el: '#system_time',
        data: {
            system_time_now: '',
            time_zone: '0',
            time_server: '',
            zoneInfo: '',
            last_update_time: '',
            update_status: '',
            i18n: vars,
            auto_update: false // 自动同步的复选框
        },
        created: function created() {
            this.getTimeInfo();
        },
        methods: {
            // 日期/时间按钮的点击事件
            timeDate: function timeDate() {
                this.getTimeInfo();
                wrapmask.showMask = true;
                wrapmask.time_zone = this.time_zone;
                wrapmask.last_update_time = this.last_update_time;
                wrapmask.update_status = this.update_status;
                wrapmask.time_server = this.time_server;
                wrapmask.old_time_zone = this.time_zone;
                wrapmask.setDate = true;
                wrapmask.autoUpdata = false;
                wrapmask.autoUpdateTime = this.auto_update;
            },
            // 获取当前系统时间信息
            getTimeInfo: function getTimeInfo() {
                var self = this;
                $.ajax({
                    url: ctx + "/api/v2/system/time_info",
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: false,
                    success: function success(data) {
                        if (data.error_code == "00") {
                            self.system_time_now = data.data.current_time;
                            self.time_zone = data.data.time_zone;
                            self.time_server = data.data.time_server;
                            self.last_update_time = data.data.last_update_time;
                            self.update_status = data.data.update_status;
                            self.zoneInfo = zoneInfos[self.time_zone];
                            self.auto_update = data.data.auto_update;
                        }
                    }
                });
            }
        }
    });

    // 系统配置弹窗模块，包括确认/取消操作等
    var wrapmask = new Vue({
        el: '#wrapmask',
        data: {
            showMask: false,
            setDate: false,
            autoUpdata: false,
            system_time_now: '',
            old_system_time_now: '',
            windowsTime: (navigator.language || navigator.browserLanguage).toLowerCase() == "zh-cn" ? windowsTime : windowsTimeEn,
            time_zone: '',
            old_time_zone: '',
            last_update_time: '',
            update_status: '',
            time_server: '',
            i18n: vars,
            autoUpdateTime: false // 启动自动同步
        },
        watch: {
            setDate: function setDate() {
                var self = this;
                if (self.setDate) {
                    var nowTime = new Date();
                    this.system_time_now = nowTime.getFullYear() + "-" + (nowTime.getMonth() + 1 < 10 ? '0' + (nowTime.getMonth() + 1) : nowTime.getMonth() + 1) + "-" + (nowTime.getDate() < 10 ? '0' + nowTime.getDate() : nowTime.getDate()) + " " + (nowTime.getHours() < 10 ? '0' + nowTime.getHours() : nowTime.getHours()) + ":" + (nowTime.getMinutes() < 10 ? '0' + nowTime.getMinutes() : nowTime.getMinutes()) + ":" + (nowTime.getSeconds() < 10 ? '0' + nowTime.getSeconds() : nowTime.getSeconds());
                    this.old_system_time_now = this.system_time_now;
                    WdatePicker({
                        skin: "whyGreen",
                        eCont: 'date_picker',
                        width: "200",
                        height: "200",
                        startDate: self.system_time_now,
                        dateFmt: 'yyyy-MM-dd HH:mm:ss',
                        alwaysUonpicked: function alwaysUonpicked(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        ychanged: function ychanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        Mchanged: function Mchanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        dchanged: function dchanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        Hchanged: function Hchanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        mchanged: function mchanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        },
                        schanged: function schanged(dp) {
                            self.system_time_now = dp.cal.getNewDateStr();
                        }
                    });
                    language();
                }
            }
        },
        methods: {
            chooseDate: function chooseDate() {
                this.setDate = true;
                this.autoUpdata = false;
            },
            chooseUpdata: function chooseUpdata() {
                this.setDate = false;
                this.autoUpdata = true;
            },
            confirm: function confirm() {
                var self = this;
                this.showMask = false;
                if (this.setDate) {
                    var obj = {
                        "current_time": this.system_time_now == this.old_system_time_now ? '' : this.system_time_now,
                        "sync_method": "0",
                        "time_zone": this.time_zone == this.old_time_zone ? "" : this.time_zone
                    };
                    if (obj.current_time == "" && obj.time_zone == "") {
                        obj.current_time = this.system_time_now;
                        obj.time_zone = this.time_zone;
                    }
                    $.ajax({
                        url: ctx + "/api/v2/system/time_info",
                        type: "POST",
                        contentType: "*/*;charset=UTF-8",
                        data: JSON.stringify(obj),
                        async: false,
                        processData: false,
                        success: function success(data) {
                            if (data.error_code == "00") {
                                self.setDate = false;
                                $.ajax({
                                    url: ctx + "/api/v2/system/time_info",
                                    type: "GET",
                                    contentType: "*/*;charset=UTF-8",
                                    async: false,
                                    success: function success(data) {
                                        if (data.error_code == "00") {
                                            system_time.system_time_now = data.data.current_time;
                                            system_time.time_zone = data.data.time_zone;
                                            system_time.time_server = data.data.time_server;
                                            system_time.last_update_time = data.data.last_update_time;
                                            system_time.update_status = data.data.update_status;
                                            system_time.zoneInfo = zoneInfos[system_time.time_zone];
                                            system_time.auto_update = data.data.auto_update;
                                            simpleDialog.showBox({
                                                boxType: 'ok',
                                                time: 2000,
                                                text: vars.szrqsjcg
                                            });
                                        }
                                    }
                                });
                            }
                        },
                        error: function error() {
                            simpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: vars.szrqsjsb
                            });
                        }
                    });
                }
                // 执行自动同步时间服务器时间（15分钟/更新）
                if (self.autoUpdata) {
                    self.updata(false);
                }
            },
            close: function close() {
                this.showMask = false;
            },
            updata: function updata(isNow) {
                var self = this;
                var ip_reg = /^(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])$/;
                if (ip_reg.test(self.time_server)) {
                    $.ajax({
                        url: ctx + "/api/v2/system/time_sync",
                        type: "POST",
                        contentType: "*/*;charset=UTF-8",
                        data: JSON.stringify({
                            "time_server": self.time_server,
                            'auto_update': self.autoUpdateTime ? true : false,
                            'now_update': isNow
                        }),
                        async: false,
                        processData: false,
                        success: function success(data) {
                            if (data.error_code == "00") {
                                $.ajax({
                                    url: ctx + "/api/v2/system/time_info",
                                    type: "GET",
                                    contentType: "*/*;charset=UTF-8",
                                    async: false,
                                    success: function success(data) {
                                        if (data.error_code == "00") {
                                            self.setDate = false;
                                            system_time.system_time_now = data.data.current_time;
                                            system_time.time_zone = data.data.time_zone;
                                            system_time.time_server = data.data.time_server;
                                            system_time.last_update_time = data.data.last_update_time;
                                            system_time.update_status = data.data.update_status;
                                            system_time.zoneInfo = zoneInfos[system_time.time_zone];
                                            system_time.auto_update = data.data.auto_update;
                                            var dialogText = vars.tipSaveSuccess;
                                            if (isNow) {
                                                dialogText = vars.fwqsjtbcg;
                                            }
                                            simpleDialog.showBox({
                                                boxType: 'ok',
                                                time: 2000,
                                                text: dialogText
                                            });
                                        }
                                    }
                                });
                            } else {
                                self.updataFlag = false;
                                self.setFlag = false;
                                simpleDialog.showBox({
                                    boxType: 'error',
                                    time: 2000,
                                    text: vars.fwqsjtbsb
                                });
                            }
                        },
                        error: function error() {
                            self.updataFlag = false;
                            self.setFlag = false;
                            simpleDialog.showBox({
                                boxType: 'error',
                                time: 2000,
                                text: vars.fwqsjtbsb
                            });
                        }
                    });
                    self.showMask = false;
                } else {
                    self.showMask = true;
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: vars.qsrzqsj
                    });
                }
            }
        }
    });

    function language() {
        var _vars = $("[data-i18n]");
        for (var i = 0; i < _vars.length; i++) {
            var key = $(_vars[i]).attr("data-i18n");
            $(_vars[i]).text(vars[key]);
        }
    }

    language();
});

//# sourceMappingURL=system_configuration.js.map