'use strict';

require(['jquery', 'i18n!page/device_private_protocol/nls/vars', 'simple_dialog'], function ($, i18n, SimpleDialog) {

    var PRIVATE_URL = '/api/v3/device/private';

    var resource_id; //url传入的resid

    init();

    /**
     * 全局初始化
     * **/
    function init() {
        langeTranslate();
        resource_id = getQueryString('resource_id'); //获取url传入的resid
        getCurrentRange(resource_id)
            .then(function (resources) {
                return classifyRessources(resources);
            }).then(function (classifiedRES) {
                render(classifiedRES);
                initEvent();
            });
    }

    /**
     * 获取测点当前设置范围
     */
    function getCurrentRange(resource_id) {
        return new Promise(function (resolve, reject) {
            $.ajax({
                url: PRIVATE_URL,
                type: 'POST',
                contentType: 'application/json',
                data: JSON.stringify({
                    resource_id: resource_id,
                    operate: 'get_range',
                    data: {
                        type: 0 // 类型 0-全部，1-浮点，2-整型，3-字符型
                    }
                }),
                success: function success(json) {
                    // console.log(json.data)
                    if (json.data) {
                        resolve(json.data || [])
                    } else {
                        SimpleDialog.showBox({
                            boxType: 'warn',
                            time: 2000,
                            text: i18n.acqErr
                        });
                        reject(json)
                    }
                },
                error: function error(err) {
                    SimpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: i18n.acqErr
                    });
                    // console.log('err: ', err);
                    reject(err);
                }
            });
        });
    }

    /**
     * 设置函数
     * **/
    function setPrivate(option, type, $eventTr) {
        //设置
        $.ajax({
            url: PRIVATE_URL,
            type: 'POST',
            contentType: 'application/json',
            data: JSON.stringify(option),
            success: function success(json) {
                if (json.error_code == '00') {
                    if (type == "set") {
                        SimpleDialog.showBox({
                            boxType: 'ok',
                            time: 2000,
                            text: i18n.szcg
                        });
                    } else if (type == "reset") {
                        SimpleDialog.showBox({
                            boxType: 'ok',
                            time: 2000,
                            text: i18n.czcg
                        });
                        switch ($eventTr.parents('table').attr('id')) {
                            case 'float':
                            {
                                $eventTr.find('input.lower_limit').val('1.0');
                                $eventTr.find('input.upper_limit').val('100.0');
                            }
                                break;
                            case 'integer':
                            {
                                $eventTr.find('input.lower_limit').val('1');
                                $eventTr.find('input.upper_limit').val('100');
                            }
                                break;
                            case 'character':
                            {
                                $eventTr.find('input.lower_limit').val('abc');
                            }
                                break;
                        }
                    }
                }
            },
            error: function error(err) {
                if (type == "set") {
                    SimpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: i18n.szsb
                    });
                } else if (type == "reset") {
                    SimpleDialog.showBox({
                        boxType: 'warn',
                        time: 2000,
                        text: i18n.czsb
                    });
                }
            }
        });
    }

    /**
     * 初始化事件绑定
     * **/
    function initEvent() {
        //初始化事件
        $('.expand').on({
            'click': function click() {
                var _this = $(this);
                var $type = _this.hasClass('float-expand') ? 'float' : 'integer';
                var expandFlag = _this.hasClass('close'); //expandFlag用于标记展开与否
                if (!expandFlag) {
                    $('.table-wrap-' + $type).css({height: '300px'});
                    _this.addClass('close');
                    _this.data('expand', '1');
                } else {
                    $('.table-wrap-' + $type).css({height: '150px'});
                    _this.removeClass('close');
                    _this.data('expand', '0');
                }
            }
        });

        // set事件
        var option = {
            resource_id: resource_id,
            operate: "set_range",
            data: {
                enable: true
            }
        };
        $('.setting').on({
            'click': function click() {
                var _thisTr = $(this).parents('tr');
                var _thisTable = $(this).parents('table');
                var _lower_limit = _thisTr.find('input.lower_limit').val(); //获取下限值
                var  _upper_limit = _thisTr.find('input.upper_limit').val(); //获取上限值

                option.data.spot_id = _thisTr.attr('data-value');
                switch (_thisTable.attr('id')) {
                    case 'float':
                    {
                        if (checkValidation(_lower_limit, 'float') && checkValidation(_upper_limit, 'float')) {
                            if (parseFloat(_lower_limit) <= parseFloat(_upper_limit)) {
                                option.data.lower_limit = parseFloat(_lower_limit);
                                option.data.upper_limit = parseFloat(_upper_limit);
                            } else {
                                SimpleDialog.showBox({
                                    boxType: 'warn',
                                    time: 2000,
                                    text: i18n.compared
                                });
                                return;
                            }
                        } else return;
                    }
                        break;
                    case 'integer':
                    {
                        if (checkValidation(_lower_limit, 'integer') && checkValidation(_upper_limit, 'integer')) {
                            if (parseInt(_lower_limit) >= 0 && parseInt(_upper_limit) >= 0) {
                                if (parseInt(_lower_limit) > 255 || parseInt(_upper_limit) > 255) {
                                    SimpleDialog.showBox({
                                        boxType: 'warn',
                                        time: 2000,
                                        text: i18n.notLarger
                                    });
                                    return;
                                }
                                if (parseInt(_lower_limit) <= parseInt(_upper_limit)) {
                                    option.data.lower_limit = parseInt(_lower_limit);
                                    option.data.upper_limit = parseInt(_upper_limit);
                                } else {
                                    SimpleDialog.showBox({
                                        boxType: 'warn',
                                        time: 2000,
                                        text: i18n.compared
                                    });
                                    return;
                                }
                            } else {
                                SimpleDialog.showBox({
                                    boxType: 'warn',
                                    time: 2000,
                                    text: i18n.reInput
                                });
                                return;
                            }
                        } else return;
                    }
                        break;
                    case 'character':
                    {
                        if (checkValidation(_lower_limit, 'char')) {
                            if (_lower_limit.length != 36) {
                                SimpleDialog.showBox({
                                    boxType: 'warn',
                                    time: 2000,
                                    text: i18n.noThan36
                                });
                                return;
                            } else {
                                option.data.lower_limit = _lower_limit;
                                option.data.upper_limit = '';
                            }
                        } else return;
                    }
                        break;
                }
                setPrivate(option, "set");
            }
        });

        //reset事件
        var resetOption = {
            resource_id: resource_id,
            operate: 'reset_spot',
            data: {
                spot_id: ''
            }
        };
        $('.reset').on({
            'click': function click() {
                var _thisTr = $(this).parents('tr');
                resetOption.data.spot_id = _thisTr.attr('data-value');
                setPrivate(resetOption, "reset", _thisTr);
            }
        });
    }

    /**
     * 根据id首项分类，1为浮点型 2为整型和字符型
     * **/
    function classifyRessources(resAll) {
        //测点分类
        var resObj = {
            "float": [],
            "integer": [],
            "character": []
        };
        var floatArr = [],
            intArr = [],
            charArr = [];
        for (var k = 0; k < resAll.length; k++) {
            if (resAll[k].value_type == "float") {
                floatArr.push(resAll[k]);
            } else if (resAll[k].value_type == "int") {
                intArr.push(resAll[k]);
            } else if (resAll[k].value_type == "char") {
                charArr.push(resAll[k]);
            }
        }
        if (floatArr.length == 0 && intArr.length == 0 && charArr.length == 0) {
            SimpleDialog.showBox({
                boxType: 'warn',
                time: 2000,
                text: i18n.noneData
            });
        } else {
            if (floatArr.length != 0) {
                resObj.float = sortResources(floatArr);
            } 
            
            if (intArr.length != 0) {
                resObj.integer = sortResources(intArr);
            }
            
            if (charArr.length != 0) {
                resObj.character = sortResources(charArr);
            }
        }

        return resObj;
    }

    /**
     * 根据id的第二项排序'1_1_..'
     * **/
    function sortResources(res) {
        //针对分类后的测点进行排序
        var sortedRes = [],
            temp;
        var resLen = res.length;
        for (var i = 0; i < resLen; i++) {
            for (var j = resLen - 1; j > i; j--) {
                if (parseInt(res[j].spot_id.split('_')[1]) < parseInt(res[j - 1].spot_id.split('_')[1])) {
                    temp = res[j];
                    res[j] = res[j - 1];
                    res[j - 1] = temp;
                }
            }
        }
        sortedRes = res;
        return sortedRes;
    }

    /**
     * 渲染函数
     * **/
    function render(resObj) {
        //渲染

        var floatHTML = '',
            intHTML = '',
            charHTML = '';
        var floatArr = isEmptyObject(resObj) ? [] : resObj.float,
            intArr = isEmptyObject(resObj) ? [] : resObj.integer,
            charArr = isEmptyObject(resObj) ? [] : resObj.character;

        for (var i in floatArr) {
            floatHTML += '<tr id="' + floatArr[i].resource_id + '" data-value="' + floatArr[i].spot_id + '">\
                    <td>' + floatArr[i].spot_name + '</td>\
                    <td>' + i18n.lowerLimit + '<input type="text" class="lower_limit" placeholder="' + (!isNaN(floatArr[i].lower_limit)?floatArr[i].lower_limit : '-100.0') + '"></td>\
                    <td>' + i18n.upperLimit + '<input type="text" class="upper_limit" placeholder="' + (!isNaN(floatArr[i].upper_limit)?floatArr[i].upper_limit : '1000.0') + '"></td>\
                    <td><button class="reset">' + i18n.resetBtn + '</button></td>\
                    <td><button class="setting">' + i18n.setBtn + '</button></td>\
                    </tr>';
        }
        for (var j in intArr) {
            var upperLimitValue = (intArr[j].upper_limit == '0') ? '0' : (intArr[j].upper_limit || i18n.placeholderInt_up);
            intHTML += '<tr id="' + intArr[j].resource_id + '" data-value="' + intArr[j].spot_id + '">\
                    <td>' + intArr[j].spot_name + '</td>\
                    <td>' + i18n.lowerLimit + '<input type="text" class="lower_limit" placeholder="' + (intArr[j].lower_limit || '0') + '"></td>\
                    <td>' + i18n.upperLimit + '<input type="text" class="upper_limit" placeholder="' + upperLimitValue + '"></td>\
                    <td><button class="reset">' + i18n.resetBtn + '</button></td>\
                    <td><button class="setting">' + i18n.setBtn + '</button></td>\
                    </tr>';
        }
        for (var k = 0; k < charArr.length; k++) {
            charHTML += '<tr id="' + charArr[k].resource_id + '" data-value="' + charArr[k].spot_id + '">\
                    <td>' + charArr[k].spot_name + '</td>\
                    <td>' + i18n.valueText + '<input type="text" class="lower_limit" placeholder="' + i18n.placeholderChar + '"></td>\
                    <td><button class="reset">' + i18n.resetBtn + '</button></td>\
                    <td><button class="setting">' + i18n.setBtn + '</button></td></tr>';
        }
        $('#float').html(floatHTML);
        $('#integer').html(intHTML);
        $('#character').html(charHTML);
    }

    /**
     * 有效值校验
     * **/
    function checkValidation(name, type) {
        var reg = new RegExp(/^[\-\+]?\d+$/);
        switch (type) {
            //case 'float': reg =  new RegExp(/^(-?\d+)(\.\d+)$/); break;  //强检验 只允许输入浮点数
            case 'float':
                reg = new RegExp(/^-?\d+\.?\d*$/);
                break;
            case 'integer':
                reg = new RegExp(/^[\-\+]?\d+$/);
                break;
            case 'char':
                reg = new RegExp(/^[_0-9a-zA-Z]+$/);
                break;
        }
        if (!reg.test(name)) {
            SimpleDialog.showBox({
                boxType: 'warn',
                time: 2000,
                text: i18n.reInput
            });
            return false;
        } else {
            return true;
        }
    }

    /**
     * 解析url获取参数
     * **/
    function getQueryString(key) {
        //获取url对应参数值
        var reValue = "";
        var url = document.URL;
        var ind = url.indexOf("?");

        if (ind > 0) {
            var tmp = url.substr(ind + 1).split("&");
            //遍历分解后的键值对
            for (var i = 0; i < tmp.length; i++) {
                //分解一个键值对
                var param = tmp[i].split("=");
                if (param[0] == key && param[1] != "") {
                    //找到匹配的的键,且值不为空
                    reValue = param[1];
                    break;
                }
            }
        }

        return reValue;
    }

    /**
     * i18n对应赋值
     * **/
    function langeTranslate() {
        // i18n
        $("[data-value]").each(function (index, item) {
            var $item = $(item);
            var key = $item.attr("data-value");
            $item.attr("data-value", i18n[key]);
            //$item.text(i18n[key]);
        });
    }

    /**
     * 判断是否空对象
     * **/
    function isEmptyObject(obj) {
        var t;
        for (t in obj)
            return !1;
        return !0;
    }
});

