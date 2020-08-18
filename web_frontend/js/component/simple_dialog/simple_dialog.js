;(function (f) {
    // RequireJS
    if (typeof define === 'function' && define.amd) {
        define(['jquery','css!js/component/simple_dialog/simple_dialog.css', 'css!../../../css/component/font-awesome/css/font-awesome.min.css'], f);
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

        g.simpleDialog = f($);
    }
})(function ($) {

    function clickClose() {
        var oBox = document.getElementsByClassName('simple-dialog-container');
        if (oBox && oBox.length > 0) {
            var parentNode = oBox[oBox.length - 1].parentNode;
            parentNode.removeChild(oBox[oBox.length - 1]);
        }
        var oBackground = document.getElementById('simple-dialog-c-alertBox__background');
        if (oBackground) {
            var parentNode = oBackground.parentNode;
            oBackground.removeChild(oBackground);
        }
    }

    function initComponet(boxType, time, text) {
        var boxClassName = undefined,
            imgClassName = undefined;
        boxClassName = ' simple-dialog-background-' + boxType + '-box';
        // imgClassName = ' simple-dialog-background-' + boxType;
        if (boxType == 'warn') {
            imgClassName = "fa-exclamation-circle";
        } else if (boxType == 'confirm') {
            imgClassName = "fa-question-circle-o";
        } else if (boxType == 'error') {
            imgClassName = "fa-times-circle-o";
        } else {
            imgClassName = "fa-check-circle-o";
        }
        //创建提示框
        var oBox = document.createElement('span');
        oBox.className = 'simple-dialog-container';
        var htmlStr = '\n                    <div class="simple-dialog-title">\n                        <i class="simple-dialog-close fa fa-times fa-4x"></i>\n                    </div>\n                    <div class="simple-dialog-content">\n                        <i class="simple-dialog-img fa fa-5x "></i>\n                        <span class="simple-dialog-text"> ' + text + '</span>\n                    </div>\n                    <div class="simple-dialog-option">\n                    </div>\n                ';
        oBox.innerHTML = htmlStr;
        //添加特定class
        oBox.className += boxClassName;
        oBox.querySelector('.simple-dialog-img').className += imgClassName;
        document.body.appendChild(oBox);
        //关闭按钮事件监听
        var oClose = oBox.querySelector('.simple-dialog-close');
        oClose.addEventListener('click', function (ev) {
            clickClose();
        }, false);
        //定时自动关闭
        setTimeout(function () {
            clickClose();
        }, time);
        //创建背景蒙版
        // let oBackground = document.getElementById('c-alertBox__background');
        // if (!oBackground) {
        //     oBackground = document.createElement('div');
        //     oBackground.id = 'c-alertBox__background';
        //     document.body.appendChild(oBackground);
        // }
        // }
        return {
            removeBox: function removeBox() {
                clickClose();
            }
        };
    }

    // 401错误时清除缓存跳到登录界面
    $(document).ajaxError(function(err, a, b, c){
        if(a.status == 401){
            var date = new Date();
            date.setTime(date.getTime() - (60 * 60 * 1000));
            document.cookie = "X_GU_SID=;path=/" + ";expires=" + date.toUTCString();
            document.cookie = "USER_ID=;path=/" + ";expires=" + date.toUTCString();
            document.cookie = "ACCOUNT=;path=/" + ";expires=" + date.toUTCString();
            document.cookie = "USER_NAME=;path=/" + ";expires=" + date.toUTCString();
            top.window.location.replace("/page/login/login.html");
        }
    });
    return {
        showBox: function showBox(_ref) {
            var _ref$boxType = _ref.boxType;
            var boxType = _ref$boxType === undefined ? 'ok' : _ref$boxType;
            var _ref$time = _ref.time;
            var time = _ref$time === undefined ? 2000 : _ref$time;
            var _ref$text = _ref.text;
            var text = _ref$text === undefined ? '' : _ref$text;

            return initComponet(boxType, time, text);
        },
        success: function success(text) {
            var time = arguments.length <= 1 || arguments[1] === undefined ? 2000 : arguments[1];

            return initComponet('ok', time, text);
        },
        warning: function warning(text) {
            var time = arguments.length <= 1 || arguments[1] === undefined ? 2000 : arguments[1];

            return initComponet('warn', time, text);
        },
        error: function error(text) {
            var time = arguments.length <= 1 || arguments[1] === undefined ? 2000 : arguments[1];

            return initComponet('error', time, text);
        },
        confirm: function confirm(text) {
            var time = arguments.length <= 1 || arguments[1] === undefined ? 2000 : arguments[1];

            return initComponet('confirm', time, text);
        }
    };
});
