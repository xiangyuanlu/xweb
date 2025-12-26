require(["jquery", 'i18n!page/tools/nls/vars', "alert_dialog", "simple_dialog", 'base64', 'loading'], function (
    $,
    i18n,
    AlertDialog,
    simpleDialog,
    base64,
    loading
) {
    var currentUser = document.cookie.match(/USER_NAME=(.+)/);
    var account = document.cookie.match(/ACCOUNT=(.+)/);
    if (currentUser && currentUser.length > 1) {
        currentUser = Base64.decode(currentUser[1].split(';')[0]);
    }
    if (account && account.length > 1) {
        account = Base64.decode(account[1].split(';')[0]);
    } else {
        window.localStorage.setItem('FROM_TOOLS', true)
        window.location.replace("/page/login/login.html");
    }

    Vue.use(ELEMENT);
    const SET_COMMUNICATION_PAGE_SHOW = '/api/v3/communication/show?enable=' //设置通信质量统计页面开关
    const RESET_COMMUNICATION = '/api/v3/communication/reset' //重置通信质量统计页面
    const COMMUNICATION_STATUS = '/api/v3/communication/status' //通信质量配置页面状态
    const RESET_LIMITINTERVAL = '/api/v3/system/limitinterval/reset' //设置通信参数最小值
    const LIMITINITERVAL_INFO = '/api/v3/system/limitinterval/info' //获取采集间隔最小值设置

    window.vm = new Vue({
        el: "#app",
        data: {
            i18n: i18n,
            showCommunication: true,
            collectionLimit:50,
            // alreadySetLimit:50,
            hostTitle: '',
            hostLOGO: '',
            currentUser: currentUser,
            loadingInstance: new loading(),
        },
        created() {
            document.title = i18n.configPage;
            this.getPageConfig();
            this.getCommunicateStatus();
            this.getLimitInfo();
        },
        methods: {
            getLimitInfo() {
                let _this = this;
                $.ajax({
                    url: `${LIMITINITERVAL_INFO}`,
                    type: "GET",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if (xhr.status === 200 && res?.error_code == '00') {
                                // undefined则取默认值true
                                _this.collectionLimit = res?.limit_interval;
                                // _this.alreadySetLimit = _this.collectionLimit;
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.getLimitConfigFailed);
                            }
                        }
                        catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.getLimitConfigFailed);
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || i18n.getLimitConfigFailed);
                    },
                });
            },
            getCommunicateStatus() {
                let _this = this;
                $.ajax({
                    url: `${COMMUNICATION_STATUS}`,
                    type: "GET",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if (xhr.status === 200 && res?.error_code == '00') {
                                // undefined则取默认值true
                                _this.showCommunication = res?.status === undefined ? true : Boolean(res.status);
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.getCommunicateConfigFailed);
                            }
                        }
                        catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.getCommunicateConfigFailed);
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || i18n.getCommunicateConfigFailed);
                    },
                });
            },
            getPageConfig() {
                let _this = this;
                try {
                    $.ajax({
                        url: "/api/v2/system/page_info",
                        type: "GET",
                        contentType: "*/*;charset=UTF-8",
                        async: false,
                        processData: false,
                        success: function success(data) {
                            if (data.data) {
                                _this.hostTitle = data.data.host_title;
                                // 更新网页图标
                                if (data.data.host_logo == "") {
                                    $("#hostLOGO").css("opacity", "0");
                                } else {
                                    $("#hostLOGO").css("opacity", "1");
                                    _this.hostLOGO = "../main/image/logo.png";
                                }
                                if (data.data.tab_logo == "") {
                                    $("#shortIcon").attr("href", " ");
                                } else {
                                    $("#shortIcon").attr("href", "../license/logo-tab.png");
                                }
                            }
                        }
                    });
                } catch (err) {
                    console.error(err)
                }
            },
            showCommunicationPage() {
                let _this = this;
                $.ajax({
                    url: `${SET_COMMUNICATION_PAGE_SHOW}${_this.showCommunication}`,
                    type: "POST",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if (!(xhr.status === 200 && res?.error_code == '00')) {
                                simpleDialog.error(res?.error_msg || i18n.requestError);
                                _this.showCommunication = !_this.showCommunication;
                                return
                            }
                            simpleDialog.success(i18n.setSuccess);
                        } catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.requestError);
                            _this.showCommunication = !_this.showCommunication;
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || i18n.requestError);
                        _this.showCommunication = !_this.showCommunication;
                    },
                })
            },
            resetCount() {
                let _this = this;
                $.ajax({
                    url: `${RESET_COMMUNICATION}`,
                    type: "POST",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if (!(xhr.status === 200 && res?.error_code == '00')) {
                                simpleDialog.error(res?.error_msg || i18n.resetFailed);
                                return;
                            }
                            simpleDialog.success(i18n.resetSuccess);
                        } catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.resetFailed);
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg ||  i18n.resetFailed);
                    },
                })
            },
            // 限制最小值
            setCommunicationLimit() {
                // 如果之前存的跟现在的一样 就不发送请求了 9.1新增了保存按钮 所以不对旧数据做不发送请求了
                // if(this.collectionLimit === this.alreadySetLimit) return;
                let _this = this;
                $.ajax({
                    url: `${RESET_LIMITINTERVAL}`,
                    type: "POST",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    data: JSON.stringify({ limit_interval: _this.collectionLimit }),
                    success: function (res, status, xhr) {
                        try {
                            if (xhr.status === 200 && res?.error_code == '00') {
                                // _this.alreadySetLimit = _this.collectionLimit;
                                simpleDialog.success(i18n.setSuccess);
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.requestError);
                            }
                        } catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.requestError);
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || i18n.requestError);
                    },
                })
            }
        }
    })
})