/**
 * Created by xiaozui on 2016/5/8.
 */
'use strict';

require(['vue', 'underscore', 'alert_dialog', 'systemSetting.js', 'js/component/left_menu/left_menu', 'i18n!page/main/nls/vars', 'base64', '/api/v2/auth/menu/navmenu.js', '/api/v2/system/info/env.js', 'jquery', 'ajax_service', 'simple_dialog', 'loading', 'progressbar'], function (Vue, _, AlertDialog, SysSetting, LeftMenu, i18n, base64, Menu, ENV, $, ajaxService, SimpleDialog, loading, ProgressBar) {
    var currentUser = document.cookie.match(/USER_NAME=(.+)/);
    var account = document.cookie.match(/ACCOUNT=(.+)/);
    var user_id = document.cookie.match(/USER_ID=(\w+)/);
    if (currentUser && currentUser.length > 1) {
        currentUser = Base64.decode(currentUser[1].split(';')[0]);
    }
    if (account && account.length > 1) {
        account = Base64.decode(account[1].split(';')[0]);
    } else {
        window.location.replace("/page/login/login.html");
    }

    var SYSTEM_PAGE_INFO_URL = '/api/v2/system/page_info';
    var CMDB_RESOURCES_ITEMS_URL = '/api/v2/cmdb/resources/items';
    var CMDB_RESOURCES_MULTI_RELATIONS_URL = '/api/v2/cmdb/resources/multi_relations';
    var protocolStr = window.location.protocol.indexOf("https") > -1 ? "wss" : "ws";
    var WS_URL = protocolStr + '://' + document.domain + "/ws";
    if (location && location.port && location.port.length != 0) {
        WS_URL = protocolStr + '://' + document.domain + ':' + location.port + '/ws';
    }
    var GET_EXPORT_LOG_URL = '/api/v3/system/version/exportlog';
    var VERSION_PROCESS_URL = '/api/v3/system/version/process';
    var REBOOT_URL = "/api/v2/system/reboot_system"; // 系统重启
    var serverIp = window.location.protocol + "//" + window.location.hostname;

    var sock = null;
    var AUTH_SSO_LOGOUT_URL = '/api/v2/auth/sso/logout';
    var userGusid = getCookie("X_GU_SID");
    function getSearchParam(param) {
        const params = new URLSearchParams(window.location.search);
        return params.get(param) || '';
    }
    var currentMenu = getSearchParam('_k');
    var menuNum = parseInt((window.innerWidth - 320) / 150);
    var websocketConfig = null;
    renderMenuName(Menu.TOP_MENU);

    var showIds = [],
        hideIds = []; // 用户自定义菜单数据
    var showMenuList = []; // 存放用户自定义排序后的菜单数据
    var connectWsState = 1; // webSocket当前连接状态（0-尚未连接，1-已建立连接）
    getUserInfo();
    var TOP_MENU = showMenuList.slice(0, menuNum);
    var RIGHT_MENU = showMenuList.slice(menuNum);
    // 当前菜单的索引号
    var currentIndex = _.findIndex(showMenuList, {
        id: currentMenu
    });
    currentMenu = currentIndex > -1 ? currentMenu : showMenuList && showMenuList.length > 0 ? showMenuList[0].id : -1;
    var dataInfo = {
        warn: 0,
        admin: currentUser
    };
    var gu = true;
    //* Software Product Detection
    document.cookie = "X_PRODUCT=" + ENV.PRODUCT + ";path=/";
    if (ENV.PRODUCT !== 'gu') {
        gu = false;
    }
    //*/
    if (!gu) {
        delete dataInfo.warn;
    }

    // work around the memory leak issue.(to be honest,very ugly...☺)
    var timeExpired = ~ ~(new Date().setHours(23, 59, 59, 0) / 1000) - ~ ~(new Date() / 1000) + 100;
    setTimeout(function () {
        window.location.reload(true);
    }, timeExpired < 0 ? 1000 : timeExpired * 1000);

    // 改变页面大小，重新渲染一级菜单
    $(window).resize(function () {
        var menuNum = parseInt((window.innerWidth - 320) / 150); // 当前一级菜单可展示的个数
        vm.menu.list = showMenuList.slice(0, menuNum);
        vm.menu.rightMenu = showMenuList.slice(menuNum);
    });
    window.onbeforeunload = function () {
        vm.closeWebSocket();
    };
    /**
     * 根据url去跳转到当前菜单
     * @param list 菜单列表
     * @param parentItem 父菜单数据
     * @param url 需要跳转的url
     */
    window.showPageByUrl  = function showPageByUrl(list, parentItem, url, _vm) {
        var _this = _vm || vm;

        if (list && list.length > 0) {
            var _loop = function (i) {
                var menu = list[i]; // 获取当前项
                // 找到相同的url，表明存在可跳转菜单
                if (menu.url == url) {
                    var idArr = menu.id.split("."); // 菜单id是由父菜单id.自己本身的id
                    // 先渲染一级菜单，可以直接跳转
                    _this.toggleRightMenu(_this, idArr[0]);
                    // 跳到二级菜单，点击二级菜单(无三级菜单)
                    if (idArr.length == 2) {
                        _this.$nextTick(function () {
                            _this.menuInstance.toggleLevel1(menu.name, true, menu);
                        });
                    } else if (idArr.length == 3) {
                        // 跳到三级菜单，先展开二级菜单，再选中三级菜单
                        _this.$nextTick(function () {
                            _this.menuInstance.toggleLevel1(parentItem.name, true, parentItem);
                            _this.menuInstance.toggleLevel2(menu.name, parentItem.name, menu);
                        });
                    }
                    return {
                        v: undefined
                    };
                }
                showPageByUrl(menu.subMenu, menu, url, _this);
            };

            for (var i = 0; i < list.length; i++) {
                var _ret = _loop(i);

                if (typeof _ret === 'object') return _ret.v;
            }
        }
    }

    window.vm = new Vue({
        el: 'html',
        data: {
            i18n: i18n,
            dataInfo: dataInfo,
            version: "",
            menu: {
                current: currentMenu,
                list: TOP_MENU,
                rightMenu: RIGHT_MENU,
                allMenu: showMenuList, // 需要展示的所有菜单
                allMenuList: Menu.TOP_MENU // 所有菜单(展示和不感兴趣的)
            },
            currentUser: {}, //当前登录用户
            frameSrc: '',
            eventBar: false,
            sysSetting: false,
            showMoreMenu: false,
            gu: gu,
            eventList: {
                drag: false,
                y: window.innerHeight - 7,
                prevY: (window.innerHeight - 100) / 2 + 100
            },
            showArrow: false,
            showHeader: true,
            noHeaderHeight: {},
            hostLOGO: '',
            hostTitle: '',
            loginTitle: '',
            hasChangeEventHeight: false,
            changePasswordFlag: false,
            mainWarnInfo: "",
            showSrc: "",
            videoTitle: "",
            secondsNumber: "",
            showCountDown: false,
            pageContainer: null,
            showProcessDetail: false, // 用于标识是否显示进度条（目前用于升级）
            showReLoginBtn: false, // 用于标识是否显示重新登录按钮，升级使用
            showExportLogBtn: false, // 用于是否显示到处日志按钮，升级使用
            upgradeProcess: {
                "total": 0,
                'step': 0,
                'information': {
                    type: 'ing',
                    text: i18n.upgradeText,
                    warn: i18n.upgradeWarn
                }
            }, // 升级进度条框详细信息。
            upgradeIndex: 0, // 计数，用于判断是否是第一次进入页面（防止升级过程中刷新页面）
            operateType: 0, // 用于判断当前是升级操作还是回退操作
            menuInstance: null,
            dataQueryData: {
                value: i18n.dataForm,
                parent: i18n.commonForm,
                item: {
                    name: i18n.dataForm,
                    subMenu: false,
                    tag: null,
                    target: "appzone",
                    title: i18n.dataForm,
                    url: "../data_report/data_report.html"
                }
            },
            mode: 0, // 0--标准模式  1--平板模式
            internalNotifyList: [], // 自定义通知框的消息队列
            eventListFrameSrc: "",
            userOperation:[
                { label: i18n.updatePassword, value: 'updatePassword', icon:'lock'},
                { label: i18n.reboot, value: 'reboot', icon: "refresh"},
                { label: i18n.logout, value: 'logout', icon: "sign-out"}
            ], // 点击小人下拉操作项数据
            showOperateList: false, // 是否展示操作下拉列表
            progressBar: null, // 进度条对象
            showRestoreProgressBox: false,
            restoreProgress:{
                title: "",
                total: 100,
                step: 10,
                text: ""
            },
            showRestoreBtn: false
        },
        components: {
            'system-setting': SysSetting
        },
        computed: {
            currentTitle: function currentTitle() {
                var index = this.findCurrentMenuIndex(this.menu.allMenu, this.menu.current);
                if (index > -1) {
                    document.title = this.menu.allMenu[index].name;
                    return this.menu.allMenu[index].name;
                } else {
                    document.title = this.loginTitle;
                    return this.loginTitle;
                }
            },
            frameClass: function frameClass() {
                var index = this.findCurrentMenuIndex(this.menu.allMenu, this.menu.current);
                var left = index > -1 ? !!this.menu.allMenu[index].subMenu : false;
                // 消除切换菜单时页面残留
                if (document.querySelector("#right-content")) {
                    document.querySelector("#right-content").style.opacity = 0;
                    setTimeout(function () {
                        if (document.querySelector("#right-content")) {
                            document.querySelector("#right-content").style.opacity = 1;
                        }
                    }, 500);
                }
                return {
                    "p-main__container": left,
                    "p-main__container--full-frame": !left
                };
            },
            greenWidth: function greenWidth() {
                return this.upgradeProcess.step / this.upgradeProcess.total * 100;
            },
            restoreLoaded: function restoreLoaded() {
                return this.restoreProgress.step / this.restoreProgress.total * 100;
            },
            enableAnimation: function enableAnimation() {
                return this.greenWidth < 100;
            },
            enableAnimationRestore: function enableAnimationRestore(){
                return this.restoreLoaded < 100;
            }
        },
        ready: function ready() {
            var _selfvm = this;
            // 查看是否正在升级过程
            this.getUpdateProcess();
            this.getPageConfig().then((function () {
                if (/Android|webOS|iPhone|iPad|iPod|BlackBerry|IEMobile|Opera Mini/i.test(navigator.userAgent) && this.mode == 0) {
                    this.showHeader = false;
                    this.noHeaderHeight = {
                        height: '100%'
                    };
                }
            }).bind(this));
            this.getVersion();
            var menuIndex = this.findCurrentMenuIndex(this.menu.allMenu, this.menu.current);
            this.frameSrc = this.getFrameUrl(this.menu.current);
            if (menuIndex > -1) {
                renderLeftMenu(this.menu.allMenu[menuIndex].subMenu, this);
            }
            this.globalClick = globalClick(this);
            this.globalClick2 = globalClick2(this);
            document.addEventListener('mousemove', this.dragMove.bind(this), false);
            document.addEventListener('mouseup', this.dragEnd.bind(this), false);
            // 以下是非小人元素头像触发的点击事件
            $(document).on('click', 'body', function(ev){
                if(ev.target.className.indexOf("operate-list-item") == -1 && ev.target.className.indexOf("p-main__header__option-up__admin") == -1){
                    _selfvm.showOperateList = false;
                }else if(ev.target.className.indexOf("p-main__header__option-up__admin") > -1){
                    return false;
                }
            });
            var mainFrame = document.getElementById("right-content");
            mainFrame.onload = function () {
                mainFrame.contentDocument.onclick = function () {
                    _selfvm.showOperateList = false;
                }
            };
            this.mainWarnInfo = window.localStorage.getItem("mainWarnInfo") ? window.localStorage.getItem("mainWarnInfo") : "";
            if (this.mainWarnInfo) {
                this.changePasswordFlag = true;
            }
            window.localStorage.removeItem("mainWarnInfo");
            if (this.menu.allMenu && this.menu.allMenu.length > 0) {
                // 等待主iframe加载完后再加载event_list
                $("#right-content").on('load', function () {
                    if (!_selfvm.eventListFrameSrc) {
                        _selfvm.eventListFrameSrc = "../event_list/event_list.html?isBar=1";
                    }
                });
            } else {
                _selfvm.eventListFrameSrc = "../event_list/event_list.html?isBar=1";
            }
            const menu = getSearchParam('_menu');
            if (menu) {
                window.top.showPageByUrl(this.menu.allMenu,'', decodeURIComponent(menu), this);
            }
        },
        methods: {
            //获取当前登录用户
            getUser: function getUser() {
                var _this2 = this;

                return new Promise(function (resolve, reject) {
                    ajaxService.get('/api/v2/auth/employee?account=' + account).then(function (res) {
                        if (res.error_code == "00") {
                            _this2.currentUser = res.data;
                            resolve(res.data);
                        } else {
                            throw new Error();
                        }
                    })['catch'](function (err) {
                        reject();
                    });
                });
            },
            logoutUser: function logoutUser(e) {
                if (userGusid == e) {
                    logout();
                }
            },
            headOptionClick: function headOptionClick(key) {
                switch (key) {
                    case 'admin':
                        this.showOperateList = !this.showOperateList;
                        break;
                    case 'updatePassword':
                        this.showOperateList = false;
                        this.sysSetting = !this.sysSetting;
                        break;
                    case 'reboot':
                        this.showOperateList = false;
                        this.shutDownOrReboot();
                        break;
                    case 'logout':
                        this.showOperateList = false;
                        AlertDialog.confirmBox({
                            title: i18n.logout,
                            detail: i18n.confirmLeave,
                            confirm: i18n.qd,
                            cancel: i18n.qx,
                            confirmFn: function confirmFn() {
                                logout();
                            }
                        });
                        break;
                }
            },
            toggleMenu: function toggleMenu(menuId) {
                this.menu.current = menuId;
                this.frameSrc = '';
                this.$nextTick(function () {
                    this.frameSrc = this.getFrameUrl(menuId);
                    var index = this.findCurrentMenuIndex(this.menu.allMenu, menuId);
                    renderLeftMenu(this.menu.allMenu[index].subMenu, this);
                });
                window.history.pushState({}, '', '/page/main/main.html?_k=' + this.menu.current);
            },
            toggleRightMenu: function toggleRightMenu(ev, menuId) {
                this.menu.current = menuId;
                this.frameSrc = '';
                this.$nextTick(function () {
                    this.frameSrc = this.getFrameUrl(menuId);
                    var index = this.findCurrentMenuIndex(this.menu.allMenu, menuId);
                    renderLeftMenu(this.menu.allMenu[index].subMenu, this);
                });
                window.history.pushState({}, '', '/page/main/main.html?_k=' + this.menu.current);
            },
            getFrameUrl: function getFrameUrl(menuId) {
                var index = this.findCurrentMenuIndex(this.menu.allMenu, menuId);
                if (index == -1) return '';
                var url = this.menu.allMenu[index].url;
                if (!this.menu.allMenu[index].subMenu) return url;
                var subMenu = this.menu.allMenu[index].subMenu;
                var level2Menu = subMenu[0];
                if (!level2Menu.subMenu) return level2Menu.url;
                var level3Menu = level2Menu.subMenu[0];
                if (!level3Menu.subMenu) {
                    return level3Menu.url;
                } else {
                    return '';
                }
            },
            dragStart: function dragStart(ev) {
                this.eventList.drag = true;
                this.hasChangeEventHeight = true;
            },
            dragMove: function dragMove(ev) {
                if (!this.eventList.drag) return;
                this.eventList.y = ev.pageY < 100 ? 100 : ev.pageY;
                this.eventList.prevY = this.eventList.y;
            },
            dragEnd: function dragEnd(ev) {
                this.eventList.drag = false;
            },
            getPageConfig: function getPageConfig() {
                var _this3 = this;

                return ajaxService.getAsync(SYSTEM_PAGE_INFO_URL).then(function (json) {
                    if (json.data) {
                        if (json.data.host_logo == "") {
                            $("#hostLOGO").css("opacity", "0");
                        } else {
                            $("#hostLOGO").css("opacity", "1");
                            _this3.hostLOGO = "./image/logo.png";
                        }
                        if (json.data.tab_logo == "") {
                            $("#shortIcon").attr("href", " ");
                        } else {
                            $("#shortIcon").attr("href", "../license/logo-tab.png");
                        }
                        _this3.hostTitle = json.data.host_title;
                        _this3.mode = json.data.mode ? json.data.mode : 0;
                        _this3.loginTitle = json.data.login_title ? json.data.login_title : '';
                    }
                })['catch'](function (err) {});
            },
            closeWarn: function closeWarn() {
                this.changePasswordFlag = false;
            },
            stopCountDown: function stopCountDown() {
                this.showCountDown = false;
                if (websocketConfig.intervalObj) {
                    clearInterval(websocketConfig.intervalObj);
                }
            },
            getVersion: function getVersion() {
                var url = "/api/v2/system/info/version";
                $.ajax({
                    type: 'GET',
                    url: url,
                    success: function success(data) {
                        vm.version = data.data.version;
                    },
                    error: function error() {}
                });
            },
            openPage: function openPage(data) {
                if (this.pageContainer) {
                    this.pageContainer.close();
                }
                this.pageContainer = window.open('/page/main/video.html?_=' + encodeURIComponent(JSON.stringify(data)), '_blank', 'toolbar=no,directories=no,status=no,menubar=no,scrollbars=yes,resizable=yes,width=800,height=600,top=100,left=300');
                this.pageContainer.focus();
            },
            loginAfterUpgrade: function loginAfterUpgrade() {
                this.showReLoginBtn = false;
                this.showProcessDetail = false;
                $(".upgradeData").html('');
                logout();
            },
            exportLog: function exportLog() {
                ajaxService.getAsync(GET_EXPORT_LOG_URL).then(function (json) {
                    if (json.data && json.data.filepath) {
                        window.open('/download/upgrade/' + json.data.filepath);
                    }
                    showDialog(i18n.exportSuccess, 2000, 'ok');
                })['catch'](function (err) {
                    showDialog(i18n.exportFail, 2000, 'warn');
                });
            },
            // 开始获取升级进度
            startGetProcess: function startGetProcess(type) {
                var self = this;
                this.upgradeProcess = {
                    "total": 0,
                    'step': 0,
                    'information': {
                        type: 'ing',
                        text: type == 'upgrade' ? i18n.upgradeText : i18n.rollbackText,
                        warn: type == 'upgrade' ? i18n.upgradeWarn : i18n.rollbackWarn
                    }
                };
                this.operateType = type == 'upgrade' ? 0 : 1;
                this.showProcessDetail = true;
                this.showReLoginBtn = false;
                this.getUpdateProcess();
                // 升级停止刷mq，防止页面刷新
                this.stopMQ();
            },
            // 获取升级进度
            getUpdateProcess: function getUpdateProcess() {
                var self = this;
                ++this.upgradeIndex;
                ajaxService.getAsync(VERSION_PROCESS_URL, 20000).then(function (json) {
                    var returnData = json.data;
                    if (json.error_code === "00" && returnData) {
                        // 1、如果总步数与当前步数一致且不为0，说明升级/回滚成功 2、如果步数相同且为0，说明升级/回滚失败 3、如果两个步数不相同且均不为0，说明正在升级/回滚中
                        if (returnData.total != 0) {
                            returnData.information = {
                                type: 'ing',
                                text: self.operateType == 0 ? i18n.upgradeText : i18n.rollbackText,
                                warn: self.operateType == 0 ? i18n.upgradeWarn : i18n.rollbackWarn
                            };
                            self.upgradeProcess = returnData;
                            if (self.upgradeIndex == 1) {
                                self.showProcessDetail = false;
                            } else {
                                self.showProcessDetail = true;
                                // 升级停止刷mq，防止页面刷新
                                self.stopMQ();
                            }
                            if (returnData.step == returnData.total) {
                                self.stopGetProcess(true);
                            } else {
                                setTimeout(function () {
                                    self.getUpdateProcess();
                                }, 2000);
                            }
                        } else {
                            self.stopGetProcess(false);
                        }
                    } else {
                        self.stopGetProcess(false);
                    }
                })['catch'](function (err) {
                    if (err && err.statusText == "timeout") {
                        return;
                    }
                    self.stopGetProcess(false);
                });
            },
            // 停止获取升级进度
            stopGetProcess: function stopGetProcess(upgradeResult) {
                this.showReLoginBtn = true;
                if (upgradeResult) {
                    parent.vm.upgradeProcess.information = {
                        type: 'ok',
                        text: this.operateType == 0 ? i18n.upgradeSuccess : i18n.rollbackSuccess,
                        warn: this.operateType == 0 ? i18n.upgradeSuccessWarn : i18n.rollbackSuccessWarn
                    };
                    this.showExportLogBtn = false;
                } else {
                    this.upgradeProcess.information = {
                        type: 'error',
                        text: this.operateType == 0 ? i18n.upgradeFail : i18n.rollbackFail,
                        warn: this.operateType == 0 ? i18n.upgradeFailedWarn : i18n.rollbackFailedWarn
                    };
                    this.showExportLogBtn = true; // 显示导出日志按钮
                }
            },
            stopMQ: function stopMQ() {
                // 升级停止刷mq，防止页面刷新
                window.needReload = false;
                var eventFrame = document.getElementsByName("eventPage")[0];
                if (eventFrame && eventFrame.contentWindow) {
                    eventFrame.contentWindow.needReloadEvent = false;
                }
            },
            // 断开webSocket连接
            closeWebSocket: function closeWebSocket() {
                if (sock) {
                    sock.close();
                }
            },
            /**
             * 根据id去查找当前菜单的索引
             * @param menuList 全部菜单
             * @param id 当前菜单id
             * @returns {*|number} 对应的索引
             */
            findCurrentMenuIndex: function findCurrentMenuIndex(menuList, id) {
                if (!menuList || !id || id.length == 0) {
                    return -1;
                }
                return _.findIndex(menuList, {
                    id: id
                });
            },
            /**
             * 展示通知，目前是两种通知框
             * @param data
             */
            showNotification: function showNotification(data) {
                var _this = this;
                if (typeof data == 'undefined') return;
                // show_mode 通知框的展示方式,整型，0-不通知，1-系统通知框，2-自定义通知框
                if (data.show_mode == 1) {
                    if (window.Notification) {
                        // permission granted-允许通知， denied-拒绝通知
                        if (Notification.permission == 'granted') {
                            this.getSystemNotification(data);
                        } else if (Notification.permission != 'denied') {
                            // 询问用户是否同意开启通知
                            Notification.requestPermission().then(function (permission) {
                                if (permission == 'granted') {
                                    _this.getSystemNotification(data);
                                } else if (permission == 'denied') {
                                    // 是否需要在页面上提示用户同意？？？
                                }
                            });
                        }
                    }
                } else if (data.show_mode == 2) {
                        // 将此消息放至自定义消息队列中
                        this.internalNotifyList.push(data);
                    }
                // 启用语音播报,将数据放置播报数组中
                // voice 语音播报的内容 字符串类型，可以是文字或者一个语音地址，为空则不播报  由voice_type决定此属性性质（为空字符串则不播报）
                if (data.voice && data.voice.length > 0) {
                    var audioParentEl = document.getElementsByName("eventPage");
                    if (audioParentEl && audioParentEl.length > 0) {
                        var eventListEl = audioParentEl[0];
                        if (eventListEl && eventListEl.contentWindow && eventListEl.contentWindow.vm.audioSrc) {
                            // voice_type 语音播报的内容类型 整型，0-tts(文字转语音)，1-语音文件路径
                            var audioValue = data.voice;
                            if (data.voice_type == 0) {
                                var fileName = Math.random(new Date().getTime() / 1000).toString().slice(2);
                                audioValue = serverIp + '/api/v2/tts?uuid=' + fileName + '&text=' + audioValue;
                            }
                            eventListEl.contentWindow.vm.audioSrc.push({
                                key: 'notification-voice',
                                value: audioValue
                            });
                        }
                    }
                }
            },
            /**
             * 获取系统通知框对象，并注册点击事件
             * @param data 通知的消息数据，title-通知框的标题，content-通知框的内容 字符串类型，弹窗显示的内容
             * @returns {*} 通知框对象
             */
            getSystemNotification: function getSystemNotification(data) {
                var notification = new Notification(data.title, {
                    body: data.content,
                    icon: "./image/notification-logo.png"
                });
                var _this = this;
                notification.onclick = function () {
                    if (data.url && data.url.length > 0) {
                        _this.openPageByNotification(data);
                        this.close(); // 关闭当前条通知
                    }
                };
                return notification;
            },
            /**
             * 消息通知框的点击事件，打开页面或视频
             * @param data 内部通知框的值
             * @param index 第几个（针对自定义通知框消息队列）
             */
            openPageByNotification: function openPageByNotification(data, index) {
                var _this = this;
                // url  通知框点击时跳转的路径,字符串类型，用于点击通知框，跳转至对应的网页（可为空字符串，表示不可跳转）
                // url_type  通知框点击跳转的路径类型,整型，1-在当前页面跳转到目标地址，2打开新窗口，3-打开视频等（预留）
                if (data.url && data.url.length > 0) {
                    if (data.url_type == 1) {
                        window.focus();
                        showPageByUrl(this.menu.allMenu, '');
                    } else if (data.url_type == 2) {
                        window.open(data.url);
                    } else if (data.url_type == 3) {}
                }
                // 点击后将此消息从自定义消息队列中消除
                if (typeof index != 'undefined') {
                    this.internalNotifyList.splice(index, 1);
                }
                /**
                 * 根据url去跳转到当前菜单
                 * @param list 菜单列表
                 * @param parentItem 父菜单数据
                 */
                function showPageByUrl(list, parentItem) {
                    var _this4 = this;

                    if (list && list.length > 0) {
                        var _loop = function (i) {
                            var menu = list[i]; // 获取当前项
                            // 找到相同的url，表明存在可跳转菜单
                            if (menu.url == data.url) {
                                var idArr = menu.id.split("."); // 菜单id是由父菜单id.自己本身的id
                                // 先渲染一级菜单，可以直接跳转
                                _this.toggleRightMenu(_this4, idArr[0]);
                                // 跳到二级菜单，点击二级菜单(无三级菜单)
                                if (idArr.length == 2) {
                                    _this.$nextTick(function () {
                                        _this.menuInstance.toggleLevel1(menu.name, true, menu);
                                    });
                                } else if (idArr.length == 3) {
                                    // 跳到三级菜单，先展开二级菜单，再选中三级菜单
                                    _this.$nextTick(function () {
                                        _this.menuInstance.toggleLevel1(parentItem.name, true, parentItem);
                                        _this.menuInstance.toggleLevel2(menu.name, parentItem.name, menu);
                                    });
                                }
                                return {
                                    v: undefined
                                };
                            }
                            showPageByUrl(menu.subMenu, menu);
                        };

                        for (var i = 0; i < list.length; i++) {
                            var _ret = _loop(i);

                            if (typeof _ret === 'object') return _ret.v;
                        }
                    }
                }
            },
            /**
             * 自定义通知框mouseenter和mouseleave事件，显示或隐藏对应的删除按钮
             * @param ev
             */
            showInterNotificationRemove: function showInterNotificationRemove(ev) {
                if (ev.type == "mouseenter") {
                    $(ev.target).find(".p-notify-remove").show();
                } else if (ev.type == "mouseleave") {
                    $(ev.target).find(".p-notify-remove").hide();
                }
            },
            /**
             * 重启请求，弹出框确认后开始发送请求
             */
            shutDownOrReboot: function shutDownOrReboot() {
                var _this = this;
                AlertDialog.confirmBox({
                    title: i18n.reboot,
                    detail: i18n.reBootPrompt,
                    confirm: i18n.confirmBtn,
                    cancel: i18n.cancelBtn,
                    confirmFn: function confirmFn() {
                        var queryData = {
                            "commands": "reboot_system"
                        };
                        ajaxService.post(REBOOT_URL, queryData).then(function (json) {
                            if (json.error_code == "00" && json.data.commands_exec_result == 'success') {

                                // 重启就显示进度条，使用进度条提示用户重启进度，并间隔尝试重连，重连成功后跳转到登录页面。
                                var startTime = Date.now();
                                _this.progressBar = new ProgressBar(); //新建progressbar进度条
                                _this.rebootProgress(0, json.data.time_consuming, startTime);
                            } else {
                                SimpleDialog.error(i18n.operationFail);
                            }
                        }).catch(function (err) {
                            SimpleDialog.error(i18n.operationFail);
                        });
                    }
                });
            },

            /**
             * 显示进度条，使用进度条提示用户重启进度，并间隔尝试接连login，重连成功后跳转到登录页面。
             * @param loaded 已经加载
             * @param rebootTime 重启时间（经验值）,单位为秒
             * @param startTime 点击重启的开始时间
             */
            rebootProgress: function rebootProgress(loaded, rebootTime, startTime) {
                var _this = this;
                function errBack() {
                    if (++loaded >= 100) {
                        loaded = 99;
                    }
                    _this.progressBar.loading(loaded, 100);
                    setTimeout(function () {
                        _this.rebootProgress(loaded, rebootTime, startTime);
                    }, rebootTime * 10);
                }
                $.ajax({
                    url: "/api/v2/system/page_info",
                    type: "GET",
                    contentType: "*/*;charset=UTF-8",
                    async: false,
                    processData: false,
                    success: function success(data) {
                        if (data.error_code == '00') {
                            var currentTime = Date.now();
                            if (currentTime - startTime > 60000) {
                                _this.progressBar.finished();
                                SimpleDialog.success(i18n.rebootSuccess);
                            } else {
                                errBack();
                            }
                        } else {
                            errBack();
                        }
                    },
                    error: errBack
                });
            },
            /**
             * 展示还原进度条
             * @param options
             */
            showRestoreBox: function showRestoreBox(options){
                if(!options || typeof options != 'object'){
                    return;
                }
                this.restoreProgress = options;
                this.showRestoreProgressBox = true;
            },
            /**
             * 更新还原进度
             * @param step 已经进行的进度
             */
            updateRestoreProgress: function updateRestoreProgress(step, text){
                this.restoreProgress.step = step;
                if(text){
                    this.restoreProgress.text = text;
                }
            },
            /**
             * 还原完成事件
             * @param type 完成结果， success/fail
             * @param text 展示的文字
             * @param btnFun 确认按钮的点击事件
             */
            restoreFinish: function restoreFinish(type, text, btnFun){
                var _this = this;
                text = text ? text: "";
                switch (type){
                    case 'success':
                        this.restoreProgress.step = this.restoreProgress.total;
                        this.restoreProgress.text = text;
                        break;
                    case 'fail':
                        this.showRestoreProgressBox = false;
                        break;
                }
                this.showRestoreBtn = true;
                $("#restoreConfirmBtn").click(function(){
                    if(btnFun && typeof btnFun == 'function'){
                        btnFun();
                    }
                    _this.showRestoreProgressBox = false;
                });

            },
        },
        watch: {
            'eventBar': function eventBar(val) {
                if (val) {
                    this.sysSetting = false;
                    this.globalClick.addListener();
                } else {
                    this.globalClick.removeListener();
                }
            },
            'menu.current': function menuCurrent(val) {
                this.frameSrc = this.getFrameUrl(val);
                var currentIndex = this.findCurrentMenuIndex(this.menu.allMenu, val);
                renderLeftMenu(this.menu.allMenu[currentIndex].subMenu, this);
            }
        }
    });
    window.getPageConfigUpdate = function () {
        vm.getPageConfig();
    };
    window.updateCount = function (count) {
        vm.dataInfo.warn = count;
        if (vm.dataInfo.warn == 0) {
            $(".p-main__header__option-up__warn").addClass("p-main__header__option-up__warn_empty");
        } else {
            $(".p-main__header__option-up__warn").removeClass("p-main__header__option-up__warn_empty");
        }
    };
    window.updateFrame = function (string, type, parentId) {
        var prev = vm.menu.current;
        var monitorIndex = _.findIndex(vm.menu.allMenu, {
            tag: 'monitorInfo'
        });
        if (monitorIndex > -1) {
            vm.menu.current = 'monitorInfo';
            vm.frameSrc = vm.menu.allMenu[monitorIndex].url;
            if (prev === 0) {
                updateFrameMethod(vm, string, type, parentId);
            } else {
                setTimeout(function () {
                    return updateFrameMethod(vm, string, type, parentId);
                }, 5000);
            }
        }
    };

    window.showDialog = function (msg, time, type) {
        SimpleDialog.showBox({
            boxType: type,
            time: time,
            text: msg
        });
        $(".p-eventList__float-bar").append($(".simple-dialog-container"));
    };

    window.updateLeftMenu = function (k, url) {
        function findUrl(arr, url) {
            var result = {
                level1: null,
                level2: null
            };
            arr.forEach(function (i, index) {
                if (i.subMenu) {
                    i.subMenu.forEach(function (j, index2) {
                        if (j.url === url) {
                            result.level1 = i.name;
                            result.level2 = j.name;
                        }
                    });
                } else if (i.url === url) {
                    result.level1 = i.name;
                }
            });
            return result;
        }
        if (k == vm.menu.current) {
            var result = findUrl(vm.menu.allMenu[k].subMenu, url);
            if (result.level1) {
                renderLeftMenu(vm.menu.allMenu[k].subMenu, vm, result);
            }
        }
    };
    window.closeEventColumn = vm.headOptionClick;

    function updateFrameMethod(vm, string, type, parentId) {
        var htView = vm.$els.rightContent.contentWindow;
        if (type === 'device') {
            (function () {
                var resource_id = string; //'0_982_1_1_0';
                getCIItem([resource_id], ["ci_type", "import_type"]).then(function (json) {
                    var data = json[0];
                    if (!data || !data.attributes) {
                        eventBarError();
                        return;
                    }
                    var ciType = data.attributes.ci_type;
                    if (!ciType) {
                        eventBarError();
                        return;
                    }
                    var targetId = ciType == '3' ? parentId : resource_id;
                    var importType = data.attributes.import_type;
                    if (ciType == '2' && importType && importType == '1') {
                        getRelationId(targetId, '14', true).then(function (json) {
                            var relation = json[0];
                            if (relation && relation.resource_id1) {
                                targetId = relation.resource_id1;
                            }
                            getCIItem([targetId], ["template_page"]).then(function (json) {
                                var data = json[0];

                                var templatePage = data.attributes.template_page || {};
                                if (_.isEmpty(templatePage)) {
                                    eventBarError();
                                    return;
                                }
                                try {
                                    htView.equipCommTemplate.init(targetId, templatePage.equipType, templatePage.templateType);
                                } catch (e) {
                                    console.info(e);
                                    setTimeout(function () {
                                        return updateFrameMethod(vm, string, type, parentId);
                                    }, 2000);
                                }
                            });
                        });
                    } else {
                        getCIItem([targetId], ["template_page", "ci_type"]).then(function (json) {
                            var data = json[0];

                            var templatePage = data.attributes.template_page || {};
                            var ciType = data.attributes.ci_type;
                            if (ciType === "5") {
                                try {
                                    htView.getDataByNodeId(targetId, false);
                                } catch (e) {
                                    console.info(e);
                                    setTimeout(function () {
                                        return updateFrameMethod(vm, string, type, parentId);
                                    }, 2000);
                                }
                            } else {
                                if (_.isEmpty(templatePage)) {
                                    eventBarError();
                                    return;
                                }
                                try {
                                    htView.equipCommTemplate.init(targetId, templatePage.equipType, templatePage.templateType);
                                } catch (e) {
                                    console.info(e);
                                    setTimeout(function () {
                                        return updateFrameMethod(vm, string, type, parentId);
                                    }, 2000);
                                }
                            }
                        });
                    }
                });
            })();
        } else {
            (function () {
                var event_location = string.split("/").slice(0, string.split("/").length - 1); //'project_root/0_0_37/0_982/0_982_1_1_0'.split("/");
                getCIItem(event_location, ["ci_type"]).then(function (data) {
                    if (!data.length) return;
                    var ciTypes = [];
                    _.each(data, function (item) {
                        var index = _.indexOf(event_location, item.resource_id);
                        if (index > -1) ciTypes[index] = item.attributes.ci_type;
                    });
                    // let spaceIndex = _.findLastIndex(ciTypes, item => item === "5");
                    var spaceIndex = ciTypes.length - 1;
                    if (spaceIndex < 0) {
                        spaceIndex = 0;
                    }
                    try {
                        htView.getDataByNodeId(event_location[spaceIndex], false);
                    } catch (e) {
                        console.info(e);
                        setTimeout(function () {
                            return updateFrameMethod(vm, string, type, parentId);
                        }, 2000);
                    }
                });
            })();
        }
    }

    function eventBarError() {
        AlertDialog.confirmBox({
            title: i18n.warning,
            detail: i18n.eventBarError,
            confirm: i18n.confirmBtn,
            confirmFn: function confirmFn() {
                vm.eventBar = true;
            }
        });
    }

    window.updateEventBarShow = function () {
        vm.eventBar = !vm.eventBar;
    };
    function getCIItem(resId, output) {
        var option = {
            "output": output,
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "in",
                    "value": resId
                }]
            }]
        };
        return ajaxService.postAsync(CMDB_RESOURCES_ITEMS_URL, option).then(function (json) {
            if (json.error_code === '00') {
                return json.data.resources;
            }
        })['catch'](function (err) {});
    }

    function getRelationId(resId, relationCode, reverse) {
        var option = {
            "relation_code": relationCode
        };
        if (reverse) {
            option.resource_id2 = [resId];
        } else {
            option.resource_id = [resId];
        }
        return ajaxService.postAsync(CMDB_RESOURCES_MULTI_RELATIONS_URL, option).then(function (json) {
            if (json.error_code === "00") {
                return json.data.relations;
            }
        })['catch'](function (err) {});
    }

    function getCurrentLevel(items, index) {
        index = index ? index : 0;
        var level1 = items[index].name,
            level2 = null,
            children = items[index].subMenu;

        if (children && children.length > 0) {
            level2 = children[0].name;
        }

        return {
            level1: level1,
            level2: level2
        };
    }
    function renderLeftMenu(config, vm, result) {
        if (!config) return;

        vm.menuInstance = LeftMenu(document.querySelector('#js-leftMenu'), config, result, function (item) {
            vm.frameSrc = '';
            vm.$nextTick(function () {
                vm.frameSrc = item.url;
            });
        });
    }

    function logout() {
        if (userGusid) {
            (function () {
                var date = new Date();
                date.setTime(date.getTime() - 60 * 60 * 1000);
                var option = {
                    "session": userGusid
                };
                vm.closeWebSocket();
                ajaxService.postAsync(AUTH_SSO_LOGOUT_URL, option).then(function (json) {
                    if (json.error_code === "00") {
                        document.cookie = "X_GU_SID=;path=/" + ";expires=" + date.toUTCString();
                        document.cookie = "USER_ID=;path=/" + ";expires=" + date.toUTCString();
                        document.cookie = "ACCOUNT=;path=/" + ";expires=" + date.toUTCString();
                        document.cookie = "USER_NAME=;path=/" + ";expires=" + date.toUTCString();
                        window.location.replace("/page/login/login.html");
                        return true;
                    }
                })['catch'](function (err) {});
            })();
        } else {
            window.location.replace("/page/login/login.html");
            return true;
        }
    }

    function getCookie(cname) {
        var name = cname + "=";
        var ca = document.cookie.split(';');

        for (var i = 0; i < ca.length; i++) {
            var c = ca[i];
            while (c.charAt(0) == ' ') c = c.substring(1);
            if (c.indexOf(name) != -1) return c.substring(name.length, c.length);
        }
        return "";
    }

    function globalClick(vm) {
        var oBar = document.querySelector("#event_bar");
        var bodyClick = function bodyClick(ev) {
            if (!isNodeContained(ev.target, oBar)) {
                vm.eventBar = false;
            }
        };
        var _addListener = function _addListener() {
            document.body.addEventListener('click', bodyClick);
        };
        var _removeListener = function _removeListener() {
            document.body.removeEventListener('click', bodyClick);
        };
        return {
            addListener: function addListener() {
                oBar && oBar.removeEventListener('transitionend', _removeListener);
                oBar && oBar.addEventListener('transitionend', _addListener);
            },
            removeListener: function removeListener() {
                oBar && oBar.removeEventListener('transitionend', _addListener);
                oBar && oBar.addEventListener('transitionend', _removeListener);
            }
        };
    }

    function globalClick2(vm) {
        var oBar = document.querySelector(".p-sysSetting");
        var bodyClick = function bodyClick(ev) {
            if (!isNodeContained(ev.target, oBar)) {
                vm.sysSetting = false;
            }
        };
        var _addListener2 = function _addListener2() {
            document.body.addEventListener('click', bodyClick);
        };
        var _removeListener2 = function _removeListener2() {
            document.body.removeEventListener('click', bodyClick);
        };
        return {
            addListener: function addListener() {
                oBar.removeEventListener('transitionend', _removeListener2);
                oBar.addEventListener('transitionend', _addListener2);
            },
            removeListener: function removeListener() {
                oBar.removeEventListener('transitionend', _addListener2);
                oBar.addEventListener('transitionend', _removeListener2);
            }
        };
    }

    function isNodeContained(contained, container) {
        return contained === container ? false : container.contains(contained);
    }

    function renderMenuName(menuList) {
        menuList.forEach(function (menu) {
            if (i18n[menu.name]) {
                menu.name = i18n[menu.name];
            } else {
                menu.name = menu.title;
            }

            if (menu.subMenu && menu.subMenu.length > 0) {
                renderMenuName(menu.subMenu);
            }
        });
    }

    //从服务器中获取当前token并替换url中的token占位符
    function replaceTokenHolder(requestUrl) {
        var reg = /{{\w+}}/g;
        var user_id = getCookie("USER_ID");
        var replaceUrl;
        $.ajax({
            url: "/api/v2/auth/employee?" + user_id + "",
            type: "get",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function success(obj) {
                if (obj.error_code == "00") {
                    replaceUrl = requestUrl + ('&token=' + obj.data.token);
                } else {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: "服务器内部出错！"
                    });
                }
            },
            error: function error(XMLHttpRequest) {
                SimpleDialog.showBox({
                    boxType: 'error',
                    time: 2000,
                    text: "获取token请求出错！"
                });
            }
        });

        return replaceUrl;
    }

    // 获取用户信息，得到用户自定义菜单，对菜单进行排序
    function getUserInfo() {
        $.ajax({
            url: "/api/v2/auth/employee?id=" + user_id[1],
            type: "get",
            contentType: "*/*;charset=UTF-8",
            async: false,
            processData: false,
            success: function success(json) {
                if (json.error_code == "00") {
                    if (json.data.menu) {
                        (function () {
                            showIds = json.data.menu.showIds ? json.data.menu.showIds : [];
                            hideIds = json.data.menu.hideIds ? json.data.menu.hideIds : [];
                            var orderList = [];

                            // 过滤不感兴趣的菜单项
                            showMenuList = Menu.TOP_MENU.filter(function (i) {
                                return hideIds.indexOf(i.id) == -1;
                            });
                            showIds.forEach(function (i) {
                                var menuIndex = _.findIndex(showMenuList, {
                                    id: i
                                });
                                if (menuIndex > -1) {
                                    orderList.push(showMenuList[menuIndex]);
                                    showMenuList.splice(menuIndex, 1);
                                }
                            });
                            showMenuList = orderList.concat(showMenuList);
                        })();
                    } else {
                        showMenuList = Menu.TOP_MENU;
                    }
                } else {
                    SimpleDialog.error("获取信息失败");
                }
            },
            error: function error(XMLHttpRequest) {
                SimpleDialog.error("获取信息失败");
            }
        });
    }

    window.updateEventListHeight = function (maxed) {
        vm.eventList.y = maxed ? 100 : (window.innerHeight - 100) / 2 + 100;
        vm.eventList.prevY = vm.eventList.y;
    };

    window.loadingData = new loading();

}, function (err) {
    var modules = ['/api/v2/auth/menu/navmenu.js', '/api/v2/system/info/env.js', 'event_config'];
    var _flag = err.requireModules && modules.some(function (i) {
        return err.requireModules.indexOf(i) > -1;
    });
    if (_flag) {
        window.location.replace("/page/login/login.html");
    }
});
