/**
 *Created by xiaozui on 2016/4/27
 */
'use strict';

define(['underscore'], function (_) {
    var camel2MidLine = function camel2MidLine(str) {
        return str.replace(/[A-Z]/g, function ($0) {
            return '-' + $0.toLowerCase();
        });
    };
    var getStyleString = function getStyleString(obj) {
        if (_.isEmpty(obj)) return '';
        return _.reduce(_.keys(obj), function (pre, cur) {
            return pre += camel2MidLine(cur) + ':' + obj[cur] + ';';
        }, '');
    };
    return {
        camel2MidLine: camel2MidLine,
        getStyleString: getStyleString
    };
});

//# sourceMappingURL=string.js.map