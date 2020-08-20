function getQueryString(url,key) {
    var reValue = "";
    var ind = url.indexOf("?");

    if (ind > 0) {
        var tmp = url.substr(ind + 1).split("&");
        //遍历分解后的键值对
        for (var i = 0; i < tmp.length; i++) {
            //分解一个键值对
            var param = tmp[i].split("=");
            if ((param[0] == key) && (param[1] != "")) {
                //找到匹配的的键,且值不为空
                reValue = param[1];
                break;
            }
        }
    }

    return reValue;
}