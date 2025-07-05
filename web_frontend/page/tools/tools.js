require(["jquery", 'i18n!page/tools/nls/vars', "alert_dialog", "simple_dialog", 'base64'], function (
    $,
    i18n,
    AlertDialog,
    simpleDialog,
    base64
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

    window.vm = new Vue({
        el: "#app",
        data: {
            i18n: i18n,
            showCommunication: true,
            hostTitle: '',
            hostLOGO: '',
            currentUser: currentUser,
        },
        created() {
            document.title = '配置页面'
            this.getPageConfig();
        },
        methods: {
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
                                simpleDialog.error(res?.error_msg || '请求失败');
                                _this.showCommunication = !_this.showCommunication;
                            }
                        } catch (err) {
                            console.error(err);
                            simpleDialog.error('请求失败');
                            _this.showCommunication = !_this.showCommunication;
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || '请求失败');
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
                                simpleDialog.error(res?.error_msg || '重置失败');
                            }
                        } catch (err) {
                            console.error(err);
                            simpleDialog.error('重置失败');
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || '重置失败');
                    },
                })
            }
        }
    })
})