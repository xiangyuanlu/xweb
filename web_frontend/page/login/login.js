'use strict';

require(['jquery', 'vue', 'base64', 'i18n!page/login/nls/vars', './util.js'], function($, Vue, base64, i18n, Util) {
    /*var curTheme = document.cookie.match(/THEME=(.+)/);
     if (curTheme && curTheme.length > 1) {
     curTheme = curTheme[1].split(';')[0];
     }
     else {
     curTheme = 'default';
     }*/
    var curTheme = window.localStorage.theme;
    var x_product = getProductInfo();
    var winId = "";
    var skinOptions = [{
        value: 'default',
        text: i18n.businessBlue
    }, {
        value: 'black',
        text: i18n.classicBlack
    }, {
        value: 'orange',
        text: i18n.activeOrange
    }, {
        value: 'black2',
        text: i18n.quietBlack
    }, {
        value: 'mazarine',
        text: i18n.deepBlue
    }];

    if (!curTheme) {
        curTheme = 'default';
    }

    //皮肤选框
    var SkinDropdown = Vue.extend({
        template: '<ul>\
		  		<li @click="triggerDropdown"><span id="current-skin">{{ skinText }}</span><span :class="[caret, { top: isTopCaret }]"></span>\
                    <ul id="option-list" v-show="isShowOption">\
                        <li v-for="option in skinOptions" data-value="{{ option.value }}" @click="selectSkin(option, $event)"><span>{{ option.text }}</span></li>\
                    </ul>\
				</li>\
			</ul>',
        props: {
            value: String,
            defaultStyle: {
                type: String,
                'default': 'default'
            }
        },
        data: function data() {
            return {
                skinText: '',
                skinOptions: skinOptions,
                isShowOption: false,
                caret: 'caret',
                isTopCaret: false
            };
        },
        ready: function ready() {
            this.skinValue = curTheme;
            for (var i = 0, len = this.skinOptions.length; i < len; i++) {
                if (this.skinOptions[i].value == this.skinValue) {
                    this.skinText = this.skinOptions[i].text;
                    break;
                }
            }
        },
        computed: {
            skinValue: {
                get: function get() {
                    return this.value;
                },
                set: function set(newValue) {
                    this.value = newValue;
                }
            },
            showOption: {
                get: function get() {
                    return this.isShowOption;
                },
                set: function set(newValue) {
                    this.isShowOption = newValue;
                    this.isTopCaret = this.isShowOption;
                }
            }
        },
        methods: {
            selectSkin: function selectSkin(option, event) {
                event.stopPropagation();
                this.showOption = false;
                this.skinText = option.text;
                this.skinValue = option.value;
            },
            triggerDropdown: function triggerDropdown(event) {
                event.stopPropagation();
                var self = this;
                self.showOption = !self.showOption;

                $(document).bind('click', function() {
                    self.showOption = false;
                    $(this).unbind('click');
                });
            }
        }
    });
    // 注册
    Vue.component('skin-dropdown', SkinDropdown);

    // 页面数据
    var pageInfo = {
        background_image: "", // 登录页背景颜色
        login_logo: "./image/logo.png", // 登录页LOGO
        login_logo_style: {
            top: 25,
            left: 50
        }, // 登录页Logo位置
        login_title: "集中监控系统", // 登录页标题
        login_title_style: {
            color: "#ffffff",
            size: 18,
            left: 50,
            top: 33 // 位置，百分比
        }, // 登陆页标题样式， 风格（水平/垂直）
        copyright: "Copyright © 1996 - 2020 Xbrother. All Rights Reserved.", // 版权信息
        copyright_style: {
            color: "#ffffff",
            size: 12,
            left: 50
        }, // 版权样式，包托文字颜色以及位置
        copyright_image: "", // 版权图片
        host_logo: "", // 主页LOGO
        host_title: "", // 主页文字信息
        tab_logo: "", // 页签标识
        flush_period: "3",
        enable_3d: "1",
        mode: "0", // 风格配置
        theme_style: {
            show: true,
            theme: 'default'
        }, // 开启主题窗口
        login_box_style: { // 登陆框的样式
            type: 0,
            color: "#0b0f11",
            left: 50
        }, // 登陆框的样式
        login_button_color: "#0076ff", // 登录按钮背景色
        version_show: true // 是否显示版本信息
    };

    function getPageConfig() {
        $.ajax({
            url: "/api/v2/system/page_info",
            type: "GET",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function success(data) {
                if (data.data) {
                    // 更新网页标题
                    document.title = data.data.login_title && data.data.login_title.length > 0 ? data.data.login_title : '‎';
                    for (var item in data.data) {
                        if (typeof data.data[item] == "undefined") {
                            continue;
                        }
                        if (item.indexOf("image") != -1 || item.indexOf("logo") != -1 && typeof data.data[item] != 'object') {
                            // pageInfo[item] = "/upload/" + data.data[item];
                        } else {
                            // 箭筒旧版本的数据格式
                            if (item == 'login_box_style' && typeof data.data[item] != 'object') {
                                pageInfo.login_box_style = {
                                    type: data.data[item],
                                    color: data.data.login_box_color,
                                    left: 50
                                };
                            } else if (item == 'login_title_style') {
                                if (typeof data.data[item] != 'object') {
                                    pageInfo.login_title_style.color = data.data[item];
                                } else {
                                    for (var i in data.data[item]) {
                                        pageInfo.login_title_style[i] = data.data[item][i];
                                    }
                                }
                            } else {
                                pageInfo[item] = data.data[item];
                            }
                        }
                    }
                    // 页签处理
                    if (data.data.tab_logo == "") {
                        $("#shortIcon").attr("href", " ");
                    } else {
                        $("#shortIcon").attr("href", "../license/logo-tab.png");
                    }
                    document.cookie = "MODE=" + data.data.mode + ";path=/";
                }
            }
        });
    }

    getPageConfig();

    var vm = new Vue({
        el: 'html',
        data: {
            i18n: i18n,
            userName: "",
            password: "",
            userNameEmpty: false,
            loginError: false,
            passwordEmpty: false,
            showSkinList: true,
            arrowStyle: {},
            pickedSkin: curTheme,
            loginErrorSign: i18n.loginError,
            version: "",
            versionName: '',
            hardware: "",
            pageInfo: pageInfo, // 页面信息
            loginTitleStyle: {},
            loginLogoStyle: {},
            loginBoxStyle: {},
            copyrightStyle: {}
        },
        methods: {
            init: function init() {
                var url = "/api/v2/system/authorization";
                $.ajax({
                    type: 'GET',
                    url: url,
                    cache: false,
                    async: false,
                    success: function success(data) {
                        if (data && data.error_code == "00") {
                            if (data.data.status == false) {
                                window.location.replace("/page/license/license.html");
                            }
                        }
                    },
                    error: function error() {
                        window.location.replace("/page/license/license.html");
                    },
                    dataType: "json"
                });
            },
            changeUser: function changeUser() {
                if (this.userNameEmpty) {
                    this.userNameEmpty = false;
                }
                this.loginError = false;
            },
            changePassword: function changePassword() {
                this.password = $("#password").val();
                this.passwordEmpty = !this.password;
                this.loginError = false;
            },
            login: function login() {
                if (!$("#username").val()) {
                    this.userNameEmpty = true;
                    $("#username").focus();
                    return false;
                }
                if (!$("#password").val()) {
                    this.passwordEmpty = true;
                    $("#password").focus();
                    return false;
                }

                var loginData = {
                    "t": new Date().getTime(),
                    "account": $("#username").val(),
                    "password": $("#password").val()
                };
                let str = JSON.stringify(loginData);
                let text = Util.AESEncrypto(str);
                let param = {
                    text,
                };
                var self = this;
                $.ajax({
                    type: "POST",
                    url: "/api/v2/auth/sso/login",
                    dataType: "json",
                    async: false,
                    data: JSON.stringify(param),
                    contentType: "application/json",
                    success: function success(json) {
                        if (json.error_code == "00") {
                            document.cookie = "X_GU_SID=" + json.data.session + ";path=/";
                            document.cookie = "USER_ID=" + json.data.id + ";path=/";
                            document.cookie = "ACCOUNT=" + Base64.encode(json.data.account) + ";path=/";
                            document.cookie = "USER_NAME=" + Base64.encode(json.data.name) + ";path=/";
                            document.cookie = "THEME=" + self.pickedSkin + ";path=/";
                            window.localStorage.setItem("theme", self.pickedSkin);
                            if (json.data.add_info) {
                                window.localStorage.setItem("mainWarnInfo", json.data.add_info);
                            }
                            //判断是否有个人主页
                            // var haspage = json.data.page_setting && json.data.page_setting.id;
                            // if (!haspage && document.referrer && document.referrer.indexOf('page/license/license.html') === -1) {
                            //     window.location.replace(document.referrer);
                            // } else {
                            //     window.location.replace("/page/main/main.html");
                            // }
                            // 判断是否进入tools页面
                            let formTools = window.localStorage.getItem('FROM_TOOLS');
                            if (Boolean(formTools)) {
                                window.localStorage.removeItem('FROM_TOOLS');
                                window.location.replace("/page/tools/tools.html");
                            } else {
                                window.location.replace("/page/main/main.html");
                            }
                        } else {
                            self.loginErrorSign = i18n.loginError;
                            self.loginError = true;
                        }
                    },
                    error: function error(_error) {
                        var errorCode = JSON.parse(_error.responseText);
                        if (winId) {
                            winId.close();
                        }
                        if (errorCode.error_code == "20" || errorCode.error_code == "01" || errorCode.error_code == "43" || errorCode.error_code == "45") {
                            self.loginErrorSign = errorCode.error_msg ? errorCode.error_msg.split(":").slice(1).join("") : "";
                            if (errorCode.error_code == "45") {
                                var clientWidth = parseInt(document.body.clientWidth / 2) - 450;
                                var clientHeight = parseInt(document.body.clientHeight / 2) - 250;
                                window.localStorage.setItem("account", vm.userName);
                                winId = window.open("/page/change_password/change_password.html", "", "width=900,height=500,left=" + clientWidth + ",top=" + clientHeight);
                            }
                        }
                        self.loginError = true;
                    }
                });
            },
            toggleSkin: function toggleSkin() {
                this.showSkinList = !this.showSkinList;
                if (this.showSkinList) {
                    this.arrowStyle = {};
                } else {
                    this.arrowStyle = {
                        transform: 'rotate(180deg)'
                    };
                }
            },
            switchSkin: function switchSkin(skin) {
                this.pickedSkin = skin;
            },
            getVersion: function getVersion() {
                var url = "/api/v2/system/info/version";
                $.ajax({
                    type: 'GET',
                    url: url,
                    success: function success(data) {
                        vm.version = data.data.version;
                        vm.hardware = data.data.hardware || '';
                        // 已确认逻辑 取B前面的部分
                        const index = vm.version.indexOf('B');
                        vm.versionName = index > -1 ? vm.version.slice(0, index) : vm.version;
                    },
                    error: function error() {}
                });
            },
            // 根据用户自定义的页面进行登录页样式调整
            initStyle: function initStyle() {
                // 标题
                var titleEl = $(".logo-title");
                titleEl.css('font-size', this.pageInfo.login_title_style.size);
                var tileLeftPosition = this.computeWidth(this.pageInfo.login_title_style.left, titleEl.width());
                var tileTopPosition = this.computeWidth(this.pageInfo.login_title_style.top, titleEl.height());
                this.loginTitleStyle = {
                    color: this.pageInfo.login_title_style.color,
                    left: tileLeftPosition.space + '%',
                    transform: 'translate(-' + tileLeftPosition.transform + ', -' + tileTopPosition.transform + ')',
                    top: tileTopPosition.space + '%'
                };
                // logo
                if (this.pageInfo.login_logo.length > 8) {
                    var logoEl = $("#loginLOGO");
                    var logoLeftPosition = this.computeWidth(this.pageInfo.login_logo_style.left, logoEl.width());
                    var logoTopPosition = this.computeWidth(this.pageInfo.login_logo_style.top, logoEl.height());
                    this.loginLogoStyle = {
                        left: logoLeftPosition.space + '%',
                        transform: 'translate(-' + logoLeftPosition.transform + ', -' + logoTopPosition.transform + ')',
                        top: logoTopPosition.space + '%'
                    };
                }
                // 登陆框
                var loginBoxEl = $('.login-box-section' + this.pageInfo.login_box_style.type);
                var boxPosition = this.computeWidth(this.pageInfo.login_box_style.left, loginBoxEl.width());
                this.loginBoxStyle = {
                    left: boxPosition.space + '%',
                    transform: 'translate(-' + boxPosition.transform + ', -50%)'
                };
                // 版权信息
                var copyrightEl = $(".footer-copyright");
                copyrightEl.css('font-size', this.pageInfo.copyright_style.size + 'px');
                var copyrightPosition = this.computeWidth(this.pageInfo.copyright_style.left, copyrightEl.width());
                this.copyrightStyle = {
                    color: this.pageInfo.copyright_style.color,
                    left: copyrightPosition.space + '%',
                    transform: 'translateX(-' + copyrightPosition.transform
                };
                // 如果没有开启主题入口，则用用户自定义的主题
                if (!this.pageInfo.theme_style.show) {
                    this.pickedSkin = this.pageInfo.theme_style.theme;
                }
            },
            /**
             * 用于计算位置
             * @param left 向左偏移半分比
             * @param targetWidth 当前对象的容器宽度
             * @returns {{left: string, transform: string}} // 计算后的百分比以及过渡宽度
             */
            computeWidth: function computeWidth(left, targetWidth) {
                var returnLeft = 50,
                    returnTransform = '50%'; // 距离左边百分比，向左偏移距离（可以是百分比，也可以是px）
                var parentWidth = window.innerWidth; // 浏览器的宽度
                var offsetWidth = parentWidth * (left / 100); // 获取距离父元素左边的宽度
                if (typeof left == "number" && targetWidth) {
                    returnLeft = left;
                    if (left == 0) {
                        returnTransform = left;
                    } else if (left == 100) {
                        returnTransform = targetWidth + 'px';
                    } else {
                        if (left > 50) {
                            if (offsetWidth + targetWidth / 2 > parentWidth) {
                                returnTransform = offsetWidth + targetWidth - parentWidth + 'px';
                            }
                        } else if (left < 50 && offsetWidth <= targetWidth / 2) {
                            returnTransform = offsetWidth + 'px';
                        }
                    }
                } else {
                    returnLeft = left;
                    if (left == 0) {
                        returnTransform = '0';
                    } else if (left == 100) {
                        returnTransform = '100%';
                    }
                }
                return {
                    space: returnLeft,
                    transform: returnTransform
                };
            }
        },
        ready: function ready() {
            var _this = this;

            this.getVersion();
            this.init();
            if (this.userName) {
                $("#password").focus();
            } else {
                $("#username").focus();
            }
            if (x_product == "au") {
                $("#skin").css("display", "none");
            }
            this.$nextTick(function() {
                _this.initStyle();
            });
        },
        computed: {
            // 登录页的背景图片
            loginBackgroundStyle: function loginBackgroundStyle() {
                var bgImage = './image/bg2.png';
                if (this.pageInfo.background_image && this.pageInfo.background_image.length > 8) {
                    bgImage = this.pageInfo.background_image;
                }
                return 'background: url(' + bgImage + ') no-repeat center center;';
            }
        }
    });

    /**
     * 获取产品信息
     * @returns {Promise}
     */
    function getProductInfo() {
        var x_product = "";
        $.ajax({
            url: "/api/v2/system/info/env.js",
            type: 'GET',
            async: false,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function success(info) {
                x_product = info.match(/PRODUCT:'(.+)',/);
                if (x_product && x_product.length > 1) {
                    x_product = x_product[1];
                } else {
                    x_product = "gu";
                }
            },
            error: function error(json, textStatus) {
                x_product = "gu";
            }
        });
        return x_product;
    }

    window.vm = vm;
});

//# sourceMappingURL=login.js.map