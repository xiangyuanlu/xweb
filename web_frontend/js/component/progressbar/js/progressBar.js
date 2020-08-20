'use strict';

;
(function (f) {
    // CommonJS
    if (typeof exports === 'object' && typeof module !== 'undefined') {
        module.exports = f(require('jquery'), require('css!js/component/progressbar/css/progressBar.css', 'css!../../../css/component/font-awesome/css/font-awesome.min.css'));
    }
    // RequireJS
    else if (typeof define === 'function' && define.amd) {
            define(['jquery', 'css!js/component/progressbar/css/progressBar.css'], f);
        } else {
            var g = undefined;
            if (typeof window !== 'undefined') {
                g = window;
            } else if (typeof global !== 'undefined') {
                g = global;
            } else if (typeof self !== 'undefined') {
                g = self;
            } else {
                g = this;
            }

            g.ProgressBar = f($);
        }
})(function ($) {
    function ProgressBar(obj) {
        var that = this,
            URL = '../../images/dialog/';
        // 默认的提示消息
        var cn = navigator.language.indexOf('zh') != -1;
        var defaultMessage = {
            success: cn ? "上传成功" : 'Success',
            failed: cn ? "上传失败" : 'Failed',
            failedDetail: "",
            text: cn ? "正在启动" : 'Loading'
        };
        /**
         *
         * @theme_black {boolean} 判断是否黑色主题，根据主题替换图片
         */
        var total,
            theme_black = $("html").hasClass("theme-black"),
            warn_img = URL + (theme_black ? "img/warn_black.png" : "img/warn.png"),
            ok_img = URL + (theme_black ? "img/ok_black.png" : "img/ok.png"),
            close_img = URL + "img/colse.png",
            message = $.extend({}, defaultMessage, obj);
        /**
         * $mask, $box, $bar 存储jquery对象
         */
        var $mask,
            $box,
            $bar,
            state = {
            template: '<div class="progress-mask"><div id="progress-box" class="progress-box">\n                        <div class="progress-bar">\n                            <div class="loaded-bar" style="width: 0%"></div>\n                            <p class="text"></p>\n                        </div>\n                    </div></div>',
            success: '<i class="progress-close fa fa-times fa-2x" ></i><div class="progress-log">\n                    <figure>\n                        <i class="fa fa-check-circle-o fa-4x progress-ok-icon"></i>\n                    </figure>\n                    <p class="log-content">' + message["success"] + '！</p>\n                </div>',
            failed: '<i class="progress-close fa fa-times fa-2x"></i><div class="progress-log">\n                    <figure>\n                        <i  class="fa fa-exclamation-circle fa-4x"></i>\n                    </figure>\n                    <p class="log-content">' + message["failed"] + '！</p>\n                    <p class="log-content2">' + message["failedDetail"] + '</p>\n                </div>'
        };

        this.failed = function () {
            $box[0].innerHTML = state["failed"];
            $box.addClass("progress-failed");
            setTimeout(function () {
                $mask.remove();
            }, 1000);
            $(".progress-close").on("click", function () {
                $mask.remove();
            });
        };

        this.close = function () {
            $mask.remove();
        };
        this.finished = function () {
            that.loading(total, total);
            setTimeout(function () {
                $box[0].innerHTML = state["success"];
            }, 600);
            setTimeout(function () {
                $mask.remove();
            }, 2000);
        };

        this.loading = function (a, b, text) {
            total = b;
            var width = parseInt(a / b * 100);
            var msg = message["text"];
            if (text) {
                msg = text;
            }
            $bar.width(width + "%").siblings(".text").html(msg + '   ' + width + '%');
            // function updateLoading() {
            //     $bar[0].style.width = parseInt($bar[0].style.width) + 1 + '%';
            //     if( parseInt($bar[0].style.width) < 100){
            //         $bar.siblings(".text").text(`${message["text"]} ${ $bar[0].style.width}`);
            //     }else{
            //         $bar.siblings(".text").text(`${message["text"]} 100%`);
            //         $box[0].innerHTML = state["success"];
            //         setTimeout(function () {
            //             $mask.remove();
            //         }, 1000);
            //         window.clearTimeout(timeout);
            //         return;
            //     }
            //     if(parseInt($bar[0].style.width) >= width || parseInt( $bar[0].style.width) >= 100){
            //         window.clearTimeout(timeout);
            //         return;
            //     }
            //     var timeout = window.setTimeout(updateLoading,20);
            // };
            // updateLoading();
        };

        var init = function init() {
            $(state["template"]).appendTo($("body"));
            $mask = $(".progress-mask");
            $box = $(".progress-box");
            $bar = $(".loaded-bar");
        };
        init();
    }

    return ProgressBar;
});

//# sourceMappingURL=progressBar.js.map