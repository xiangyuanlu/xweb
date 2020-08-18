'use strict';

;(function (f) {
    /* // CommonJS
     if (typeof exports === 'object' && typeof module !== 'undefined') {
         module.exports = f(
             require('jquery')
         );
     }
     // RequireJS
     else */if (typeof define === 'function' && define.amd) {
        define(['jquery'], f);
    } else if (typeof exports === 'object' && typeof module !== 'undefined') {
        module.exports = f(require('jquery'));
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

        g.ajaxService = f($);
    }
})(function ($) {
    var get, post, put, del;

    var getAsync = get = function (url) {
        var timeout = arguments.length <= 1 || arguments[1] === undefined ? 10000 : arguments[1];

        return new Promise(function (resolve, reject) {
            $.ajax({
                url: url,
                timeout: timeout,
                type: "GET",
                success: function success(json) {
                    resolve(json);
                },
                error: function error(err) {
                    reject(err);
                },
                complete: function complete(xhr, status) {
                    if(xhr.status == 401){
                        redirectUrl();
                    }
                    if (status == 'timeout') {
                        xhr.abort();
                        reject(status);
                    }
                }
            });
        });
    };
    var postAsync = post = function (url, option) {
        var timeout = arguments.length <= 2 || arguments[2] === undefined ? 10000 : arguments[2];

        return new Promise(function (resolve, reject) {
            $.ajax({
                url: url,
                timeout: timeout,
                type: 'POST',
                data: JSON.stringify(option),
                contentType: "*/*;charset=UTF-8",
                processData: false,
                success: function success(json) {
                    resolve(json);
                },
                error: function error(err) {
                    reject(err);
                },
                complete: function complete(xhr, status) {
                    if(xhr.status == 401){
                        redirectUrl();
                    }
                    if (status == 'timeout') {
                        xhr.abort();
                        reject(status);
                    }
                }
            });
        });
    };
    var putAsync = put = function (url, option) {
        var timeout = arguments.length <= 2 || arguments[2] === undefined ? 10000 : arguments[2];

        return new Promise(function (resolve, reject) {
            $.ajax({
                url: url,
                timeout: timeout,
                type: 'PUT',
                data: JSON.stringify(option),
                contentType: "*/*;charset=UTF-8",
                processData: false,
                success: function success(json) {
                    resolve(json);
                },
                error: function error(err) {
                    reject(err);
                },
                complete: function complete(xhr, status) {
                    if(xhr.status == 401){
                        redirectUrl();
                    }
                    if (status == 'timeout') {
                        xhr.abort();
                        reject(status);
                    }
                }
            });
        });
    };
    var deleteAsync = del = function (url) {
        var timeout = arguments.length <= 1 || arguments[1] === undefined ? 10000 : arguments[1];

        return new Promise(function (resolve, reject) {
            $.ajax({
                url: url,
                timeout: timeout,
                type: "DELETE",
                success: function success(json) {
                    resolve(json);
                },
                error: function error(err) {
                    reject(err);
                },
                complete: function complete(xhr, status) {
                    if(xhr.status == 401){
                        redirectUrl();
                    }
                    if (status == 'timeout') {
                        xhr.abort();
                        reject(status);
                    }
                }
            });
        });
    };

    /**
     * 重定向到登陆页
     */
    var redirectUrl = function redirectUrl(){
        var date = new Date();
        date.setTime(date.getTime() - (60 * 60 * 1000));
        document.cookie = "X_GU_SID=;path=/" + ";expires=" + date.toUTCString();
        document.cookie = "USER_ID=;path=/" + ";expires=" + date.toUTCString();
        document.cookie = "ACCOUNT=;path=/" + ";expires=" + date.toUTCString();
        document.cookie = "USER_NAME=;path=/" + ";expires=" + date.toUTCString();
        top.window.location.replace("/page/login/login.html");
    };

    /*
    * 业务相关接口
    * 根据 resource_id 查找 CI 项
    * getItem ( resource_id )   异步请求
    * getItemSync ( resource_id )  同步请求
    * */
    var getItem = function getItem(id) {
        var params = {
            "output": [],
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": id
                }]
            }],
            "translate": 1,
            "sorts": [],
            "page": {
                "number": 1,
                "size": 1
            }
        };
        return postAsync("/api/v2/cmdb/resources/items", params);
    };
    var getItemSync = function getItemSync(id) {
        var params = {
            "output": [],
            "where": [{
                "terms": [{
                    "field": "resource_id",
                    "operator": "eq",
                    "value": id
                }]
            }],
            "translate": 1,
            "sorts": [],
            "page": {
                "number": 1,
                "size": 1
            }
        };
        var data = null;
        $.ajax({
            url: "/api/v2/cmdb/resources/items",
            timeout: 10000,
            type: 'POST',
            data: JSON.stringify(params),
            contentType: "*/*;charset=UTF-8",
            processData: false,
            async: false
        }).then(function (res) {
            data = res;
        });
        return data;
    };

    /*
    * 设置 CI 项的 attributes
    * attributes  (object)
    * */
    var setItem = function setItem(id, attributes) {
        var obj = {
            resources: [{
                resource_id: id,
                attributes: attributes
            }]
        };
        return put('/api/v2/cmdb/resources', obj);
    };

    /*
    * 根据 relation 查找 CI 项
    * id  父id
    * ci_type (array | number)  查找特定的 ci_type
    * relation_code 查找特定的关系码
    * */
    var getItemsByRelation = function getItemsByRelation(id) {
        var ci_type = arguments.length <= 1 || arguments[1] === undefined ? [2, 3, 5] : arguments[1];
        var relation_code = arguments.length <= 2 || arguments[2] === undefined ? 5 : arguments[2];

        if (typeof ci_type == "number") {
            ci_type = [ci_type];
        };
        var where = ci_type.map(function (i) {
            return {
                terms: [{
                    field: 'ci_type',
                    operator: 'eq',
                    value: '' + i
                }]
            };
        });
        var obj = {
            relation_code: '' + relation_code,
            resource_id: id,
            where: where
        };
        return post('/api/v2/cmdb/resources/relations', obj);
    };

    /*
    *  为 id1, id2 绑定指定 relation
    *  relation_code （number） 默认为 5
    * */
    var bindRelation = function bindRelation(id1, id2) {
        var relation_code = arguments.length <= 2 || arguments[2] === undefined ? 5 : arguments[2];

        var obj = {
            relations: [{
                resource_id1: id1,
                resource_id2: id2,
                relation_code: relation_code
            }]
        };
        return post('/api/v2/cmdb/resources', obj);
    };

    /*
    * 树回显接口
    * ids （array）被勾选的节点
    * 更具勾选的节点，返回需要展开的节点顺序
    * spreadSync 为同步请求
    * */
    var spread = function spread(ids) {
        var type = arguments.length <= 1 || arguments[1] === undefined ? 0 : arguments[1];

        var data = { ids: ids, type: type };
        return post('/api/v2/view/tree/space/spread', data);
    };

    var spreadSync = function spreadSync(ids) {
        var type = arguments.length <= 1 || arguments[1] === undefined ? 0 : arguments[1];

        var data = null;
        $.ajax({
            url: "/api/v2/view/tree/space/spread",
            timeout: 10000,
            type: 'POST',
            data: JSON.stringify({ ids: ids, type: type }),
            contentType: "*/*;charset=UTF-8",
            processData: false,
            async: false
        }).then(function (res) {
            data = res;
        });
        return data;
    };

    window.$AJAX = {
        get: get,
        post: post,
        put: put,
        del: del,
        getAsync: getAsync,
        postAsync: postAsync,
        putAsync: putAsync,
        deleteAsync: deleteAsync,

        getItem: getItem,
        getItemSync: getItemSync,
        setItem: setItem,
        getItemsByRelation: getItemsByRelation,
        bindRelation: bindRelation,
        spread: spread,
        spreadSync: spreadSync
    };
    return window.$AJAX;
});

//# sourceMappingURL=ajax_service.js.map