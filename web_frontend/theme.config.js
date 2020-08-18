;
(function (f) {
    if (typeof define === "function" && define.amd) {
        define([], f);
    } else {
        f();
    }
})(function () {
    var newTheme = document.cookie.match(/THEME=(.+)/);
    if (newTheme && newTheme.length > 1) {
        newTheme = newTheme[1].split(';')[0];
        newTheme = 'theme-' + newTheme;
    }
    else {
        newTheme = 'theme-default';
    }

    var oHtml = document.documentElement,
        curTheme = oHtml.className.match(/theme-(\w+)/g);
    if (curTheme) {
        oHtml.classList.remove(curTheme[1]);
    }
    oHtml.classList.add(newTheme);
    var styleObject = null;
    //获取配置信息
    // var _data = {
    //     "where": [{
    //         "terms": [{
    //             "field": "resource_id",
    //             "operator": "eq",
    //             "value": "project_root"
    //         }]
    //     }]
    // };
    // _data = JSON.stringify(_data);
    // var httpRequest = new XMLHttpRequest();
    // httpRequest.open('POST', '/api/v2/cmdb/resources/items', true);
    // httpRequest.setRequestHeader("Content-type", "application/json");
    // httpRequest.send(_data);
    // httpRequest.onreadystatechange = function () {
    //     if (httpRequest.readyState == 4 && httpRequest.status == 200) {
    //         try {
    //             var data = JSON.parse(httpRequest.responseText);
    //             if (data && data.data && data.data.resources && data.data.resources[0].attributes) {
    //                 if (data.data.resources[0].attributes.styleObject) {
    //                     var styleObjectList = data.data.resources[0].attributes.styleObject;
    //                     var currentOpen = true;
    //                     if (data.data.resources[0].attributes.styleObject.hasOwnProperty("currentOpen")) {
    //                         currentOpen = data.data.resources[0].attributes.styleObject.currentOpen;
    //                     }
    //                     styleObject = styleObjectList.styleList[styleObjectList.currentIndex];
    //                     //localStorage.setItem("styleObject", JSON.stringify(styleObject));
    //                     //styleObject = localStorage.getItem("styleObject");
    //                     if (styleObject && currentOpen) {
    //                         oHtml.classList.add("theme-default");
    //                         //styleObject = JSON.parse(styleObject);
    //                         var style = document.createElement("style");
    //                         var cssHtml = "";
    //                         for (var i = 0; i < styleObject.configList.length; i++) {
    //                             var configName = styleObject.configList[i].configName;
    //                             if (configName == "菜单配置") {
    //                                 var topMenu = styleObject.configList[i].childList[0];//顶部菜单配置项
    //                                 cssHtml += ".theme-default .p-main__header{background:" + topMenu.list[0].value + ";border-bottom-color:" + topMenu.list[0].value + ";}";//背景颜色
    //                                 cssHtml += ".theme-default .p-main__header__menu-item--current{color:" + topMenu.list[1].value + ";}";
    //                                 cssHtml += ".theme-default .p-main__header__menu-item::before{background:" + topMenu.list[1].value + ";}";//选中文字颜色
    //                                 cssHtml += ".p-main__header__option-up__warn::after{background:" + topMenu.list[2].value + ";}";//告警提示颜色
    //                                 cssHtml += ".theme-default .more-menu__body{background:" + topMenu.list[3].value + ";border-color:" + topMenu.list[3].value + ";box-shadow:0 0 5px " + topMenu.list[3].value + ";}";//下拉框背景颜色
    //                                 cssHtml += ".theme-default .more-menu__body a:hover{background:" + topMenu.list[4].value + ";}";//悬浮背景颜色
    //                                 cssHtml += ".theme-default .more-menu__body .more-menu-current::before{background:" + topMenu.list[1].value + ";}";//下拉项选中颜色
    //                                 cssHtml += ".theme-default .more-menu__body .more-menu-current{color:" + topMenu.list[1].value + " !important;}";//下拉项选中颜色
    //                                 cssHtml += ".theme-default .more-menu__body a{border-top-color:" + topMenu.list[1].value + ";}";//下拉项选中颜色
    //                                 var leftMenu = styleObject.configList[i].childList[1];//左侧菜单配置项
    //                                 cssHtml += ".theme-default .c-leftMenu{background-color:" + leftMenu.list[0].value + ";}";//背景颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-1__item-title{color:" + leftMenu.list[1].value + ";background-color:" + leftMenu.list[2].value + ";}";//二级菜单背景颜色和文字颜色
    //                                 cssHtml += ".c-leftMenu__level-1__item::after{border-left-color: " + leftMenu.list[1].value + ";}";//文字颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-2__item{color:" + leftMenu.list[1].value + ";background-color:" + leftMenu.list[5].value + ";}";//三级菜单背景颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-2__item--current{color:" + leftMenu.list[7].value + ";background-color:" + leftMenu.list[6].value + ";}";//三级菜单选中项背景颜色和文字颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-1__no-child--current > span{color:" + leftMenu.list[4].value + ";background-color:" + leftMenu.list[3].value + ";}";//二级菜单选中项背景颜色和文字颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-1__item-title{border-bottom-color:" + leftMenu.list[8].value + ";}";//二级菜单分隔线颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-1__item{border-bottom-width:0px;border-bottom-color:" + leftMenu.list[3].value + ";}";//二级菜单分隔线颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-2__item{border-bottom-color:" + leftMenu.list[8].value + ";}";//三级菜单分隔线颜色
    //                                 cssHtml += ".theme-default .c-leftMenu__level-1__item:last-child{border-bottom-color:" + leftMenu.list[8].value + ";}";//三级菜单分隔线颜色
    //                                 cssHtml += ".theme-default #navztree{background-color:transparent;}";//iframe背景设置透明
    //                             } else if (configName == "组态区配置") {
    //                                 var tabBarMenu = styleObject.configList[i].childList[0];//导航栏配置项
    //                                 cssHtml += ".theme-default .xb-nav-bar{background-color:" + tabBarMenu.list[0].value + ";}";//基础背景颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-ul li a.nav_node_normal{color:" + tabBarMenu.list[1].value + ";}";
    //                                 cssHtml += ".theme-default ul.xb-dropdown-menu li a.normal{color:" + tabBarMenu.list[1].value + ";}";//下拉框文字颜色
    //                                 cssHtml += ".theme-default ul.xb-dropdown-menu li a:link{color:" + tabBarMenu.list[1].value + ";}";//下拉框文字颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar{color:" + tabBarMenu.list[1].value + ";border-color:" + tabBarMenu.list[4].value + ";}";//文字颜色和边框颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-ul li a.nav_node_select{color:" + tabBarMenu.list[2].value + ";}";//选中文字颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-ul li.nav-node-select{background-color:" + tabBarMenu.list[3].value + ";}";//选中背景颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-box{border-color:" + tabBarMenu.list[3].value + ";}";//下拉框外层边框颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-hist{border-right-color:" + tabBarMenu.list[4].value + ";}";//边框颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-box ul li{border-bottom-color:" + tabBarMenu.list[4].value + ";background-color:" + tabBarMenu.list[5].value + ";}";//边框颜色和下拉框左侧背景颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-box .nav-type-item{border-left-color:" + tabBarMenu.list[4].value + ";background-color:" + tabBarMenu.list[6].value + ";}";//边框颜色和下拉框右侧背景颜色
    //                                 cssHtml += ".theme-default ul.xb-dropdown-menu{border-color:" + tabBarMenu.list[4].value + ";background-color:" + tabBarMenu.list[6].value + ";}";//边框颜色和下拉框右侧背景颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-box .nav-type-item > span:hover{color:" + tabBarMenu.list[2].value + ";background-color:" + tabBarMenu.list[7].value + ";}";//悬浮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default ul.xb-dropdown-menu li a.select{color:" + tabBarMenu.list[2].value + ";background-color:" + tabBarMenu.list[7].value + ";}";//历史下拉框悬浮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .xb-nav-bar-box-none{color:" + tabBarMenu.list[1].value + ";background-color:" + tabBarMenu.list[6].value + ";}";//下拉框无节点文字和背景颜色
    //                                 var findMenu = styleObject.configList[i].childList[1];//搜索框配置项
    //                                 cssHtml += ".theme-default .xautocomplete input{background-color:" + findMenu.list[0].value + ";color:" + findMenu.list[1].value + ";border-color:" + findMenu.list[2].value + ";}";//基础背景颜色,文字颜色和边框颜色
    //                                 cssHtml += ".theme-default .ui-autocomplete .ui-menu-item a{color:" + findMenu.list[1].value + ";}";//下拉框文字颜色
    //                                 cssHtml += ".ui-autocomplete .xautocomplete-disabled{color:" + findMenu.list[1].value + " !important;}";//下拉框文字颜色
    //                                 cssHtml += ".theme-default .ui-autocomplete{border-color:" + findMenu.list[2].value + " !important;background-color:" + findMenu.list[4].value + ";}";//下拉框边框颜色和背景颜色
    //                                 cssHtml += ".theme-default .ui-autocomplete .ui-menu-item:hover a{color:" + findMenu.list[3].value + ";background-color:" + findMenu.list[5].value + ";}";//选中文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .ui-autocomplete .ui-menu-item a.ui-state-active{color:" + findMenu.list[3].value + ";background-color:" + findMenu.list[5].value + ";}";//选中文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .ui-autocomplete .xautocomplete-show-more{color:" + findMenu.list[6].value + " !important;}";//下拉框显示更多文字颜色
    //                                 var borderMenu = styleObject.configList[i].childList[2];//边框配置项
    //                                 cssHtml += "#monitorView{background-color:" + borderMenu.list[0].value + ";}";//边框背景颜色
    //                                 cssHtml += ".theme-default .main > div:nth-child(2){border-color:" + borderMenu.list[1].value + " !important;}";//边界颜色
    //                                 cssHtml += ".theme-default .p-template{border-color:" + borderMenu.list[1].value + ";}";//边界颜色
    //                                 cssHtml += ".theme-default .p-template_left{border-right-color:" + borderMenu.list[1].value + ";}";//边界颜色
    //                                 cssHtml += ".theme-default .event-list{background-color:" + borderMenu.list[0].value + ";}";//底部背景颜色
    //                             } else if (configName == "左侧空间配置") {
    //                                 var leftTreeMenu = styleObject.configList[i].childList[0];//左侧空间配置项
    //                                 cssHtml += ".theme-default .clickTitle{color:" + leftTreeMenu.list[0].value + ";background:" + leftTreeMenu.list[1].value + ";border-bottom-color:" + leftTreeMenu.list[1].value + ";border-right-color:" + leftTreeMenu.list[4].value + ";}";//标题文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .tab-nav{background:" + leftTreeMenu.list[2].value + ";}";//内容区颜色
    //                                 cssHtml += ".theme-default a span[id^='js-ztree_']{color:" + leftTreeMenu.list[3].value + ";}";//树文字颜色
    //                                 cssHtml += ".theme-default .tab-box{border-color:" + leftTreeMenu.list[4].value + ";}";//边框颜色
    //                             } else if (configName == "告警栏配置") {
    //                                 var tabMenu = styleObject.configList[i].childList[0];//tab栏配置项
    //                                 cssHtml += ".theme-default .p-eventList__toolBar h5{color:" + tabMenu.list[0].value + ";}";//tab文字颜色
    //                                 cssHtml += ".theme-default .c-title__current{color:" + tabMenu.list[1].value + " !important;}";//tab选中项颜色
    //                                 cssHtml += ".theme-default .c-title:before{background:" + tabMenu.list[1].value + ";}";//tab选中项颜色
    //                                 cssHtml += ".theme-default .app-options-level{color:" + tabMenu.list[2].value + ";}";//内容项文字颜色
    //                                 cssHtml += ".theme-default .p-eventList .app-options .c-btn{color:" + tabMenu.list[3].value + ";background-color:" + tabMenu.list[4].value + ";border-color:" + tabMenu.list[4].value + ";}";//tab列的按钮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .c-buttonGroup .c-btn{color:" + tabMenu.list[3].value + ";background-color:" + tabMenu.list[4].value + ";border-color:" + tabMenu.list[4].value + ";border-right-color:" + tabMenu.list[4].value + ";}";//页面内的按钮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .p-eventList__tab{border-bottom-color:" + tabMenu.list[5].value + ";}";//tab栏分界线
    //                                 var listMenu = styleObject.configList[i].childList[1];//告警列表基本配置
    //                                 cssHtml += ".theme-default .p-eventList__tool .tab-title{color:" + listMenu.list[0].value + ";border-color:" + listMenu.list[0].value + ";}";//内容项文字颜色
    //                                 cssHtml += ".theme-default .tab-group-span{color:" + listMenu.list[0].value + ";}";//内容项文字颜色
    //                                 cssHtml += ".theme-default .p-eventList{background:" + listMenu.list[1].value + ";}";//内容项背景颜色
    //                                 cssHtml += ".theme-default .p-eventList__toolBar{background:" + listMenu.list[1].value + ";}";//内容项背景颜色
    //                                 cssHtml += ".theme-default .tab-plus-btn{color:" + listMenu.list[2].value + ";border-color:" + listMenu.list[2].value + ";}";//标签文字颜色
    //                                 cssHtml += ".theme-default .p-eventList__tool .tab-title:hover{background-color:" + listMenu.list[4].value + ";border-color:" + listMenu.list[3].value + ";color:" + listMenu.list[3].value + ";}";//悬浮标签背景颜色和文字颜色
    //                                 cssHtml += ".icon-edit:before{color:" + listMenu.list[3].value + ";}";//悬浮图标颜色
    //                                 cssHtml += ".theme-default .p-eventList__tool .tab-title-select{background-color:" + listMenu.list[4].value + ";border-color:" + listMenu.list[3].value + ";color:" + listMenu.list[3].value + ";box-shadow:0 0 0 1px " + listMenu.list[3].value + " inset;}";//选中标签边框，背景颜色和文字颜色
    //                                 var tableMenu = styleObject.configList[i].childList[2];//表格配置
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__thead span{color:" + tableMenu.list[0].value + ";border-right-color:" + tableMenu.list[6].value + ";border-color:" + tableMenu.list[6].value + ";}";//表头文字颜色和边框颜色
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__thead div{background:" + tableMenu.list[1].value + ";border-color:" + tableMenu.list[6].value + ";}";//表头背景颜色和头部边框颜色
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__tbody span{color:" + tableMenu.list[2].value + ";border-right-color:" + tableMenu.list[6].value + ";}";//表项文字颜色和边框颜色
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__tbody .event-div:nth-of-type(2n+1){background-color:" + tableMenu.list[3].value + ";}";//奇数项背景颜色
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__tbody .event-div:nth-of-type(2n){background-color:" + tableMenu.list[4].value + ";}";//偶数项背景颜色
    //                                 cssHtml += ".theme-default .p-eventList__content .c-table__tbody .event-tr:hover{background-color:" + tableMenu.list[5].value + " !important;}";//悬浮项背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-table .c-checkbox__label{background-color:" + tableMenu.list[7].value + ";color:" + tableMenu.list[6].value + ";}";//勾选框背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-table .c-checkbox__label{box-shadow:inset 0 1px, inset 1px 0, inset -1px 0, inset 0 -1px;}";//勾选框边框设置
    //                                 cssHtml += ".theme-default .p-eventList .c-table :checked + .c-checkbox__label, .theme-default .c-table :checked + .c-checkbox__label:hover{background-color:" + tableMenu.list[8].value + ";}";//勾选框选中态背景颜色
    //                                 var tipMenu = styleObject.configList[i].childList[3];//创建/编辑标签配置
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__header{color:" + tipMenu.list[0].value + ";background:" + tipMenu.list[1].value + ";}";//标题文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__header .i-remove:before, .theme-default .p-eventList .c-modal__header .i-remove:after{background:" + tipMenu.list[0].value + ";}";//关闭项文字颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__header .i-remove{background:" + tipMenu.list[1].value + ";}";//关闭项背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__body{background:" + tipMenu.list[2].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__footer{background:" + tipMenu.list[2].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__container{background:" + tipMenu.list[2].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .tab-group .c-modal__body, .theme-default .tab-group .tab-box-item{color:" + tipMenu.list[3].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default .tab-box-name, .theme-default .tab-box-tree{color:" + tipMenu.list[3].value + ";border-color:" + tipMenu.list[4].value + ";background-color:" + tipMenu.list[5].value + ";}";//输入框文字颜色，边框颜色和背景颜色
    //                                 cssHtml += ".theme-default .c-modal__footer [class='c-btn']{background-color:" + tipMenu.list[7].value + ";color:" + tipMenu.list[6].value + ";border-color:" + tipMenu.list[8].value + ";}";//确定按钮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default button.cancel{background-color:" + tipMenu.list[10].value + " !important;color:" + tipMenu.list[9].value + " !important;border-color:" + tipMenu.list[11].value + " !important;}";//取消按钮文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .tab-box-col .c-checkbox__label{background-color:" + tipMenu.list[12].value + ";color:" + tipMenu.list[4].value + ";}";//勾选框背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .tab-box-col .c-checkbox__label{box-shadow:inset 0 1px, inset 1px 0, inset -1px 0, inset 0 -1px;}";//勾选框边框设置
    //                                 cssHtml += ".theme-default .p-eventList .tab-box-col :checked + .c-checkbox__label, .theme-default .tab-box-col :checked + .c-checkbox__label:hover{background-color:" + tipMenu.list[13].value + ";}";//勾选框选中态背景颜色
    //                                 var locationMenu = styleObject.configList[i].childList[4];//位置/设备弹框配置
    //                                 cssHtml += ".theme-default #tabTreeBox #search-input{border-color:" + locationMenu.list[0].value + ";color:" + locationMenu.list[1].value + ";background-color:" + locationMenu.list[2].value + ";}";//搜索框边框颜色和搜索框字体颜色
    //                                 cssHtml += "#search-input #search-history{border-color:" + locationMenu.list[0].value + ";}";//搜索下拉框边框颜色
    //                                 cssHtml += ".theme-default #tabTreeBox #search-input input{color:" + locationMenu.list[1].value + ";}";//搜索框字体颜色
    //                                 cssHtml += "#search-input #search-history #clear-history{color:" + locationMenu.list[4].value + ";}";//搜索框字体颜色
    //                                 cssHtml += ".theme-default #search-history{background:" + locationMenu.list[3].value + " !important;}";//搜索下拉框背景颜色
    //                                 cssHtml += ".theme-default #tabTreeBox a{color:" + locationMenu.list[5].value + ";}";//树的字体颜色
    //                                 var resultMenu = styleObject.configList[i].childList[5];//搜索结果弹框配置
    //                                 cssHtml += ".search-result-box .result-header{color:" + resultMenu.list[0].value + ";background:" + resultMenu.list[1].value + ";}";//标题文字颜色和背景颜色
    //                                 cssHtml += ".search-result-box{color:" + resultMenu.list[2].value + ";background:" + resultMenu.list[3].value + ";}";//内容区文字颜色和背景颜色
    //                                 cssHtml += ".search-result-box .result-content .location{color:" + resultMenu.list[2].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default .search-result-box .result-header #close-box{color:" + resultMenu.list[4].value + ";background-color:" + resultMenu.list[5].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default #search-input #search-history #history-list li:hover, .theme-default .search-result-box .result-content ul > li:hover{color:" + resultMenu.list[6].value + ";background:" + resultMenu.list[7].value + ";}";//悬浮背景颜色和文字颜色
    //                                 cssHtml += ".theme-default #search-input #search-history #history-list li:hover .location, .theme-default .search-result-box .result-content ul > li:hover .location{color:" + resultMenu.list[6].value + ";}";//悬浮文字颜色
    //                                 cssHtml += ".search-result-box .c-checkbox__label{color:" + resultMenu.list[8].value + ";background-color:" + resultMenu.list[9].value + ";}";//勾选框边框和背景颜色
    //                                 cssHtml += ".search-result-box .c-checkbox__label{box-shadow:inset 0 1px, inset 1px 0, inset -1px 0, inset 0 -1px;}";
    //                                 cssHtml += ".search-result-box :checked + .c-checkbox__label{background-color:" + resultMenu.list[10].value + ";}";//勾选框选中态背景颜色
    //                                 var acceptMenu = styleObject.configList[i].childList[6];//受理/确认弹框配置
    //                                 cssHtml += "#box-body span.title{color:" + acceptMenu.list[0].value + ";}";//内容区文字颜色
    //                                 if (acceptMenu.list[1].value) {
    //                                     cssHtml += ".theme-default .p-eventList .c-modal__body textarea{border:1px solid " + acceptMenu.list[1].value + ";}";//输入框边框颜色
    //                                 }
    //                                 cssHtml += ".theme-default .p-eventList .c-modal__body textarea{border-color:" + acceptMenu.list[1].value + ";background-color:" + acceptMenu.list[2].value + ";color:" + acceptMenu.list[3].value + ";}";//输入框边框，背景和文字颜色
    //                                 cssHtml += ".theme-default #box-body select{border-color:" + acceptMenu.list[1].value + ";background-color:" + acceptMenu.list[2].value + ";color:" + acceptMenu.list[3].value + ";}";//确认弹框的输入框边框，背景和文字颜色
    //                                 var alertMenu = styleObject.configList[i].childList[7];//提示框配置
    //                                 cssHtml += ".theme-default .p-eventList ~ .simple-dialog-container{background:" + alertMenu.list[0].value + ";}";//背景颜色
    //                                 cssHtml += ".theme-default .p-eventList ~ .simple-dialog-container .simple-dialog-text{color:" + alertMenu.list[1].value + ";}";//文字颜色
    //                                 var settingMenu = styleObject.configList[i].childList[8];//设置弹框配置
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body{background-color:" + settingMenu.list[0].value + ";border-color:" + settingMenu.list[4].value + ";}";//背景颜色和边框颜色
    //                                 cssHtml += ".theme-default .p-eventList .arrow-up span{border-bottom-color:" + settingMenu.list[0].value + ";}";//背景颜色 
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body span{color:" + settingMenu.list[1].value + ";}";//文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body ul li{color:" + settingMenu.list[1].value + ";}";//文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body .c-checkbox__label{background-color:" + settingMenu.list[2].value + ";color:" + settingMenu.list[1].value + ";}";//勾选框背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body .c-checkbox__label{box-shadow:inset 0 1px, inset 1px 0, inset -1px 0, inset 0 -1px;}";//勾选框边框设置
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body :checked + .c-checkbox__label, .theme-default .more-menu__config-body :checked + .c-checkbox__label:hover{background-color:" + settingMenu.list[3].value + ";}";//勾选框选中态背景颜色
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body .c-radio__label{background-color:" + settingMenu.list[2].value + ";border-color:" + settingMenu.list[1].value + ";}";//单选框背景颜色和边框颜色
    //                                 cssHtml += ".theme-default .p-eventList .more-menu__config-body .c-radio__label::before{background-color:" + settingMenu.list[5].value + ";}";//单选框选中颜色
    //                                 cssHtml += ".theme-default .p-eventList .arrow-up{border-bottom-color:" + settingMenu.list[4].value + ";}";//边框颜色 
    //                                 cssHtml += ".theme-default .p-eventList .more-menu-container button:nth-child(2n+1){color:" + settingMenu.list[6].value + ";background-color:" + settingMenu.list[7].value + ";border-color:" + settingMenu.list[8].value + ";}";//确定按钮文字，背景和边框颜色 
    //                                 cssHtml += ".theme-default .p-eventList .more-menu-container button.resetButton{color:" + settingMenu.list[9].value + ";background-color:" + settingMenu.list[10].value + ";border-color:" + settingMenu.list[11].value + ";}";//重置按钮文字，背景和边框颜色 
    //                                 var warnInfoItemMenu = styleObject.configList[i].childList[9];//告警弹框配置
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__title > strong > a{color:" + warnInfoItemMenu.list[0].value + ";}";//文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__title{background-color:" + warnInfoItemMenu.list[1].value + ";}";//背景颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__title .i-remove::before, .theme-default .p-eventList__float-bar__title .i-remove::after{background-color:" + warnInfoItemMenu.list[2].value + ";}";//关闭项文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__title > span{background-color:" + warnInfoItemMenu.list[3].value + ";}";//背景颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar{border-color:" + warnInfoItemMenu.list[4].value + ";}";//边框颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__title{border-top:0px solid #fff;}";//边框颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__detail{color:" + warnInfoItemMenu.list[5].value + ";background-color:" + warnInfoItemMenu.list[6].value + ";}";//内容区文字和背景颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__detail-option{border-left-color:" + warnInfoItemMenu.list[7].value + ";}";//内容区中央分割线颜色
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__option{background-color:" + warnInfoItemMenu.list[8].value + ";}";//弹框下部背景颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__option-alarmReason span,.theme-default .p-eventList__float-bar__option-title{color:" + warnInfoItemMenu.list[9].value + ";}";//弹框下部文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__option-btns label{color:" + warnInfoItemMenu.list[9].value + ";}";//弹框下部文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__option-alarmReason select{border-color:" + warnInfoItemMenu.list[10].value + ";background-color:" + warnInfoItemMenu.list[11].value + ";color:" + warnInfoItemMenu.list[12].value + ";}";//下拉框的边框，背景，文字颜色 
    //                                 cssHtml += ".theme-default textarea.p-eventList__float-bar__option-edit{border-color:" + warnInfoItemMenu.list[10].value + ";background-color:" + warnInfoItemMenu.list[11].value + ";color:" + warnInfoItemMenu.list[12].value + ";}";//输入框的边框，背景，文字颜色 
    //                                 cssHtml += ".theme-default .p-eventList__float-bar__option-btns .u-fr .c-btn{border-color:" + warnInfoItemMenu.list[15].value + ";background-color:" + warnInfoItemMenu.list[13].value + ";color:" + warnInfoItemMenu.list[14].value + ";}";//按钮的边框，背景，文字颜色 
    //
    //                                 //先遗留位置
    //                             } else if (configName == "设备模板配置") {
    //                                 var tabEquipMenu = styleObject.configList[i].childList[0];//tab栏配置
    //                                 cssHtml += ".theme-default .p-template_right .skin-allline_c-tab__title-item{color:" + tabEquipMenu.list[0].value + ";}";//tab项文字颜色
    //                                 cssHtml += ".theme-default .p-template_right .skin-allline_c-tab__title-item_cur{color:" + tabEquipMenu.list[1].value + ";border-bottom-color:" + tabEquipMenu.list[1].value + ";background-color:" + tabEquipMenu.list[3].value + ";}";//tab项选中态文字颜色和背景颜色
    //                                 cssHtml += ".p-template_right .skin-allline_c-tab__title-item{background-color:" + tabEquipMenu.list[2].value + ";}";//tab项背景颜色
    //                                 cssHtml += ".theme-default .p-template_right .c-tab__title{border-bottom-color:" + tabEquipMenu.list[4].value + ";}";//tab项分隔线颜色
    //                                 cssHtml += ".theme-default .p-template_right .c-tab__title{background-color:" + tabEquipMenu.list[2].value + ";}";//tab项背景颜色
    //                                 cssHtml += ".theme-default .p-template_right .c-tab__title{background-image: -webkit-linear-gradient(bottom, transparent, transparent);}";//tab项背景颜色
    //                                 var paramMenu = styleObject.configList[i].childList[1];//参数状态配置
    //                                 cssHtml += ".theme-default .p-template-status header .p-key-label{color:" + paramMenu.list[0].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default .p-template-status header{background:" + paramMenu.list[1].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .p-template-status{background:" + paramMenu.list[1].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .p-template-status header input{border-color:" + paramMenu.list[2].value + ";color:" + paramMenu.list[3].value + ";background:" + paramMenu.list[4].value + ";}";//输入框边框，文字和背景颜色
    //                                 cssHtml += ".theme-default .p-template-status .p-result-num{color:" + paramMenu.list[3].value + ";}";//输入框搜索结果文字颜色
    //                                 cssHtml += ".theme-default .p-template-status .table-thead table thead tr th{color:" + paramMenu.list[5].value + ";background:" + paramMenu.list[6].value + ";}";//表头文字颜色和背景颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr td{color:" + paramMenu.list[7].value + ";}";//表项文字颜色
    //                                 cssHtml += ".theme-default .p-template-status-item_title{color:" + paramMenu.list[7].value + ";}";//表项文字颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr:nth-child(2n+1){background-color:" + paramMenu.list[8].value + ";}";//奇数项背景颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr:nth-child(2n){background-color:" + paramMenu.list[9].value + ";}";//偶数项背景颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr:hover{background-color:" + paramMenu.list[10].value + ";}";//悬浮项背景颜色
    //                                 cssHtml += ".theme-default .p-template-status .table-thead table tr th{border-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status-item{border-top-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr:first-child{border-top-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody tr{border-bottom-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr td{border-right-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status .c-table__tbody table tbody tr{border-bottom-color:" + paramMenu.list[11].value + ";}";//表格边框颜色
    //                                 cssHtml += ".theme-default .p-template-status-item_title{background:" + paramMenu.list[12].value + ";}";//表项分组背景色
    //                                 var warnMenu = styleObject.configList[i].childList[2];//告警记录配置
    //                                 cssHtml += "#selectTime{color:" + warnMenu.list[0].value + ";}";//内容区文字颜色
    //                                 cssHtml += "#page{background:" + warnMenu.list[1].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .searchKeyInput{border-color:" + warnMenu.list[2].value + ";color:" + warnMenu.list[3].value + ";background:" + warnMenu.list[4].value + ";}";//输入框边框，文字和背景颜色
    //                                 cssHtml += "#selectTime select{border-color:" + warnMenu.list[2].value + ";color:" + warnMenu.list[3].value + ";background:" + warnMenu.list[4].value + ";}";//下拉框边框，文字和背景颜色
    //                                 cssHtml += "#selectTime button{border-color:" + warnMenu.list[6].value + ";color:" + warnMenu.list[5].value + ";background:" + warnMenu.list[6].value + ";}";//按钮边框，文字和背景颜色
    //                                 cssHtml += ".theme-default #page table.dataTable thead th, .theme-default #page table.dataTable tfoot th{color:" + warnMenu.list[7].value + ";background:" + warnMenu.list[8].value + ";}";//表头文字和背景颜色
    //                                 cssHtml += ".theme-default body .placeTable .dataTables_wrapper .dataTables_scroll .dataTables_scrollBody table tbody tr{color:" + warnMenu.list[9].value + ";}";//表项文字颜色
    //                                 cssHtml += ".theme-default #page table tbody tr:nth-child(2n+1) td:first-child{background-color:" + warnMenu.list[10].value + ";}";//奇数项背景颜色
    //                                 cssHtml += ".theme-default #page table tbody tr:nth-child(2n+1){background-color:" + warnMenu.list[10].value + ";}";//奇数项背景颜色
    //                                 cssHtml += ".theme-default #page table tbody tr:nth-child(2n){background-color:" + warnMenu.list[11].value + ";}";//偶数项背景颜色
    //                                 cssHtml += ".theme-default #page table tbody tr:nth-child(2n) td:first-child{background-color:" + warnMenu.list[11].value + ";}";//偶数项背景颜色
    //                                 cssHtml += ".theme-default #page table tbody tr:hover{background-color:" + warnMenu.list[12].value + ";}";//悬浮项背景颜色
    //                                 cssHtml += ".theme-default #page table.dataTable.display tbody tr:hover > .sorting_1, .theme-default #page table.dataTable.order-column.hover tbody tr:hover > .sorting_1{background-color:" + warnMenu.list[12].value + ";}";//悬浮项背景颜色
    //                                 cssHtml += ".theme-default #page table.dataTable thead th, .theme-default #page table.dataTable tfoot th{border-color:" + warnMenu.list[13].value + ";}";//表头边框颜色
    //                                 cssHtml += ".theme-default #page table.dataTable td, .theme-default #page table.dataTable th{border-color:" + warnMenu.list[13].value + ";}";//表项边框颜色
    //                                 cssHtml += ".theme-default #alarm_table_wrapper .c-checkbox__label{color:" + warnMenu.list[14].value + ";}";//勾选框边框颜色
    //                                 cssHtml += ".theme-default #alarm_table_wrapper .c-checkbox__label-click{color:" + warnMenu.list[15].value + ";background-color:" + warnMenu.list[15].value + ";}";//勾选框背景颜色
    //                                 cssHtml += ".theme-default #page .dataTables_wrapper .dataTables_length{color:" + warnMenu.list[0].value + ";}";//分页文字颜色
    //                                 cssHtml += ".theme-default #page .dataTables_wrapper .dataTables_paginate{color:" + warnMenu.list[0].value + ";}";//分页文字颜色
    //                                 cssHtml += ".theme-default #page .dataTables_wrapper .dataTables_paginate .paginate_button{color:" + warnMenu.list[0].value + " !important;}";//分页页码文字颜色
    //                                 cssHtml += ".theme-default #page .dataTables_wrapper .dataTables_paginate .paginate_button.current{background:" + warnMenu.list[16].value + " !important;}";//分页页码选中背景颜色
    //                                 cssHtml += ".theme-default #page .dataTables_length select{border-color:" + warnMenu.list[2].value + ";color:" + warnMenu.list[3].value + ";background:" + warnMenu.list[4].value + ";}";//页码下拉框边框，文字和背景颜色
    //                                 cssHtml += ".theme-default #page .dataTables_wrapper .dataTables_paginate .paginate_button:hover{background-color:" + warnMenu.list[16].value + ";}";//分页文字颜色
    //                                 cssHtml += ".theme-default body #page table.dataTable.no-footer{border-bottom-color:" + warnMenu.list[13].value + ";}";//表格底部边框颜色
    //                                 var thingMenu = styleObject.configList[i].childList[3];//资产信息配置
    //                                 cssHtml += ".theme-default #infoStyle .row .name{color:" + thingMenu.list[0].value + ";background:" + thingMenu.list[1].value + ";}";//左侧内容区文字和背景颜色
    //                                 cssHtml += ".theme-default #infoStyle .value input{color:" + thingMenu.list[0].value + ";background:" + thingMenu.list[4].value + ";border-color:" + thingMenu.list[3].value + ";}";//右侧输入框文字,背景颜色和边框颜色
    //                                 cssHtml += ".theme-default #infoStyle .row{background:" + thingMenu.list[2].value + ";}";//右侧内容区背景颜色
    //                                 cssHtml += ".theme-default #infoStyle .row{border-bottom-color:" + thingMenu.list[5].value + ";}";//分割线颜色
    //                                 cssHtml += ".theme-default #infoStyle{background:" + thingMenu.list[6].value + ";}";//内容区背景颜色
    //                                 var controlMenu = styleObject.configList[i].childList[4];//设备控制配置
    //                                 cssHtml += ".theme-default #controlTag .p-key-label{color:" + controlMenu.list[0].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default #controlTag{background:" + controlMenu.list[1].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default #controlTag .header-transition input{border-color:" + controlMenu.list[2].value + ";color:" + controlMenu.list[3].value + ";background:" + controlMenu.list[4].value + ";}";//输入框边框，文字和背景颜色
    //                                 cssHtml += ".theme-default #controlTag .p-result-num{color:" + controlMenu.list[3].value + ";}";//输入框搜索结果文字颜色
    //                                 cssHtml += ".theme-default #controlTag table thead tr th{color:" + controlMenu.list[5].value + ";background-color:" + controlMenu.list[6].value + ";}";//表头文字和背景颜色
    //                                 cssHtml += ".theme-default .p-control table tr td{color:" + controlMenu.list[7].value + ";}";//表项文字颜色
    //                                 cssHtml += ".theme-default #controlTag table tbody tr:nth-child(2n+1){background-color:" + controlMenu.list[8].value + ";}";//奇数项背景颜色
    //                                 cssHtml += ".theme-default #controlTag table tbody tr:nth-child(2n){background-color:" + controlMenu.list[9].value + ";}";//偶数项背景颜色
    //                                 cssHtml += ".theme-default #controlTag table tbody tr:hover{background-color:" + controlMenu.list[10].value + ";}";//悬浮项背景颜色
    //                                 cssHtml += ".theme-default #controlTag table thead tr th{border-color:" + controlMenu.list[11].value + ";}";//表头边框颜色
    //                                 cssHtml += ".theme-default #controlTag table tbody tr{border-bottom-color:" + controlMenu.list[11].value + ";}";//表项边框颜色
    //                                 cssHtml += ".theme-default #controlTag .c-table__tbody tr td{border-right-color:" + controlMenu.list[11].value + ";}";//表项边框颜色
    //                                 cssHtml += ".theme-default #no_spots{border-color:" + controlMenu.list[11].value + ";color:" + controlMenu.list[7].value + ";}";//无测点项边框，文字颜色
    //                                 cssHtml += ".theme-default #controlTag td input,.theme-default #controlTag td select{border-color:" + controlMenu.list[12].value + ";color:" + controlMenu.list[7].value + ";background:" + controlMenu.list[13].value + ";}";//表格输入框边框，文字和背景颜色
    //                                 var confirmMenu = styleObject.configList[i].childList[5];//受理/确认弹框配置
    //                                 cssHtml += ".theme-default body .c-alertBox__title-detail{color:" + confirmMenu.list[0].value + ";background-color:" + confirmMenu.list[1].value + ";}";//标题文字和背景颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__title{background-color:" + confirmMenu.list[1].value + ";}";//标题背景颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__option-remove:before, .theme-default body .c-alertBox__option-remove:after{background-color:" + confirmMenu.list[2].value + ";}";//关闭符号颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__option-remove{background-color:" + confirmMenu.list[3].value + ";}";//关闭项背景颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__flyIn .c-alertBox__content{color:" + confirmMenu.list[4].value + ";}";//内容区文字颜色
    //                                 cssHtml += ".theme-default body .c-alertBox{background-color:" + confirmMenu.list[5].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__content{background-color:" + confirmMenu.list[5].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default body .c-alertBox__option{background-color:" + confirmMenu.list[5].value + ";}";//内容区背景颜色
    //                                 cssHtml += ".theme-default .confirmType select,.theme-default .l-confirmRecord textarea,.theme-default .acceptDialog textarea{border-color:" + confirmMenu.list[6].value + ";background-color:" + confirmMenu.list[7].value + ";color:" + confirmMenu.list[8].value + ";}";//输入框边框，背景和文字颜色
    //                                 cssHtml += ".theme-default button.c-alertBox__option-confirm{border-color:" + confirmMenu.list[11].value + ";background-color:" + confirmMenu.list[10].value + ";color:" + confirmMenu.list[9].value + ";}";//确定按钮边框，背景和文字颜色
    //                                 cssHtml += ".theme-default button.c-alertBox__option-cancel{border-color:" + confirmMenu.list[14].value + " !important;background-color:" + confirmMenu.list[13].value + " !important;color:" + confirmMenu.list[12].value + ";}";//取消按钮边框，背景和文字颜色
    //                                 var warnTipMenu = styleObject.configList[i].childList[6];//提示框配置
    //                                 cssHtml += ".theme-default #page ~ .simple-dialog-container{background:" + warnTipMenu.list[0].value + ";}";//背景颜色
    //                                 cssHtml += ".theme-default #page ~ .simple-dialog-container .simple-dialog-text{color:" + warnTipMenu.list[1].value + ";}";//文字颜色
    //                                 cssHtml += ".theme-default #controlTag .simple-dialog-container{background:" + warnTipMenu.list[0].value + ";}";//背景颜色
    //                                 cssHtml += ".theme-default #controlTag .simple-dialog-container .simple-dialog-text{color:" + warnTipMenu.list[1].value + ";}";//文字颜色
    //                             }
    //                         }
    //                         style.innerHTML = cssHtml;
    //                         document.documentElement.appendChild(style);
    //                     }
    //                 }
    //             }
    //         }
    //         catch (err) {
    //
    //         }
    //     }
    // };
});