'use strict';

;(function (f) {
    // 兼容RequireJS
    if (typeof define === 'function' && define.amd) {
        define(['ajax_service', 'jquery', 'underscore'], f);
    } // 兼容CommonJS
    else if (typeof exports === 'object' && typeof module !== 'undefined') {
            module.exports = f(require('ajax_service'), require('jquery'), require('underscore'));
        } // 兼容script标签引入方式
        else {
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

                g.XBUtil = f(ajaxService, $, _);
            }
})(function (ajaxService, $, _) {
    var CHINESE_REGEXP = /^[\u4e00-\u9fa5]{0,}$/;
    var AUTH_EMPLOYEE_WITH_ID_URL = '/api/v2/auth/employee?id=';
    var renderFullName = function renderFullName(member) {
        if (!member.attributes) return '';
        var _member$attributes = member.attributes;
        var last_name = _member$attributes.last_name;
        var first_name = _member$attributes.first_name;

        if (!last_name || !first_name) return '';
        if (CHINESE_REGEXP.test(last_name)) {
            return last_name + first_name;
        }
        return first_name + " " + last_name;
    };
    function getParams(params) {
        var arr = [];
        for (var key in params) {
            arr.push(key + '=' + params[key]);
        }
        return arr.join('&');
    }

    var getFirstLetter = function getFirstLetter(string) {
        var fc = '',
            fl = string[0];
        if (CHINESE_REGEXP.test(fl)) {
            fc = pinyin.getFirstLetter(fl);
        } else {
            fc = string.charAt(0);
        }
        return fc.toUpperCase();
    };
    var analysisData = function analysisData(employeeList) {
        var obj = {};
        employeeList.forEach(function (item) {
            //if(!item.name) return;

            var fc = getFirstLetter(item.name);
            item.fullName = renderFullName(item);
            item.firstChar = fc;
            obj[fc] ? obj[fc].push(item) : obj[fc] = [item];
        });
        return obj;
    };
    var splitFullName = function splitFullName(fullName) {
        if (CHINESE_REGEXP.test(fullName)) {
            return [fullName.substr(0, 1), fullName.substring(1)];
        } else {
            var arr = fullName.split(' ');
            return [arr[1], arr[0]];
        }
    };
    var convertEmployee = function convertEmployee(employee) {
        return {
            resource_id: employee.resource_id,
            attributes: employee
        };
    };

    function renderTree(el, data, setting) {
        var $el = $(el);
        return $.fn.zTree.init($el, setting, data);
    }
    function getCheckNodes(instance) {
        var nodes = instance.getCheckedNodes(true);
        return nodes.reduce(function (p, c) {
            p.push(c.id);
            return p;
        }, []);
    }
    var queryEmployee = function queryEmployee(id) {
        return ajaxService.getAsync(AUTH_EMPLOYEE_WITH_ID_URL + id).then(function (json) {
            return json.data;
        });
    };
    return {
        renderFullName: renderFullName,
        getParams: getParams,
        getFirstLetter: getFirstLetter,
        analysisData: analysisData,
        splitFullName: splitFullName,
        convertEmployee: convertEmployee,
        renderTree: renderTree,
        getCheckNodes: getCheckNodes,
        queryEmployee: queryEmployee
    };
});

//# sourceMappingURL=Common.js.map