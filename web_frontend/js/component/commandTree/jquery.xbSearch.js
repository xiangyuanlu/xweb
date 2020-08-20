;
(function ($) {
    /**
     * 基础配置
     * @type {Object}
     */
    var _setting = {
        data: [],
        async: {
            enable: true,
            contentType: 'application/json',
            url: '',
            type: 'POST',
            filterMethod: null,
            autoParam: '',
            otherParam: []
        },
        callback: {
            onItemClick: null
        }
    };

    /**
     * DOM操作方法
     * @type {Object}
     */
    var view = {
            /**
             * 创建html
             * @param  {[DOM]} obj     jquery DOM对象
             * @return {[void]}
             */
            createNodes: function (obj, placeholder) {
                var html = [];
                view.makeMainNodeBefore(html, placeholder);
                view.makeMainNodeAfter(html);
                obj.append(html.join(""));
            },

            /**
             * 加载匹配项
             * @param  {[Object]} setting 配置参数
             * @return {[Array]} 匹配结果
             */
            syncNode: function (setting) {
                if (!!setting.async.enable) {
                    var obj = {},
                        otherParam = setting.async.otherParam;

                    obj[setting.async.autoParam] = $("#" + consts.id + "_input").val();
                    for (var i = 0; i < otherParam.length; i += 2) {
                        obj[otherParam[i]] = otherParam[i + 1];
                    }

                    $.ajax({
                        contentType: setting.async.contentType,
                        url: setting.async.url,
                        type: setting.async.type,
                        async: true,
                        data: JSON.stringify(obj),
                        success: function (respond) {
                            consts.setting.data = consts.setting.async.filterMethod ? consts.setting.async.filterMethod(respond) : respond;
                            view.ajaxCallback();
                        },
                        error: function (err) {
                            view.ajaxCallback();
                            console.error(err);
                        }
                    });
                } else {
                    consts.setting.data = consts.setting.async.filterMethod ? consts.setting.async.filterMethod($("#" + consts.id + "_input").val()) : [];
                    view.ajaxCallback();
                }
            },

            /**
             * 远程搜索处理函数
             * @return {[void]}
             */
            ajaxCallback: function () {
                if (consts.setting.data.length === 0) {
                    $("#" + consts.id + "_unfind").show();
                    $("#" + consts.id + "_search").hide();
                } else {
                    var html = [];
                    view.makeMainNode(html, consts.setting.data);
                    $("#" + consts.id + "_unfind").hide();
                    $("#" + consts.id + "_search").empty().show().append(html.join(""));
                }
                $("#" + consts.id + "_icon").css({
                    "backgroundImage": "url(/js/component/commandTree/imgs/search.png)"
                });
            },

            /**
             * 创建html
             * @param  {[Array]} html html结构容器
             * @return {[void]}
             */
            makeMainNodeBefore: function (html, placeholder) {
                html.push("<div class='", consts.className.inputWrap, "'><i class='", consts.className.icon, "' id='", consts.id, "_icon'></i>",
                    "<input type='text' class='", consts.className.inputStyle,"'placeholder='",placeholder ,"' id='", consts.id, "_input'/>",
                    "<ul class='", consts.className.search, " ", consts.className.searchNotFound, "' id='", consts.id, "_unfind'>",
                    "<li class='", consts.className.searchItem, "'>", tools.isZhLanguage() ? "无匹配数据" : "No matching data!", "</li></ul>",
                    "<ul class='", consts.className.search, "' id='", consts.id, "_search'>");
            },

            /**
             * 创建html主体结构
             * @param  {[Array]} html  html结构容器
             * @param  {[Array]} datas 远程所搜结构
             * @return {[void]}
             */
            makeMainNode: function (html, datas) {
                if (datas.length > 0) {
                    for (var i in datas) {
                        var data = datas[i];
                        html.push("<li class='", consts.className.searchItem, "' data-index='", i, "' data-name='", data.name, "'>",
                            "<span class='", consts.className.searchItemCommon, " ", consts.className.searchItemLeft, "' title='", data.name, "'>",
                            data.name, "</span>", "<span class='", consts.className.searchItemCommon, " ", consts.className.searchItemRight,
                            "' title='", data.locationName, "'>", data.locationName, "</span></li>");
                    }
                }
            },

            /**
             * 闭合html标签
             * @param  {[Array]} html html结构容器
             * @return {[void]}
             */
            makeMainNodeAfter: function (html) {
                html.push("</ul>", "</div>");
            }
        },

        /**
         * 常量
         * @type {Object}
         */
        consts = {
            className: {
                inputWrap: 'xb-input-wrap',
                icon: 'xb-icon',
                inputStyle: 'xb-input',
                search: 'xb-search',
                searchNotFound: 'xb-search-not-found',
                searchItem: 'xb-search-item',
                searchItemCommon: 'xb-search-item-common',
                searchItemLeft: 'xb-search-item-left',
                searchItemRight: 'xb-search-item-right'
            },
            id: undefined,
            setting: {}
        },

        /**
         * 工具类
         * @type {Object}
         */
        tools = {
            /**
             * 判断浏览器语言
             * @return {Boolean} true：中文;false：其他语言
             */
            isZhLanguage: function () {
                var lang = navigator.browserLanguage ? navigator.browserLanguage : navigator.language;
                return lang.indexOf('zh') === -1 ? false : true;
            },

            /**
             * 创建Id
             * @return {[String]} id
             */
            createId: function () {
                return '' + Date.now() + Math.floor(Math.random() * 10000);
            }
        },

        /**
         * 事件类
         * @type {Object}
         */
        _event = {
            /**
             * 初始化函数
             * @return {[void]}
             */
            initEvent: function () {
                var $icon = $("#" + consts.id + "_icon"),
                    $input = $("#" + consts.id + "_input"),
                    $search = $("#" + consts.id + "_search");
                _event.unbindEvent($icon, "click", handler.clickIcon);
                _event.bindEvent($icon, "click", handler.clickIcon);
                _event.unbindEvent($input, "focus", handler.inputFocus);
                _event.bindEvent($input, "focus", handler.inputFocus);
                _event.unbindEvent($input, "blur", handler.inputBlur);
                _event.bindEvent($input, "blur", handler.inputBlur);
                _event.unbindEvent($input, "keyup", handler.enterUp);
                _event.bindEvent($input, "keyup", handler.enterUp);
                _event.unbindEvent($search, "click", handler.searchClick);
                _event.bindEvent($search, "click", handler.searchClick);
            },

            /**
             * 事件绑定函数
             * @param  {[DOM Object]}   dom        jquery dom对象
             * @param  {[String]}       eventType  事件类型
             * @param  {Function}       fn         事件处理函数
             * @return {[void]}
             */
            bindEvent: function (dom, eventType, fn) {
                dom.bind(eventType, fn);
            },

            /**
             * 事件解绑函数
             * @param  {[DOM Object]}   dom         jquery dom对象
             * @param  {[String]}       eventType   事件类型
             * @param  {Function}       fn          事件处理函数
             * @return {[void]}
             */
            unbindEvent: function (dom, eventType, fn) {
                dom.unbind(eventType, fn);
            }
        },

        /**
         * 事件处理函数
         * @type {Object}
         */
        handler = {
            /**
             * 搜索事件处理函数
             * @return {[void]}
             */
            clickIcon: function () {
                setTimeout(function () {
                    var $icon = $("#" + consts.id + "_icon");
                    $icon.css({
                        "backgroundImage": "url(/js/component/commandTree/imgs/loading.gif)"
                    });
                    view.syncNode(consts.setting);
                }, 200);
            },

            /**
             * 选择事件处理函数
             * @param  {[Object]} e 事件对象
             * @return {[void]}
             */
            searchClick: function (e) {
                var index = e.target.parentNode.dataset.index,
                    name = e.target.parentNode.dataset.name,
                    $input = $("#" + consts.id + "_input"),
                    $unfind = $("#" + consts.id + "_unfind"),
                    $search = $("#" + consts.id + "_search");
                $input.val(name);
                $unfind.hide();
                $search.hide();
                consts.setting.callback.onItemClick(consts.setting.data[index]);
            },

            /**
             * 搜索框聚焦事件处理函数
             * @return {[void]}
             */
            inputFocus: function () {
                var $unfind = $("#" + consts.id + "_unfind"),
                    $search = $("#" + consts.id + "_search");
                $unfind.hide();
                $search.hide();
            },

            /**
             * 搜索框失焦事件处理函数
             * @return {[void]}
             */
            inputBlur: function () {
                setTimeout(function () {
                    var $unfind = $("#" + consts.id + "_unfind"),
                        $search = $("#" + consts.id + "_search");
                    $unfind.hide();
                    $search.hide();
                }, 200);
            },

            /**
             * 输入框Enter搜索处理函数
             * @param  {[Object]} e 事件对象
             * @return {[void]}
             */
            enterUp: function (e) {
                if (e.keyCode === 13) {
                    handler.clickIcon();
                }
            }
        };

    $.fn.xbSearch = {
        /**
         * 初始化
         * @param  {[DOM]} obj     jquery dom对象
         * @param  {[Object]} zSetting 配置参数
         * @return {[Object]}         返回方法
         */
        init: function (obj, zSetting, placeholder) {
            var setting = JSON.parse(JSON.stringify(_setting));
            $.extend(true, consts.setting, setting, zSetting);
            obj.empty(); //清空目标对象内所有HTML结构
            consts.id = tools.createId();
            if (!placeholder) {
                placeholder = tools.isZhLanguage() ? "请输入测点名称":"Please input spot name"
            }
            view.createNodes(obj,placeholder,consts.setting);
            _event.initEvent();
        }
    }
})(jQuery);