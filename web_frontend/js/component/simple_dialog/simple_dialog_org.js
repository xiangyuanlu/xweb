/**
 * Created by zhangliang on 2016/7/25.
 */
'use strict';

function clickClose() {
    var oBox = document.getElementsByClassName('simple-dialog-container');
    if (oBox && oBox.length > 0) {
        document.body.removeChild(oBox[oBox.length - 1]);
    }
    var oBackground = document.getElementById('simple-dialog-c-alertBox__background');
    if (oBackground) {
        document.body.removeChild(oBackground);
    }
}

function initComponet(boxType, time, text) {
    var boxClassName = undefined,
        imgClassName = undefined;
    boxClassName = ' simple-dialog-background-' + boxType + '-box';
    imgClassName = ' simple-dialog-background-' + boxType;
    //创建提示框
    //var oBox = document.getElementsByClassName('simple-dialog-container');
    //if (!oBox) {
    var oBox = document.createElement('span');
    oBox.className = 'simple-dialog-container';
    document.body.appendChild(oBox);
    var htmlStr = '\n                    <div class="simple-dialog-title">\n                        <span class="simple-dialog-close"></span>\n                    </div>\n                    <div class="simple-dialog-content">\n                        <span class="simple-dialog-img"></span>\n                        <span class="simple-dialog-text"> ' + text + '</span>\n                    </div>\n                    <div class="simple-dialog-option">\n                    </div>\n                ';
    oBox.innerHTML = htmlStr;
    //添加特定class
    oBox.className += boxClassName;
    oBox.querySelector('.simple-dialog-img').className += imgClassName;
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
    //  }

    return {
        removeBox: function removeBox() {
            clickClose();
        }
    };
}

function showBox(_ref) {
    var _ref$boxType = _ref.boxType;
    var boxType = _ref$boxType === undefined ? 'ok' : _ref$boxType;
    var _ref$time = _ref.time;
    var time = _ref$time === undefined ? 2000 : _ref$time;
    var _ref$text = _ref.text;
    var text = _ref$text === undefined ? '修改成功 ！' : _ref$text;

    return initComponet(boxType, time, text);
}

//# sourceMappingURL=simple_dialog_org.js.map