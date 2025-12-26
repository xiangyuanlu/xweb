'use strict';

require(['vue2', 'jquery', 'jquery-form', 'i18n!page/system_upgrade/nls/vars', 'loading', 'simple_dialog', 'alert_dialog', 'ajax_service'],
    function (Vue, $, jForm, i18n, Loading, SimpleDialog, AlertDialog, ajaxService) {
        var ctx = ctx || '';
        var loading = new Loading();
        var UPLOAD_URL = '/api/v3/system/sysfile_upload';
        var UPGRADE_URL = '/api/v3/system/upgrade';
        var DIALOG_TIMEOUT = 3600000; // 提示框的保持展示时间

        var vm = new Vue({
            el: '#app',
            data: {
                i18n: i18n,
                file: '',
                disabledUpload: false,
                disabledUpgrade: true,
            },
            mounted() {
            },
            methods: {
                uploadPatch: function uploadPatch(event) {
                    // 解决第二次上传文件直接点击取消也会触发change事件问题
                    if (event.currentTarget.files.length <= 0) {
                        this.file = '';
                        this.disabledUpgrade = true;
                        return;
                    }
                    var file = event.currentTarget.files[0].name;
                    if (!file) {
                        SimpleDialog.warning(i18n.selectPatchPackageFile);
                        this.file = '';
                        this.disabledUpgrade = true;
                        return;
                    }
                    if (!file.match(/\.tar\.gz/i)) {
                        SimpleDialog.warning(i18n.selectTatGzPackage);
                        return;
                    }
                    this.file = file;
                    this.disabledUpgrade = false;

                    // 检查升级包名称，硬件平台-升级源版本--升级目标版本-版本属性.tgz
                },
                // 文件上传，成功后  开始系统升级
                upgradeFn: function upgradeFn() {
                    AlertDialog.confirmBox({
                        title: i18n.warning,
                        detail: i18n.confirmUpgrade,
                        confirm: i18n.confirmBtn,
                        cancel: i18n.cancel,
                        confirmFn: function (e) {
                            $(e).parent().hide();
                            loading.init({
                                target: '.system_upgrade'
                            });
                            setTimeout(() => {
                                upload();
                            }, 0);
                        }
                    });
                },
            },
        });

        // 上传文件，切片多次上传
        var bytesPerPiece = 2 * 1024 * 1024;
        // var totalNum = 0;
        function upload() {
            var blob = document.getElementById('fileField').files[0];
            var start = 0;
            var end;
            var index = 0;
            var fileSize = blob.size;
            var fileName = 'upgrade.tgz';

            // 计算文件切片总数
            // totalNum = Math.floor(fileSize / bytesPerPiece);
            while (start < fileSize) {
                end = start + bytesPerPiece;
                if (end > fileSize) {
                    end = fileSize;
                }

                var chunk = blob.slice(start, end); // 文件切片
                var formData = new FormData();
                formData.append('index', index);
                formData.append('filename', fileName);
                formData.append('file', chunk);
                var ret = uploadFn(formData);
                if (ret !== 'ok') return;
                start = end;
                index++;
            }
            doUpgrade();
        }

        function uploadFn(formData) {
            var ret;
            $.ajax({
                url: ctx + UPLOAD_URL,
                async: false,
                data: formData,
                type: 'POST',
                processData: false,
                contentType: false,
                timeout: 1800000,
                success: function success(json) {
                    if (json.error_code === "00") {
                        ret = 'ok';
                    } else {
                        SimpleDialog.warning(json.error_msg, DIALOG_TIMEOUT);
                        loading.stopLoading();
                    }
                }, error: function error(json) {
                    if (json.statusText == "timeout") {
                        SimpleDialog.error(i18n.timeout, DIALOG_TIMEOUT);
                    } else {
                        SimpleDialog.error(i18n.upgradeFailed, DIALOG_TIMEOUT);
                    }
                    loading.stopLoading();
                }
            });
            return ret;
        }

        // 升级
        function doUpgrade() {
            ajaxService.get(UPGRADE_URL, 180000).then(function (json) {
                if (json.error_code === "00") {
                    loading.stopLoading();
                    SimpleDialog.success(i18n.upgradeSuccess, DIALOG_TIMEOUT);
                } else {
                    loading.stopLoading();
                    SimpleDialog.warning(i18n.upgradeFailed, DIALOG_TIMEOUT);
                }
            })['catch'](function (err) {
                var errText = '';
                if (err.status == 500 || err.status == 502 || err.responseText == '') {
                    errText = i18n.upgradeFailed;
                } else if (err.statusText == "timeout") {
                    errText = i18n.timeout;
                } else {
                    errText = JSON.parse(err.responseText).error_msg;
                }
                SimpleDialog.error(errText, MAX_TIME);
                loading.stopLoading();
            });
        }
    });