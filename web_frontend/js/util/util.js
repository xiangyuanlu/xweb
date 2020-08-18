/**
 * Created by xiaozui on 2016/5/12.
 */
define(function () {
    String.prototype.textLength = function() {
        if(this === window){
            return 0;
        }
        return this.replace(/[^\x00-\xff]/g,"01").length;
    };
    String.prototype.textWidth = function () {
        if(this === window){
            return 0;
        }
        var font = arguments.length <= 0 || arguments[0] === undefined ? "12px Microsoft Yahei" : arguments[0];
        var canvas = document.createElement("canvas"),
            context = canvas.getContext("2d");
        context.font = font;
        var metrics = context.measureText(this);
        return metrics.width;
    };
    String.prototype.getChars = function(num, index) {
        if(this === window){
            return "";
        }
        var len = this.length,
            index = index || 0,
            charCode = -1;
        for (var i = index; i < len && num > 0; i++) {
            charCode = this.charCodeAt(i);
            if (charCode >= 0 && charCode <= 128) num -= 1;
            else num -= 2;
        }
        return this.substr(index, i);
    };
    String.prototype.ellipsis = function (length) {
        if(this === window){
            return "";
        }
        var font = arguments.length <= 1 || arguments[1] === undefined ? "12px Microsoft Yahei" : arguments[1];
        var ellipsis = arguments.length <= 2 || arguments[2] === undefined ? "..." : arguments[2];
        var temp = trimmed = this;
        if (temp.textWidth(font) <= length) return temp;
        do {
            temp = temp.substring(0, temp.length - 1);
            trimmed = temp + ellipsis;
        } while (trimmed.textWidth(font) > length);
        return trimmed;
    };
    String.prototype.ellipsisInMiddle = function (length) {
        if(this === window){
            return 0;
        }
        var pattern = arguments.length <= 1 || arguments[1] === undefined ? 1 : arguments[1];
        var font = arguments.length <= 2 || arguments[2] === undefined ? "12px Microsoft Yahei" : arguments[2];
        var ellipsis = arguments.length <= 3 || arguments[3] === undefined ? "..." : arguments[3];
        if (this.textWidth(font) <= length) return this;
        var isNum = typeof pattern === "num",
            suffix = "";
        if (isNum) {
            suffix = this.substr(-1, pattern);
        } else {
            var strArr = this.split(pattern);
            suffix = strArr.pop();
        }
        var suffixNum = suffix.length;
        var temp = trimmed = this.substring(0, this.length - suffixNum);
        suffix = ellipsis + suffix;
        do {
            temp = temp.substring(0, temp.length - 1);
            trimmed = temp + suffix;
        } while (trimmed.textWidth(font) > length);
        return trimmed;
    };

    function dotStr(str, strLen) {
        if(!str) return "";
        var STR_LENGTH = strLen || 26;
        if(str.textLength() <= STR_LENGTH) return str;
        var newStr = "",
            last = str.split("/").pop(),
            rest = STR_LENGTH - last.textLength() - 3;
        if(rest>0) {
            newStr = str.getChars(rest) + "..." + last;
        }else {
            newStr = str.substr(0,1) + "..." + last.getChars(20, last.length - 20);
        }
        return newStr;
    }
    function utcToDate(utc, format) {
        if(!utc) return "";
        format = format ? format : "yyyy-MM-dd hh:mm:ss";
        var date = new Date(utc * 1000);

        var o = {
            "M+" : date.getMonth() + 1, // month
            "d+" : date.getDate(), // day
            "h+" : date.getHours(), // hour
            "m+" : date.getMinutes(), // minute
            "s+" : date.getSeconds(), // second
            "q+" : Math.floor((date.getMonth() + 3) / 3), // quarter
            "S" : date.getMilliseconds()
        };
        if (/(y+)/.test(format)) {
            format = format.replace(
                RegExp.$1,
                (date.getFullYear() + "").substr(4 - RegExp.$1.length)
            );
        }
        for ( var k in o) {
            if (new RegExp("(" + k + ")").test(format)) {
                format = format.replace(
                    RegExp.$1,
                    RegExp.$1.length == 1 ? o[k] : ("00" + o[k]).substr(("" + o[k]).length)
                );
            }
        }

        return format;
    }
    function setProjTreeNodeIcon(node) {
        var _type = node.ci_type;
        var _group = node.space_type;
        if (_type == 5) {
            var img = _type+"_"+_group;
            node.icon = "/images/treeicon/"+img+".png";
        }
        else if (_type) {
            // 机柜设备改图标
            if (_type==2&&node.device_type&&(node.device_type.indexOf("1.6")==0)) {
                node.icon = "/images/treeicon/5_1.png";
            }
            else {
                node.icon = "/images/treeicon/"+_type+".png";
            }
        }
        else {
            node.icon = "/images/treeicon/proj.png";
        }
    }
     return {
         dotStr: dotStr,
         utcToDate: utcToDate,
         setProjTreeNodeIcon: setProjTreeNodeIcon
     }
});