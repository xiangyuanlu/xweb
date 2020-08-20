/**
 * Created by xiaozui on 2016/5/8.
 */
'use strict';

define(['vue', 'ajax_service', 'js/component/alert_dialog/dom_kit', 'i18n!page/main/nls/vars', 'underscore', 'simple_dialog', 'css!js/component/checkbox/checkbox.css'], function (Vue, ajaxService, domKit, i18n, _, SimpleDialog) {
    var TEST_PASSWORD_CHAR = /[A-Za-z]/;
    var TEST_PASSWORD_NUMBER = /[0-9]/;
    Vue.component('tab', {
        props: {
            items: Array,
            activeIndex: {
                twoWay: true,
                type: Number,
                'default': 0
            },
            callback: {
                type: Function,
                'default': function _default() {}
            }
        },
        template: ' <div class="c-tab">\n                        <nav class="c-tab__header">\n                            <a v-for="item in items"\n                               href="javascript: void(0)"\n                               @click="tabClick($index)"\n                               class="c-tab__header__item"\n                               :class="{\'c-tab__header__item--active\': activeIndex == $index}">\n                                {{item}}\n                            </a>\n                            <span class="c-tab__ink-bar" :class="inkClass" :style="inkStyle"></span>\n                            <span class="c-tab-close" @click="closeBox">&times;</span>\n                        </nav>\n                    </div>',
        data: function data() {
            return {
                inkClass: {
                    'c-tab__ink-bar__transition-forward': false,
                    'c-tab__ink-bar__transition-backward': false
                }
            };
        },
        computed: {
            inkStyle: function inkStyle() {
                var leftGap = this.activeIndex * 126;
                return {
                    left: leftGap + 'px',
                    right: leftGap + 126 + 'px'
                };
            }
        },
        methods: {
            tabClick: function tabClick(index) {
                var dir = this.activeIndex > index;
                this.activeIndex = index;
                this.inkClass['c-tab__ink-bar__transition-forward'] = dir;
                this.inkClass['c-tab__ink-bar__transition-backward'] = !dir;
                this.callback(index);
            },
            closeBox: function closeBox() {
                this.$dispatch('hidden-sysSetting');
            }
        }
    });

    Vue.component('checked-animation', {
        template: '<div class="c-checked">\n                        <div class="c-checked__icon"> \n                            <span class="c-checked__tip"></span> \n                            <span class="c-checked__long"></span> \n                            <div class="c-checked__placeholder"></div>\n                            <div class="c-checked__fix"></div> \n                        </div>\n                    </div>',
        ready: function ready() {
            var self = this;
            domKit.addAnimationListener(this.$el, 'end', function (ev) {
                if (ev.animationName === "fadeOut") {
                    self.$dispatch('toggle-animation-status');
                }
            });
        }
    });
    var QUERY_INFO_URL = '/api/v2/auth/employee?id=';
    var EDIT_INFO_URL = '/api/v2/auth/employee';
    var EDIT_PASSWORD_URL = '/api/v2/auth/employee/change_password';
    var BASE_INFO_REGEXP = {
        'EMAIL_REGEXP': /^(([^<>()[\]\\.,;:\s@\"]+(\.[^<>()[\]\\.,;:\s@\"]+)*)|(\".+\"))@((\[[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\])|(([a-zA-Z\-0-9]+\.)+[a-zA-Z]{2,}))$/,
        'MOBILE_REGEXP': /^\d\d{7,}$/,
        'PHONE_REGEXP': /^\d+-?\d+$/
    };
    var mixin = {
        methods: {
            cancelClick: function cancelClick() {
                this.$dispatch('hidden-sysSetting');
            },
            closeWarnInfo: function closeWarnInfo() {
                this.warnInfo = '';
            }
        }
    };

    var BaseInfo = Vue.extend({
        mixins: [mixin],
        props: {
            data: {
                type: Object,
                required: true
            }
        },
        data: function data() {
            return {
                i18n: i18n,
                errAttr: '',
                warnInfo: '',
                emailError: false,
                mobileError: false,
                phoneError: false,
                oldPassword: null,
                newPassword: null,
                confirmPassword: null,
                oldPasswordError: true,
                confirmPasswordError: true,
                showButton: false,
                originalData: null
            };
        },
        template: '#base-info',
        events: {
            'cancel-box': function cancelBox() {
                this.emailError = false;
                this.mobileError = false;
                this.phoneError = false;
                this.errAttr = '';
                this.warnInfo = '';
                this.oldPassword = null;
                this.newPassword = null;
                this.confirmPassword = null;
                this.showButton = false;
                $('.p-sysSetting-edit').removeClass('p-sysSetting-edit-disabled');
                $('.p-sysSetting__content-item input[type !="password"]').attr('readonly', true).addClass('p-sysSetting-read');
            }
        },
        methods: {
            confirmClick: function confirmClick() {
                var _this = this;

                if (this.emailError || this.mobileError || this.phoneError) {
                    this.warnInfo = i18n.validErr;
                    this.errAttr = this.emailError ? 'email' : this.mobileError ? 'mobile' : 'phone';
                    return;
                }
                var option = {
                    "id": this.data.id,
                    "email": this.data.email,
                    "mobile": this.data.mobile,
                    "phone": this.data.phone
                };
                var changeInfo = false;
                Object.keys(option).map(function (i) {
                    if (_this.originalData[i] != _this.data[i]) {
                        changeInfo = true;
                    }
                });
                if (changeInfo) {
                    ajaxService.postAsync(EDIT_INFO_URL, option).then(function (msg) {
                        if (msg.error_code === "00") {
                            _this.originalData = JSON.parse(JSON.stringify(_this.data));
                            // 修改密码
                            _this.changePassword();
                        } else {
                            _this.warnInfo = i18n.updateFailed;
                        }
                    })['catch'](function (err) {
                        _this.warnInfo = i18n.updateFailed;
                    });
                } else {
                    this.changePassword();
                }
            },
            // 修改密码事件
            changePassword: function changePassword() {
                var _this2 = this;

                // 判断是不是全选
                var allFilled = ['oldPassword', 'newPassword', 'confirmPassword'].every(function (key) {
                    return _this2[key];
                });

                if (allFilled) {
                    if (this.oldPasswordError || this.confirmPasswordError) {
                        this.warnInfo = i18n.validErr;
                        return;
                    }
                    var option = {
                        "old_password": this.oldPassword,
                        "new_password": this.newPassword
                    };
                    ajaxService.postAsync(EDIT_PASSWORD_URL, option).then(function (msg) {
                        if (msg && msg.error_code === "00") {
                            _this2.$dispatch('toggle-animation-status', i18n.loginByNewPassword);
                            setTimeout(function () {
                                // cookie, 重新登录
                                var date = new Date();
                                date.setTime(date.getTime() - 60 * 60 * 1000);
                                document.cookie = "X_GU_SID=;path=/" + ";expires=" + date.toUTCString();
                                document.cookie = "USER_ID=;path=/" + ";expires=" + date.toUTCString();
                                document.cookie = "ACCOUNT=;path=/" + ";expires=" + date.toUTCString();
                                document.cookie = "USER_NAME=;path=/" + ";expires=" + date.toUTCString();
                                window.location.replace("/page/login/login.html");
                            }, 3000);
                        } else {
                            _this2.oldPasswordError = true;
                            _this2.warnInfo = i18n.validOPWErr;
                            _this2.errAttr = 'oldPassword';
                        }
                    })['catch'](function (err) {
                        _this2.oldPasswordError = true;
                        if (err.status == 400) {
                            _this2.warnInfo = i18n.validOPWErr;
                        } else {
                            _this2.warnInfo = i18n.updateFailed;
                        }
                        _this2.errAttr = 'oldPassword';
                    });
                } else {
                    var nullAll = ['oldPassword', 'newPassword', 'confirmPassword'].every(function (key) {
                        return !_this2[key];
                    });
                    if (!nullAll) {
                        this.warnInfo = i18n.validFullErr;
                    } else {
                        this.$dispatch('toggle-animation-status');
                    }
                }
            },
            validFunction: function validFunction(Attr) {
                var regexp = BASE_INFO_REGEXP[Attr.toUpperCase() + '_REGEXP'],
                    attr = Attr.toLowerCase(),
                    txt = 'valid' + Attr + 'Err',
                    attrError = Attr.toLowerCase() + 'Error';
                if (!this.data[attr]) {
                    this.warnInfo = '';
                    this.errAttr = '';
                    this[attrError] = false;
                    return;
                }
                if (regexp.test(this.data[attr])) {
                    this.warnInfo = '';
                    this.errAttr = '';
                    this[attrError] = false;
                } else {
                    this.warnInfo = i18n[txt];
                    this.errAttr = attr;
                    this[attrError] = true;
                }
            },
            changOldPassword: function changOldPassword() {
                this.oldPasswordError = false;
                this.showButton = true;
                if ([i18n.validErr, i18n.validOPWErr, i18n.validFullErr, i18n.updateFailed].indexOf(this.warnInfo) > -1) {
                    this.warnInfo = '';
                    this.errAttr = '';
                }
                if (this.oldPassword != this.newPassword && this.newPassword == this.confirmPassword) {
                    this.confirmPasswordError = false;
                    this.warnInfo = '';
                    this.errAttr = '';
                }
                if (this.newPassword == this.oldPassword) {
                    this.confirmPasswordError = true;
                    this.warnInfo = i18n.passwordSame;
                    this.errAttr = 'newPassword';
                }
            },
            validChangePassword: function validChangePassword() {
                this.showButton = true;
                if (this.newPassword < 8 || !TEST_PASSWORD_CHAR.test(this.newPassword) || !TEST_PASSWORD_NUMBER.test(this.newPassword)) {
                    this.confirmPasswordError = true;
                    this.warnInfo = i18n.passwordLimit;
                    this.errAttr = 'newPassword';
                    return;
                }
                if (this.newPassword == this.oldPassword) {
                    this.confirmPasswordError = true;
                    this.warnInfo = i18n.passwordSame;
                    this.errAttr = 'newPassword';
                    return;
                }
                if (this.newPassword === this.confirmPassword) {
                    this.confirmPasswordError = false;
                    this.warnInfo = '';
                    this.errAttr = '';
                } else {
                    this.confirmPasswordError = true;
                    this.warnInfo = i18n.validCPWErr;
                    this.errAttr = 'newPassword';
                }
            },
            /**
             * 编辑按钮的点击事件
             * @param ev
             */
            editBaseInfo: function editBaseInfo(ev) {
                this.showButton = true;
                $(ev.target).addClass('p-sysSetting-edit-disabled');
                $('.p-sysSetting__content-item  input[type!="password"]').removeAttr("readonly").removeClass('p-sysSetting-read');
            }
        },
        watch: {
            data: function data(val) {
                if (!this.originalData) {
                    this.originalData = JSON.parse(JSON.stringify(val));
                }
            }
        }
    });

    var customNavigation = Vue.extend({
        mixins: [mixin],
        props: {
            data: {
                type: Object
            }
        },
        data: function data() {
            return {
                i18n: i18n,
                topMenuList: [], // 获取到的用户菜单信息
                showMenuList: [], // 顺序存放用户排序后的菜单信息数组
                hideMenuList: [], // 存放不感兴趣的菜单信息数组
                showMenuIds: [], // 顺序存放用户排序后的菜单id
                hideMenuIds: [], // 存放不感兴趣的菜单的id
                oldList: null, // 存放原有菜单数据(用于关闭弹窗/取消操作)
                currentItem: null
            };
        },
        template: '#custom-navigation',
        created: function created() {
            this.topMenuList = this.$parent.$parent.menu;
            // 获取用户自定义菜单id数组，如果数据不存在，则所有数据都在可视区域中
            var self = this;
            if (this.data.menu) {
                this.showMenuIds = this.data.menu.showIds ? this.data.menu.showIds : [];
                this.hideMenuIds = this.data.menu.hideIds ? this.data.menu.hideIds : [];
                var allMenuList = JSON.parse(JSON.stringify(this.topMenuList.allMenuList));
                // 可视区域中排序
                for (var i = 0; i < this.showMenuIds.length; i++) {
                    var showIndex = _.findIndex(allMenuList, {
                        id: self.showMenuIds[i]
                    });
                    if (showIndex > -1) {
                        this.showMenuList.push(allMenuList[showIndex]);
                        allMenuList.splice(showIndex, 1);
                    }
                }
                // 不感兴趣区域菜单排序
                for (var j = 0; j < this.hideMenuIds.length; j++) {
                    var hideIndex = _.findIndex(allMenuList, {
                        id: self.hideMenuIds[j]
                    });
                    if (hideIndex > -1) {
                        this.hideMenuList.push(allMenuList[hideIndex]);
                        allMenuList.splice(hideIndex, 1);
                    }
                }
                // 没有分配的菜单，默认放在可视区域区
                this.showMenuList = this.showMenuList.concat(allMenuList);
                this.showMenuIds = this.showMenuIds.concat(allMenuList.map(function (i) {
                    return i.id;
                }));
            } else {
                this.showMenuList = JSON.parse(JSON.stringify(this.topMenuList.allMenuList));
                this.showMenuIds = this.showMenuList.map(function (i) {
                    return i.id;
                });
            }
            // 深拷贝旧数据，用于关闭和取消的时候恢复上一次保存的数据
            this.oldList = {
                showList: JSON.parse(JSON.stringify(this.showMenuList)),
                showIds: JSON.parse(JSON.stringify(this.showMenuIds)),
                hideList: JSON.parse(JSON.stringify(this.hideMenuList)),
                hideIds: JSON.parse(JSON.stringify(this.hideMenuIds))
            };
        },
        events: {
            'cancel-box': function cancelBox() {
                // 恢复上一次保存的数据
                var oldList = JSON.parse(JSON.stringify(this.oldList));
                this.showMenuList = oldList.showList;
                this.showMenuIds = oldList.showIds;
                this.hideMenuList = oldList.hideList;
                this.hideMenuIds = oldList.hideIds;
            }
        },
        methods: {
            customConfirmClick: function customConfirmClick() {
                var _this3 = this;

                var option = {
                    "id": this.data.id,
                    "menu": { showIds: this.showMenuIds, hideIds: this.hideMenuIds }
                };
                ajaxService.postAsync(EDIT_INFO_URL, option).then(function (msg) {
                    if (msg.error_code === "00") {
                        _this3.$dispatch('toggle-animation-status');
                        setTimeout(function () {
                            window.location.reload();
                        }, 1500);
                    } else {
                        _this3.warnInfo = i18n.updateFailed;
                    }
                })['catch'](function (err) {
                    _this3.warnInfo = i18n.updateFailed;
                });
            },
            // 恢复初始值事件，不感兴趣区清空，所有菜单按照默认顺序去排序
            recoverMenuList: function recoverMenuList() {
                this.showMenuList = JSON.parse(JSON.stringify(this.topMenuList.allMenuList));
                this.showMenuIds = this.showMenuList.map(function (i) {
                    return i.id;
                });
                this.hideMenuList = [];
                this.hideMenuIds = [];
            },
            // 开始拖拽
            menuItemDragStartEvent: function menuItemDragStartEvent(ev, item) {
                ev.dataTransfer.clearData('text');
                $(".insert-pointer").remove();
                ev.dataTransfer.effectAllowed = 'move'; // 移动图标
                ev.dataTransfer.setData('text', JSON.stringify(item));
                this.currentItem = item;
                $(ev.target).addClass('p-sysSetting-menu-current');
                return true;
            },
            menuItemDragOverEvent: function menuItemDragOverEvent(ev) {
                ev.preventDefault();
                var insetEL = $('.insert-pointer');
                if (insetEL.length == 0) {
                    $('html').append('<span class="insert-pointer"></span>');
                }
                var targetEl = $(ev.target);
                var positionTop = ev.pageY;
                var positionLeft = ev.pageX + 1;
                // 将光标方放到最后
                if (targetEl.hasClass('p-sysSetting-menu') || targetEl.hasClass('p-sysSetting-menu-uninterested')) {
                    var lastItem = targetEl.find('.p-sysSetting-menu-item:last-child');
                    if (lastItem.length == 0) {
                        lastItem = $('.uninterested-text');
                    }
                    positionTop = lastItem.offset().top;
                    positionLeft = lastItem.offset().left + lastItem.width() + 10;
                } else if (targetEl.hasClass('p-sysSetting-menu-content')) {
                    var parentElPosition = targetEl.parent().offset();
                    positionTop = parentElPosition.top;
                    positionLeft = parentElPosition.left - 10;
                }
                insetEL.css({
                    top: positionTop,
                    left: positionLeft
                });
                return true;
            },
            // 结束拖拽
            menuItemDragEndEvent: function menuItemDragEndEvent(ev) {
                ev.preventDefault();
                ev.dataTransfer.clearData('text');
                $('.insert-pointer').remove();
                $(ev.target).removeClass('p-sysSetting-menu-current');
                return false;
            },
            // 鼠标松开在菜单展示区内。（1）展示区内的自移动位置 （2）从不感兴趣区移动到展示区
            menuItemDrop: function menuItemDrop(ev) {
                ev.preventDefault();
                $('.insert-pointer').remove();
                this.changeItem(ev, this.showMenuList, this.showMenuIds, this.hideMenuList, this.hideMenuIds);
                return false;
            },
            // 鼠标松开在不感兴趣区内
            unInterestedItemDrop: function unInterestedItemDrop(ev) {
                ev.preventDefault();
                $('.insert-pointer').remove();
                this.changeItem(ev, this.hideMenuList, this.hideMenuIds, this.showMenuList, this.showMenuIds);
                return false;
            },
            /**
             * 变换菜单项的位置
             * @param ev 目标事件对象
             * @param targetList 目标list
             * @param targetIds 目标Ids
             * @param sourceList 来源List
             * @param sourceIds 来源Ids
             */
            changeItem: function changeItem(ev, targetList, targetIds, sourceList, sourceIds) {
                var item = ev.dataTransfer.getData('text');
                var targetEl = $(ev.target);
                if (item) {
                    item = JSON.parse(item);
                    var targetIndex = targetIds.indexOf(item.id);
                    // showIndex = -1 表示不同区域的移动，showIndex > -1表示同区域移动位置
                    if (targetIndex == -1) {
                        var sourceIndex = sourceIds.indexOf(item.id); // 在另一个区域查找
                        if (sourceIndex > -1) {
                            sourceList.splice(sourceIndex, 1);
                            sourceIds.splice(sourceIndex, 1);
                            if (targetEl.hasClass('p-sysSetting-menu-item') || targetEl.hasClass('p-sysSetting-menu-item')) {
                                var oldId = targetEl[0].id || targetEl.find('.p-sysSetting-menu-content')[0].id;
                                var oldIndex = targetIds.indexOf(oldId);
                                targetList.splice(oldIndex, 0, item);
                                targetIds.splice(oldIndex, 0, item.id);
                            } else {
                                targetList.push(item);
                                targetIds.push(item.id);
                            }
                        }
                    } else {
                        // 先把原有的删掉
                        targetList.splice(targetIndex, 1);
                        targetIds.splice(targetIndex, 1);
                        // 说明选中的是菜单项，直接进行交换
                        if (targetEl.hasClass('p-sysSetting-menu-item') || targetEl.parent('.p-sysSetting-menu-item').length > 0) {
                            var oldId = targetEl[0].id || targetEl.find('.p-sysSetting-menu-content')[0].id;
                            var oldIndex = targetIds.indexOf(oldId);
                            // 相等表示拖拽的和放下的是同一个，还是在原位
                            if (oldId == item.id) {
                                targetList.splice(targetIndex, 0, item);
                                targetIds.splice(targetIndex, 0, item.id);
                            } else {
                                if (oldIndex > -1) {
                                    targetList.splice(oldIndex, 0, item);
                                    targetIds.splice(oldIndex, 0, item.id);
                                }
                            }
                        } else {
                            targetList.push(item);
                            targetIds.push(item.id);
                        }
                    }
                }
            },
            dragLeaveEvent: function dragLeaveEvent(ev) {
                if (this.currentItem) {
                    var itemPosition = $('#' + this.currentItem.id).offset();
                    var insetEL = $('.insert-pointer');
                    if (insetEL.length == 0) {
                        $('html').append('<span class="insert-pointer"></span>');
                    }

                    insetEL.css({
                        top: itemPosition.top,
                        left: itemPosition.left - 10
                    });
                }
            }
        }
    });

    var UserDefined = Vue.extend({
        mixins: [mixin],
        data: function data() {
            return {
                i18n: i18n,
                skins: ['skin-light' /*, 'skin-darken'*/],
                checkedSkin: 'skin-light'
            };
        },
        template: '#user-defined',
        methods: {
            confirmClick: function confirmClick() {
                window.current_skin_theme = this.checkedSkin;
            }
        }
    });

    var SysSetting = Vue.extend({
        props: {
            show: {
                type: Boolean,
                'default': false,
                twoWay: true
            }
        },
        data: function data() {
            return {
                activeIndex: 0,
                items: [i18n.updatePassword],
                userInfo: {}
            };
        },
        template: ' <div class="p-sysSetting-bg" v-show="show">\n                        <div class="p-sysSetting">\n                            <tab :items="items" :active-index.sync="activeIndex"></tab>\n                            <div class="p-sysSetting__container">\n                                <component keep-alive\n                                            :is="activeView"\n                                            :data="userInfo"\n                                            >\n                                </component>\n                            </div>\n                            \n                        </div>\n                    </div>',
        components: {
            'base-info': BaseInfo,
            'custom-navigation': customNavigation /*,
                                                  'user-defined': UserDefined*/
        },
        created: function created() {
            console.log('ok');
        },
        computed: {
            activeView: function activeView() {
                return ['base-info', 'custom-navigation' /*,
                                                         'user-defined'*/
                ][this.activeIndex];
            }
        },
        events: {
            'hidden-sysSetting': function hiddenSysSetting() {
                this.show = false; //tab回到第一个，弹窗不显示
                this.activeIndex = 0;
                this.$broadcast('cancel-box');
            },
            'toggle-animation-status': function toggleAnimationStatus(val) {
                var _this4 = this;

                var _text = i18n.updateSuccess;
                if (val) {
                    _text = val;
                }
                SimpleDialog.success(_text, val ? 3000 : 2000);
                setTimeout(function () {
                    _this4.show = false;
                    _this4.$broadcast('cancel-box');
                }, 1000);
            }
        },
        watch: {
            show: function show(val) {
                var _this5 = this;

                if (val) {
                    var user_id = document.cookie.match(/USER_ID=(\w+)/);
                    ajaxService.getAsync(QUERY_INFO_URL + user_id[1]).then(function (json) {
                        _this5.userInfo = json.data;
                    });
                }
            }
        }
    });

    return SysSetting;
});

//# sourceMappingURL=systemSetting.js.map
