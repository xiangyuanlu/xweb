require(['jquery', 'i18n!page/backup_restore/nls/vars', 'vue2', 'alert_dialog', 'simple_dialog', 'jquery-form'], function ($, i18n, Vue, alertDialog, simpleDialog, jForm) {

    var BACKUP_URL = '/api/v3/system/backup/export'; //  系统备份(配置导出)
    var RESTORE_URL = '/api/v3/system/backup/import'; // 系统还原(配置导入)

    var vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                loaded: 0,
                restoreIntervalInstance: null
            }
        },
        mounted: function mounted(){
        },
        methods: {
            // 备份事件
            backupEvent: function backupEvent() {
                window.open(BACKUP_URL);
            },
            // 还原事件
            restoreEvent: function restoreEvent() {
                var _this = this;
                alertDialog.confirmBox({
                    title: i18n.restore,
                    detail: '<form id="form1" method="post" enctype="multipart/form-data">' +
                    '<span>' + i18n.backupFile + '：</span>' +
                    ' <input type="file" id="uploadFileUpload" name="upload_file" accept="application/x-gzip" />' +
                    '<div id="restoreErrorMsg"></div>' +
                    '</form>',
                    confirm: i18n.startRestore,
                    cancel: i18n.cancel,
                    mountFn: function mountFn(e){
                        // 修改“开始还原”按钮的样式及监听文件选择框的change事件
                        var confirmBtnEl = $(e).find(".c-alertBox__option-confirm");
                        confirmBtnEl.addClass("btn-upload").attr("disabled", true);
                        $("#uploadFileUpload").change(function (e) {
                            var fileName=  e.target.value;
                            if(fileName && fileName.length > 0){
                                confirmBtnEl.removeAttr("disabled");
                            }else{
                                confirmBtnEl.attr("disabled", true);
                            }
                        })
                    },
                    confirmFn: function confirmFn(e) {
                        //判断文件类型
                        var filePath = $("#uploadFileUpload").val();
                        var suffixStart = filePath.lastIndexOf(".");
                        var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
                        if (suffix !== ".TGZ") {
                            simpleDialog.error(i18n.fileTypeError);
                            return false;
                        }
                        // 为了还原失败的时候展示上传弹窗
                        var _dialogEL = $(e).parent();
                        _dialogEL.hide();
                        _this.uploadFile(_dialogEL);
                        return false;
                    }
                });
            },
            /**
             * 上传文件
             */
            uploadFile: function uploadFile(dialogEL) {
                var _this = this;
                this.showProgress();
                $("#form1").ajaxSubmit({
                    success: function success(json) {
                        clearInterval(_this.restoreIntervalInstance);
                        if (json && json.error_code !== "00") {
                            parent.vm && parent.vm.restoreFinish('fail');
                            dialogEL.show();
                            $("#restoreErrorMsg").text(i18n.error + '：' + json.error_msg);
                        }else{
                            parent.vm && parent.vm.restoreFinish('success', i18n.restoreSuccess);
                            removeAlertDialog();
                        }
                    },
                    error: function error(json) {
                        clearInterval(_this.restoreIntervalInstance);
                        parent.vm && parent.vm.restoreFinish('fail');
                        dialogEL.show();
                        $("#restoreErrorMsg").text(i18n.error + '：' + i18n.restoreFail);
                    },
                    url: RESTORE_URL,
                    cache: false,
                    async: true,
                    data: $("#form1").formSerialize(),
                    type: 'POST',
                    dataType: 'json'
                });
                this.restoreIntervalInstance = setInterval(function(){
                    _this.showProgress();
                }, 1000);
            },
            showProgress: function showProgress(){
                parent.vm && parent.vm.showRestoreBox({
                    title: i18n.restore,
                    total: 100,
                    step: 0,
                    text: i18n.restoring
                });
                this.updateProgress();
            },
            updateProgress: function updateProgress(){
                if (++this.loaded >= 100) {
                    this.loaded = 99;
                }
                parent.vm && parent.vm.updateRestoreProgress(this.loaded);
            }
        }
    });
});
