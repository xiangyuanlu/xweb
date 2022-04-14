/**
 * Created by yangsanmei on 2016/11/29.
 */
require(['jquery',
    'vue2',
    'i18n!page/system_authorization/nls/vars',
    'jquery-form',
    'simple_dialog',
    'ajax_service',
    'alert_dialog',
], function ($, Vue, i18n, jForm, simpleDialog, ajax, alertDialog) {
    var GET_INFO = "/api/v2/system/system_information";
    // 使用iView
    var vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                systemInfo: {
                    "product": "",
                    "version": "",
                    "hardware": "",
                    "disk": "",
                    "sn": ""
                },
                diskSpaceModel: [
                    // {name: "home", description:'', used: 0, size: 0, available: 0},
                    // {name: "mnt", description:'', used: 0, size: 0, available: 0},
                    // {name: "sanDisk", description:'', used: 0, size: 0, available: 0}
                ]
            }
        },
        mounted: function mounted() {
            this.getSystemInfo();
        },
        methods: {
            getSystemInfo: function getSystemInfo() {
                var self = this;
                ajax.get(GET_INFO).then(function (json) {
                    self.diskSpaceModel = [];
                    if (json && json.data) {
                        for (var key in json.data) {
                            if (json.data[key]) {
                                // self.systemInfo[key] = json.data[key];
                                // 原有参数
                                self.systemInfo.product = json.data.product;
                                self.systemInfo.version = json.data.version;
                                self.systemInfo.hardware = json.data.hardware;
                                self.systemInfo.sn = json.data.sn;
                            }
                        }
                        // 磁盘参数
                        let blocks = json.data.blocks;
                        if(blocks.length > 0) {
                            blocks.forEach(function(block) {
                                let item = {};
                                item.name = block.name;
                                item.description = block.description;
                                item.used = block.used;
                                item.size = block.size;
                                item.available = block.available;
                                self.diskSpaceModel.push(item);
                            })
                        }
                    }
                }).catch(function (err) {
                    if (err.status == 403) {
                        simpleDialog.warning(i18n.permissionWarn);
                    } else {
                        simpleDialog.warning(i18n.getInfoFail);
                    }
                });
            },
            changeAuthorization: function changeAuthorization() {
                var _this = this;
                alertDialog.confirmBox({
                    title: i18n.ggsq,
                    detail: '<form id="form1" method="post" enctype="multipart/form-data">' +
                    '<span>' + i18n.lj + '：</span>' +
                    '<input type="file" id="uploadFileUpload" name="upload_file" accept=".key" />' +
                    '</form>',
                    cancel: i18n.cancel,
                    confirmFn: function confirmFn() {
                        var uploadStatus =  _this.uploadFile();
                        switch (uploadStatus) {
                            case 0:
                                simpleDialog.error(i18n.xzwj);
                                return false;
                                break;
                            case 1:
                                simpleDialog.error(i18n.wjlx);
                                return false;
                                break;
                            case 2:
                                simpleDialog.error(i18n.scsb);
                                return false;
                                break;
                            case 3:
                                simpleDialog.success(i18n.sccg);
                                _this.getSystemInfo();
                                break;
                        }
                    }
                });
            },
            // 上传文件
            uploadFile: function uploadFile() {
                var filePath = $("#uploadFileUpload").val();
                if (!filePath) {
                    return 0;
                }
                var suffixStart = filePath.lastIndexOf(".");
                var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
                if (suffix !== ".KEY") {
                    return 1;
                }
                var data = $("#form1").formSerialize();
                $("#form1").ajaxSubmit({
                    success: function (json) {
                        if (json && json.error_code !== "00") {
                            uploadStatus = 2;
                        }
                        uploadStatus = 3;
                    }, error: function (json) {
                        uploadStatus = 2;
                    },
                    url: ctx + "/api/v2/system/authorization",
                    async: false,
                    data: $("#form1").formSerialize(),
                    type: 'POST',
                    dataType: 'json'
                });
                return uploadStatus;
            },
            calcUsed(available, total) {
                if (available && total) {
                    let used = parseInt(total) - parseInt(available);
                    return (parseInt(used)/parseInt(total)).toFixed(2)
                }
                return 0
            }
        }
    });

});