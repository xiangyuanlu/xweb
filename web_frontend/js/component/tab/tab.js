/**
 * Created by xululu on 2016/4/25.
 *
  ////////////////////////////////////////////////////////////////
 * ///只需将tab.css和tab_main.js 加进主代码就可以使用 Tab主键了///
  ///////////////////////////////////////////////////////////////
 *
 ////////////////////////////////////////////////////////////////
 ///////////调用Tab主键的时候只需要传一个 datas对象；////////////
 *   var datas = {
 *       tabNames : ["基本信息1","基本信息2","基本信息3"],//必填 Tab名称
 *       tabNames_content : ["基本信息--内容1","基本信息--内容2","基本信息--内容3"],//必填 Tab内容（tabNames_content[i]的内容对应tabNames[i]的标题）
 *       parentsDiv :".mainDiv",//必填
 *       tabDirection : "cross" //标签方向，cross横向（默认），column纵向
 *       //tabSkin: ,//皮肤
 *   }
 ///////////调用new TabMain(datas)；方法就好了//////////////////
 ///////////////////////////////////////////////////////////////
 */

define(["jquery",'css!js/component/tab/tab'], function($) {

    var TabMain = function (datas) {
        var datasInfo = datas;
        var options = {
            tabNames: [],//必填 Tab名称
            tabContent: [],//必填 Tab内容（tabContent[i]的内容对应tabNames[i]的标题）
            parentsDiv: "",//必填2
            tabDirection: "" ,//选填 标签方向，cross横向（默认），column纵向
            tabSkin: ""//皮肤 "skin-allline" , "skin-underline"
            //callbackFunc
        }

        var infoObj={
            tabNames : datasInfo.tabNames[0],//必填 Tab名称
            tabContent : {
                content :datasInfo.tabContent[0].content,
                contentType : datasInfo.tabContent[0].contentType
            }
        }

        //接口：获取所有信息
        this.getAllTabInfo = function(){
            return infoObj;
        }

        init();
        function setOptionsData() {
            if (datasInfo.tabDirection == "" || datasInfo.tabDirection == undefined) {
                options.tabDirection = "cross";
            } else {
                options.tabDirection = datasInfo.tabDirection;
            }
            if (datasInfo.tabSkin == "" || datasInfo.tabSkin == undefined) {
                options.tabSkin = "skin-allline";
            } else {
                options.tabSkin = datasInfo.tabSkin;
            }
            //if (datasInfo.callbackFunc == "" || datasInfo.callbackFunc == undefined) {
            //    options.callbackFunc = datasInfo.callbackFunc;
            //}
            options.tabNames = datasInfo.tabNames;
            options.tabContent = datasInfo.tabContent;
            options.parentsDiv = datasInfo.parentsDiv;
        }

        //初始化函数
        function init() {
            setOptionsData();
            createTabContent();
            //if (options.callbackFunc != "" && options.callbackFunc != undefined) {
            //    new options.callbackFunc;
            //}
        }

        function createTabContent() {
            var tabDirection = options.tabDirection;
            var parentsDiv = options.parentsDiv;
            var skin = options.tabSkin;
            var skinclass = "";
            var skinclass_cur = "";

            var html = "";
            html += "<div class='mainDiv_tab'>";
            //横向标签tab展示
            if (tabDirection == "cross") {//横向
                html += "<div class='c-tab__title' style='height: 38px;'>";
                for (var i = 0; i < options.tabNames.length; i++) {
                    html += "<div class='tabName' style='float:left; width:120px; height: 100%; '>";
                    if (i == 0) { //style='background-color: #2DA5DA; color:white;'
                        if(skin == "skin-allline"){
                            skinclass = "skin-allline_c-tab__title-item";
                            skinclass_cur = "skin-allline_c-tab__title-item_cur";
                            html += "<div class='skin-allline_c-tab__title-item skin-allline_c-tab__title-item_cur' btnLabel='" + i + "' >" + options.tabNames[i] + "</div>";
                        }else if(skin == "skin-underline"){
                            skinclass = "skin-underline_c-tab__title-item";
                            skinclass_cur = "skin-underline_c-tab__title-item_cur";
                            html += "<div class='skin-underline_c-tab__title-item skin-underline_c-tab__title-item_cur' btnLabel='" + i + "' >" + options.tabNames[i] + "</div>";
                        }
                    } else {
                        if(skin == "skin-allline"){
                            html += "<div class='skin-allline_c-tab__title-item' btnLabel='" + i + "'>" + options.tabNames[i] + "</div>";
                        }else if(skin == "skin-underline"){
                            html += "<div class='skin-underline_c-tab__title-item' btnLabel='" + i + "' >" + options.tabNames[i] + "</div>";
                        }

                    }
                    html += "</div>";
                }
                html += "</div>";
                //横向标签tab对应页面展示
                html += "<div class='contShowClass' style='display:block;float:left; height: calc(100% - 38px); width: 100%;'>";
                if (options.tabContent[0].contentType == "url") {
                    html += "<iframe  src=" + options.tabContent[0].content + "  noResize='noResize' frameborder='false' allowtransparency='true' scrolling='no'  ></iframe>";
                } else {
                    html += "<div style='height: 100%; width: 100%;'>" + options.tabContent[0].content + "</div>";
                }
                html += "</div>";
            } else {//纵向
                html += "<div class='c-tab__title' style='float:left; width: 180px;'>";
                for (var i = 0; i < options.tabNames.length; i++) {
                    html += "<div style='width:100%; height: 40px; '>";
                    //if (i == 0) {
                    //    html += "<div class='c-tab__title-item' btnLabel='" + i + "' style='background-color: #2DA5DA; color:white;' >" + options.tabNames[i] + "</div>";
                    //} else {
                    //    html += "<div class='c-tab__title-item' btnLabel='" + i + "' '>" + options.tabNames[i] + "</div>";
                    //}
                    if (i == 0) { //style='background-color: #2DA5DA; color:white;'
                        if(skin == "skin-allline"){
                            skinclass = "skin-allline_c-tab__title-item";
                            skinclass_cur = "skin-allline_c-tab__title-item_cur";
                            html += "<div class='skin-allline_c-tab__title-item skin-allline_c-tab__title-item_cur' btnLabel='" + i + "'>" + options.tabNames[i] + "</div>";
                        }else if(skin == "skin-underline"){
                            skinclass = "skin-underline_c-tab__title-item";
                            skinclass_cur = "skin-underline_c-tab__title-item_cur";
                            html += "<div class='skin-underline_c-tab__title-item skin-underline_c-tab__title-item_cur' btnLabel='" + i + "' >" + options.tabNames[i] + "</div>";
                        }
                    } else {
                        if(skin == "skin-allline"){
                            html += "<div class='skin-allline_c-tab__title-item' btnLabel='" + i + "' '>" + options.tabNames[i] + "</div>";
                        }else if(skin == "skin-underline"){
                            html += "<div class='skin-underline_c-tab__title-item' btnLabel='" + i + "' '>" + options.tabNames[i] + "</div>";
                        }

                    }
                    html += "</div>";
                }
                html += "</div>";
                //纵向标签tab对应页面展示
                html += "<div class='contShowClass' style='float:left; overflow: auto; display:block; height: 100%; width: calc(100% - 182px);'>";
                if (options.tabContent[0].contentType == "url") {
                    html += "<iframe  src=" + options.tabContent[0].content + "  noResize='noResize' frameborder='false' allowtransparency='true' scrolling='no'  ></iframe>";
                } else {
                    html += "<div style='height: 100%; width: 100%;'>" + options.tabContent[0].content + "</div>";
                }
                html += "</div>";
            }
            html += "</div>";
            $(parentsDiv).append(html);

            $(parentsDiv).on('click',"."+skinclass, function () {

                var self = $(this);
                var btnLabel = self.attr("btnLabel");
                //var contentId = "c-tab__content" + btnLabel;
                $("."+skinclass).each(function(){
                    if($(this).hasClass(skinclass_cur)){
                       $(this).removeClass(skinclass_cur);
                    }
                });
                self.addClass(skinclass_cur);

                if (options.tabContent[btnLabel].contentType == "url") {
                    var newhtml = "<iframe  src=" + options.tabContent[btnLabel].content + "  noResize='noResize' frameborder='false' allowtransparency='true' scrolling='no'  ></iframe>";
                } else {
                    var newhtml = "<div>" + options.tabContent[btnLabel].content + "</div>";
                }
                $(".contShowClass").html(newhtml);

                //if (options.callbackFunc != "" && options.callbackFunc != undefined) {
                //    new options.callbackFunc;
                //}
                /*infoObj={
                    tabNames : datasInfo.tabNames[btnLabel],//必填 Tab名称
                    tabContent : {
                        content :datasInfo.tabContent[btnLabel].content,
                        contentType : datasInfo.tabContent[btnLabel].contentType
                    }
                }
*/
            });
        }

    };
    return TabMain;
});