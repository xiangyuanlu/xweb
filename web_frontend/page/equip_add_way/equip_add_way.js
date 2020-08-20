require(['jquery', 'i18n!page/equip_add_way/nls/vars', 'simple_dialog'], function ($, vars, simpleDialog) {
    var ctx = ctx ? ctx : '';
    try {
        language(vars);
        $(document).ready(function () {
            var product = getProductInfo();
            if(product == "au"){
                $(".display-gu").remove();
            }
        });
        $("[name='p-add-way']").click(function (event) {
            if(parent && parent.changeStepByRadioBtn){
                var index = 0;
                switch ($(this).attr("id")){
                    case "radio1":
                        parent.currentSubSystemType = undefined;
                        index = 0;
                        break;
                    case "radio2":
                        parent.currentSubSystemType = undefined;
                        index = 1;
                        break;
                    case "radio3":
                        parent.currentSubSystemType = undefined;
                        index = 2;
                        break;
                    case "radio4":
                        parent.currentSubSystemType = undefined;
                        index = 3;
                        break;
                    case "radio5":
                        parent.currentSubSystemType = undefined;
                        index = 4;
                        break;
                    case "radio6":
                        parent.currentSubSystemType = 10;// 当前subsystem类型
                        index = 2;
                        break;
                    case "radio7":
                        parent.currentSubSystemType = 10;// 当前subsystem类型
                        index = 3;
                        break;
                    default:
                        parent.currentSubSystemType = 10;// 当前subsystem类型
                        break;
                }
                parent.changeStepByRadioBtn(index);
            }
        });
        // var x_product = document.cookie.match(/X_PRODUCT=(.+)/);
        // if (x_product && x_product.length > 1) {
        //     x_product = x_product[1];
        // } else {
        //     x_product = "gu";
        // }
        // if (x_product != "gu") {
        //     $(".display-gu").css("display", "none");
        // }
    } catch (error) {
        simpleDialog.showBox({
            boxType: 'error',// ['ok', 'warn', 'confirm', 'error']
            time: 2000,
            text: vars.operateFailed
        });
        throw error;
    }
    function language(vars) {
        $("*[data-i18n]").each(function () {
            var i18n_name = $(this).attr("data-i18n");
            $(this).text(vars[i18n_name]);
        });
    }
    function getProductInfo(){
        var x_product = "";
        $.ajax({
            url: ctx + "/api/v2/system/info/env.js",
            type: 'GET',
            async: false,
            timeout : 3000,
            contentType: "*/*;charset=UTF-8",
            success: function(info){
                x_product = info.match(/PRODUCT:'(.+)',/);
                if (x_product && x_product.length > 1) {
                    x_product = x_product[1];
                } else {
                    x_product = "gu";
                }
            },
            error : function(json, textStatus){
                x_product = "gu";
            }
        });
        return x_product;
    }
});