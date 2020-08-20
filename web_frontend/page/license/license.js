/**
 * Created by yangsanmei on 2016/11/29.
 */
require(['jquery',
    'i18n!page/license/nls/vars',
    'jquery-form',
    'simple_dialog'
], function ($, vars, jForm, simpleDialog) {
    /**
     * 国际化处理
     */
    function language() {
        var _vars = $("[data-i18n]");
        for(var i =0;i<_vars.length;i++){
            var key = $(_vars[i]).attr("data-i18n");
            $(_vars[i]).text(vars[key]);
        }
    }

    function initialize() {
        getAuthorizationStatus(function(json) {
            if (json && json.error_code == "00") {
               $('#serialNumber').val(json.data.sn);
            }
        });
        language();
    }
    initialize();


    $("#btnUpload").on('click', function () {
        $("#uploadFileUpload").click();
    });

    $("#uploadFileUpload").on('change', function () {
        $("#upload_path").val($("#uploadFileUpload").val());
    });

    $("#btnSave").on('click', function () {
        var filePath = $("#uploadFileUpload").val();
        if (!filePath) {
            // 选择一个文件
            simpleDialog.showBox({
                boxType: 'error',
                time: 2000,
                text: vars.xzwj
            });
            return;
        }
        var suffixStart = filePath.lastIndexOf(".");
        var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
        if (suffix !== ".KEY") {
            // 文件后缀错误
            simpleDialog.showBox({
                boxType: 'error',
                time: 2000,
                text: vars.wjlx
            });
            return;
        }
        uploadFile(function(json) {
            if (json && json.error_code !== "00") {
                // 上传失败
                simpleDialog.showBox({
                    boxType: 'error',
                    time: 2000,
                    text: vars.scsb
                });
            } else {
                // 上传成功
                var checkCount = 0;
                var checkAuthorizationInterval = setInterval(function () {
                    getAuthorizationStatus(function(json) {
                        if (json && json.error_code == "00") {
                            if(json.data.status==true){
                                clearInterval(checkAuthorizationInterval);
                                simpleDialog.showBox({
                                    boxType: 'ok',
                                    time: 1000,
                                    text: vars.sccg
                                });

                                setTimeout(function() {
                                    window.location.replace("/page/login/login.html");
                                }, 1000);
                            }
                        }
                    }, function(reject) {
                    });
                    if(checkCount ++ > 2) {
                        clearInterval(checkAuthorizationInterval);
                        simpleDialog.showBox({
                            boxType: 'error',
                            time: 2000,
                            text: vars.illegalLicense
                        });
                    }
                }, 500);
            }
        }, function(reject) {
            // 上传失败
            simpleDialog.showBox({
                boxType: 'error',
                time: 2000,
                text: vars.scsb
            });
        })
    });

    /**
     * 上传文件
     */
    function uploadFile(onSuccess, onFailed) {
        var data = $("#form1").formSerialize();
        $("#form1").ajaxSubmit({
            url: ctx + "/api/v2/system/authorization",
            data: data,
            type: 'POST',
            dataType: 'json',
            success: onSuccess,
            error: onFailed
        });
    }
    /*
     * 检查权限
     */
    function getAuthorizationStatus(onSuccess, onFailed) {
        var url = "/api/v2/system/authorization";
        $.ajax({
            type: 'GET',
            url: url,
            cache: false,
            dataType: "json",
            success: onSuccess,
            error: onFailed
        });
    };
});
