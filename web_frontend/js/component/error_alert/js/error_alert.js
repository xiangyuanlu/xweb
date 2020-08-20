"use strict";

define(["jquery", 'css!js/component/error_alert/css/error_alert'], function ($) {
    function errorAlert() {
        this.alertTemplate = {
            "default": "<div class=\"error-alert\">\n                        <div class=\"title\">\n                          <h3>页面错误</h3>\n                          <span class=\"error-alert-close\">&#215</span>\n                        </div>\n                        <div class=\"error-alert-concent\">\n                          <span class=\"error-alert-error\">\n                          本页面存在错误!\n                          </span>\n                        </div>\n                      </div>"
        };
        this.init = function (error) {
            $(document.body).append(this.alertTemplate["default"]);
            if (!error) {} else if (typeof error == "object") {
                if (error instanceof SyntaxError) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '词法错误' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                } else if (error instanceof EvalError || error instanceof RangeError || error instanceof URIError) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '逻辑错误' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                } else if (error instanceof RangeError) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '数组超限' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                } else if (error instanceof TypeError) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '类型错误' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                } else if (error instanceof ReferenceError) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '无效引用' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                } else {
                    var _html = "<div class=\"error-alert-concent-div\">\n                            <span class=\"error-alert-concent-name\">错误类型:</span>\n                             <span class=\"error-alert-concent-content\">" + '其他错误' + "</span>\n                             </div>";
                    $(".error-alert-concent").append(_html);
                }
                if (error.hasOwnProperty("message")) {
                    var _html = "<div class=\"error-alert-concent-div\">\n                 <span class=\"error-alert-concent-name\">错误信息:</span>\n                 <span class=\"error-alert-concent-content\">" + error.message + "</span>\n                 </div>";
                    $(".error-alert-concent").append(_html);
                }
                /*else if (typeof(error) != "object") {
                 var _html = `<div class="error-alert-concent-div">
                 <span class="error-alert-concent-name">错误信息:</span>
                 <span class="error-alert-concent-content">` +
                 error +
                 `</span>
                 </div>`
                 $(".error-alert-concent").append(_html);
                 } else {
                 if (error.hasOwnProperty("name")) {
                 var _html = `<div class="error-alert-concent-div">
                 <span class="error-alert-concent-name">错误类型:</span>
                 <span class="error-alert-concent-content">` +
                 error.name +
                 `</span>
                 </div>`;
                 $(".error-alert-concent").append(_html);
                 }
                 if (error.hasOwnProperty("message")) {
                 var _html = `<div class="error-alert-concent-div">
                 <span class="error-alert-concent-name">错误信息:</span>
                 <span class="error-alert-concent-content">` +
                 error.message +
                 `</span>
                 </div>`
                 $(".error-alert-concent").append(_html);
                 }
                 if (error.hasOwnProperty("stack")) {
                 var _html = `<div class="error-alert-concent-div">
                 <span class="error-alert-concent-name">
                 详细信息:
                 </span>
                 <div><span class="error-alert-concent-content">` +
                 error.stack +
                 `</span></div>
                 </div>`
                 $(".error-alert-concent").append(_html);
                 }
                 }*/
            } else {
                    var _html = "<div class=\"error-alert-concent-div\">\n                 <span class=\"error-alert-concent-name\">错误信息:</span>\n                 <span class=\"error-alert-concent-content\">" + error + "</span>\n                 </div>";
                    $(".error-alert-concent").append(_html);
                }
            $(".error-alert-close").click(function () {
                $(".error-alert").remove();
            });
        };
    }

    return errorAlert;
});

//# sourceMappingURL=error_alert.js.map