/**
 * Created by xululu on 2016/5/6.
 */
define(["jquery", 'css!js/component/inputselectbox/inputselectbox.css'], function ($) {

    var inputSelectBox = function (object) {
        var label = Math.floor(Math.random() * 100 + 1);

        var theValue = ""; //文本框中的内容
        var data = {
            optionObjs: [],
            //options : "",
            parentsDiv: ""
        };
        //data.options = object.options;
        data.optionObjs = object.optionObjs;
        data.parentsDiv = object.parentsDiv;
        if (object.callBackFunc != undefined) {
            data.callBackFunc = object.callBackFunc;
        }
        var parentsDiv = data.parentsDiv;
        //$(parentsDiv).off('click');
        createSelectContent(); //创建输入复选框

        //用户获取输入下拉框中的值
        function getValue() {
            var obj = {
                optionsId: $(parentsDiv).find(".inputClass").attr("optionIdlabel"),
                optName: $(parentsDiv).find(".inputClass").attr("value")
            }
            return obj;
        }

        this.getValue = getValue;

        var createSelectUnderDiv = function (arry) {
            var content = arry;
            $(parentsDiv).find(".selectClass").empty();
            var html = "";
            for (var i = 0; i < content.length; i++) {
                var optId = content[i].optionsId;
                var optName = content[i].optionsName;
                if (i == content.length - 1) {
                    html += "<div class='optionClass lastOption' id=" + optId + " data-id=" + optId + ">" + optName + "</div>";
                } else {
                    html += "<div class='optionClass' id=" + optId + " data-id=" + optId + ">" + optName + "</div>";
                }
            }
            $(parentsDiv).find(".selectClass").html(html);
        };
        this.createSelectUnderDiv = createSelectUnderDiv;

        function createSelectContent() {
            var titleHtml = "";
            titleHtml += '<div class="outDivClass">';
            titleHtml += '<div class="inputSelectClass" style="position:relative;">';
            //titleHtml += '<div class="inputClass" contenteditable="true"   ></div>';
            titleHtml += '<input class="inputClass" type="text" optionIdlabel = "" autocomplete="off" value=""/>';
            titleHtml += '<div class="trangleClass" ></div>';
            titleHtml += '</div>';
            titleHtml += '<div class="selectClass" ></div>';
            titleHtml += '</div>';
            $(data.parentsDiv).empty();
            $(data.parentsDiv).append(titleHtml);

            /*$(parentsDiv).on('keypress',".inputClass", function (e) {
             //$(".inputClass").keypress(function(e) {//space；32 enter:13
             console.log(e.keyCode);
             //if(e.keyCode == 32 ||  e.keyCode == 13 || (e.keyCode >= 48 && e.keyCode <= 57)){
             var selectedObj = [];
             //var inputvalue = $(".inputClass").val();
             var inputvalue = $(this).val().trim();
             if(!inputvalue) return ;
             for(var i=0; i< data.optionObjs.length; i++){
             if(data.optionObjs[i].optionsName.indexOf(inputvalue) > -1){
             selectedObj.push(data.optionObjs[i]);
             }
             }
             createSelectUnderDiv(selectedObj);
             //}
             });*/
            var $container = $(parentsDiv).find(".outDivClass");

            function bodyClick(e) {
                var selectedObj = [];

                if ($(e.target) == $container || $.contains($container.get(0), e.target))  return;
                $(parentsDiv).find('.selectClass').empty();
                $input = $(parentsDiv).find(".inputClass");
                var inputVal = $input.val(),
                    optionLabel = inputVal;
                data.optionObjs.forEach(function (obj) {
                    if (obj.optionsName.indexOf(inputVal) > -1) {
                        inputVal = obj.optionsName;
                        optionLabel = obj.optionsId;
                    }
                });

                $input.attr("optionIdlabel", optionLabel);
                $input.attr("value", inputVal);
                //createSelectUnderDiv(selectedObj);
                $("body").off('click', bodyClick);
            };

            $(parentsDiv).on('click', ".trangleClass", function () {
                $(this).prev().focus();
                var selectClass = $(this).parent().parent().find('.selectClass');
                if (selectClass.children().length == 0) {
                    selectClass.empty();
                    var thewidth = $(this).parent().css("width");
                    var selectHtml = "";
                    //var content = data.options;

                    for (var i = 0; i < data.optionObjs.length; i++) {
                        var optId = data.optionObjs[i].optionsId;
                        var optName = data.optionObjs[i].optionsName;
                        if (i == data.optionObjs.length - 1) {
                            selectHtml += "<div class='optionClass' id=" + optId + " data-id=" + optId + " style='border-bottom: 1px solid #7EBEE4;'>" + optName + "</div>";
                        } else {
                            selectHtml += "<div class='optionClass' id=" + optId + " data-id=" + optId + ">" + optName + "</div>";
                        }
                    }
                    // $(".optionClass").css("width", thewidth);
                    selectClass.find(".optionClass").css("width", thewidth);
                    selectClass.append(selectHtml);
                    $("body").on('click', bodyClick);
                } else {
                    selectClass.empty();
                }
                $(parentsDiv).on('click', ".optionClass", function () {
                    var selectClass = $(this).parent();
                    var inputClass = $(this).parent().parent().find('.inputClass');
                    inputClass.attr("value", $(this)[0].innerHTML);
                    inputClass.attr("optionIdlabel", $(this).attr("id"));
                    inputClass.val($(this)[0].innerHTML);
                    selectClass.empty();
                    if (data.callBackFunc != undefined) {
                        data.callBackFunc($(this));
                    }
                });

            });

        }

    }
    return inputSelectBox;
});