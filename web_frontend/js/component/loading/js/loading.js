/**
 * Created by zhangxu on 2017/3/7.
 */
define(["jquery", 'css!js/component/loading/css/loading'], function ($) {
    function Loading() {
        var defaultColor = "#4EA6ED";
        var theme = document.cookie.match(/THEME=(.+)\b/);
        if(theme != null && theme[1].split(';')[0] == "orange") {
            defaultColor = "#30b287";
        }
        this.loadingTemplate = {
            wanderingCubes: '<div class="ui-loading"><div class="loading-wandering-cubes"><div class="loading-cube loading-cube1"></div><div class="loading-cube loading-cube2"></div></div></div>',
            cubeGrid: '<div class="ui-loading"><div class="loading-cube-grid"><div class="loading-cube loading-cube1"></div><div class="loading-cube loading-cube2"></div><div class="loading-cube loading-cube3"></div><div class="loading-cube loading-cube4"></div> <div class="loading-cube loading-cube5"></div> <div class="loading-cube loading-cube6"></div> <div class="loading-cube loading-cube7"></div><div class="loading-cube loading-cube8"></div><div class="loading-cube loading-cube9"></div></div></div>',
            fadingCircle: '<div class="ui-loading"><div class="loading-fading-circle"><div class="loading-circle1 loading-circle"></div><div class="loading-circle2 loading-circle"></div><div class="loading-circle3 loading-circle"></div><div class="loading-circle4 loading-circle"></div><div class="loading-circle5 loading-circle"></div><div class="loading-circle6 loading-circle"></div><div class="loading-circle7 loading-circle"></div><div class="loading-circle8 loading-circle"></div><div class="loading-circle9 loading-circle"></div><div class="loading-circle10 loading-circle"></div><div class="loading-circle11 loading-circle"></div><div class="loading-circle12 loading-circle"></div></div></div>'
        };
        this.defaultSetting = {
            template: 'cubeGrid',
            loadingBackgroundColor: 'rgba(255,255,255,0.5)',
            loadingItemColor: defaultColor,
            target: 'html'
        };
        this.init = function (options) {
            var _this = this;
            var obj = {};
            $.extend(obj, _this.defaultSetting, options);
            var template = this.loadingTemplate[obj.template];
            $(obj.target).append(template);
            this.initStyle(obj.loadingBackgroundColor, obj.loadingItemColor, obj.template);
        };
        this.initStyle = function (loadingBackgroundColor, loadingItemColor, template) {
            $(".ui-loading").css("background", loadingBackgroundColor);
           /* if (template == "wanderingCubes" || template == "cubeGrid") {
                $(".loading-cube").each(function (index, item) {
                    $(item).css("background-color", loadingItemColor);
                });
            }*/
        };
        this.stopLoading = function () {
            $(".ui-loading").remove();
        }
    }

    return Loading;
});
