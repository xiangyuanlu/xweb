/**
 * Created by wanghao on 2015/7/24.
 * 编辑器弹窗
 */
var dialog = {};
var htToolbarConfigLanguage=htToolbarConfigLanguage||{
        'wbt': '无标题',
        'ts': '提示',
        'qd': '确定',
        'qx': '取消'
    };
dialog.loading = {
    show: function (id, isFull) {
        $("#" + id).remove();
        var _w = $(window).width();
        var _h = $(window).height();
        var load = $(document.createElement('div'));
        $(document.body).append(load);
        load.attr("id", id);
        load.css({
            "width": _w + "px",
            "height": (_h - 50) + "px",
            "top": "50px",
            "left": "0px",
            "background-color": "rgba(255, 255, 255, 0.5)",
            "position": "absolute",
            "z-index": "100"
        });
        if (isFull) {
            load.css({"top": "0px", "height": _h + "px"});
        }

        //load.html("<img src='"+this.img+"' style='position:absolute;left:"+_w/2+"px;top:"+_h/2+"px;' />");
        load.html('<div class="sk-wandering-cubes" style="margin-top:200px;"><div class="sk-cube sk-cube1"></div><div class="sk-cube sk-cube2"></div></div></div>');

    },
    hide: function (id) {
        $("#" + id).remove();
    }
};


dialog.floatTips = function (msg, delay) {
    dialog.clearAllTips();
    if (!delay) {
        delay = 2000;
    }
    var _win = $(window);
    var _w = _win.width();
    var _h = _win.height();
    var id = new Date().getTime();
    var fh = '<div class="float-tips" style="display:none" id="' + id + '">' + msg + '</div>';
    $(document.body).append(fh);
    var ft = $("#" + id);
    ft.css("left", _w / 2 + "px");
    ft.css("bottom", "50%");
    ft.fadeIn("fast");
    setTimeout(function () {
        ft.fadeOut("slow");
        ft.remove();
    }, delay);
};

dialog.clearAllTips = function () {
    $(".float-tips").remove();
};

dialog.open = function (url, title, width, height, isMove) {
    if (!dialog.windowDialog) {
        dialog.windowDialog = new ht.widget.Dialog();
    }
    if (!width) {
        width = $(window).width() * 0.8;
        if (width < 900) {
            width = 900;
        }
    }
    if (!height) {
        height = $(window).height() * 0.8;
        if (height < 550) {
            height = 550;
        }
    }
    if (isMove == undefined) {
        isMove = true;
    }
    title = title ? title : htToolbarConfigLanguage.wbt;
    dialog.windowDialog.setConfig({
        title: title,
        titleAlign: "left",
        closable: true,
        draggable: isMove,
        contentPadding: 20,
        width: width,
        height: height,
        content: "<iframe style='width:100%;height:99%;border:0px;margin-top:10px' border='0' src='" + url + "'></iframe>"
    });
    dialog.windowDialog.show();
};

dialog.close = function () {
    if (dialog.windowDialog)dialog.windowDialog.hide();

};

dialog.alert = function (text, title) {
    if (!dialog.alertDialog) {
        dialog.alertDialog = new ht.widget.Dialog();
    }
    title = title ? title : htToolbarConfigLanguage.ts,
        dialog.alertDialog.setConfig({
            title: title,
            titleAlign: "left",
            closable: true,
            draggable: true,
            contentPadding: 20,
            content: text,
            buttons: [{
                id: "ok",
                label: htToolbarConfigLanguage.qd,
                className: "button-yes"
            }],
            buttonsAlign: "right",
            action: function (item, e) {
                dialog.alertDialog.hide();
            }
        });
    dialog.alertDialog.show();
};

/**
 * 确认框
 * @param opts
 * {
 * 		title:"提示",
 * 		text:"确认弹窗",
 * 		ok:
 * }
 */
dialog.prompt = function (text, okFn, cancelFn) {
    if (!dialog.promptDialog) {
        dialog.promptDialog = new ht.widget.Dialog();
    }
    dialog.promptDialog.setConfig({
        title: htToolbarConfigLanguage.ts,
        titleAlign: "left",
        closable: false,
        draggable: true,
        contentPadding: 20,
        content: text,
        buttons: [{
            id: "ok",
            label: htToolbarConfigLanguage.qd,
            className: "button-yes"
        }, {
            id: "cancel",
            label: htToolbarConfigLanguage.qx
        }],
        buttonsAlign: "right",
        action: function (item, e) {
            if (item.id == "ok" && okFn) {
                okFn();
            } else if (item.id == "cancel" && cancelFn) {
                cancelFn();
            }
            dialog.promptDialog.hide();
        }
    });
    dialog.promptDialog.show();
};

/**
 * @param params [{'label':'温度',value:'50℃'},{'label':'机柜名','value':'休息休息机柜'}]
 * @param position {x:111,y:222}
 * @param node
 */
dialog.showParameterTips = function (params, position, node) {
    var tipsId = Date.now();
    var htmlstr = '<div id="{tipsid}" class="dialog-dot after-dialog" style="display:block;z-index:999;background:rgba(255,255,255,0);border:0px;">\
	                     <div class="gu-dialog" style="background: rgba(136, 231, 255, 0.60) !important;"><span class="dialog-bot"></span> <span class="dialog-top"></span>\
	                     {ul}\
	                     </div>\
	                </div>';
    var ulstr = '<ul>';
    for (var i = 0, len = params.length; i < len; i++) {
        var param = params[i];
        ulstr += '<li>' + param.label + ':<span>' + param.value + '</span></li>';
    }
    ulstr += "</ul>";
    htmlstr = htmlstr.replace("{tipsid}", tipsId).replace("{ul}", ulstr);
    $(document.body).append(htmlstr);

    $("#" + tipsId).css("left", position.x).css("top", position.y);

    return tipsId;
};