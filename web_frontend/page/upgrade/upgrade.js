/**
 * Created by zhangliang on 2016/6/22.
 */
'use strict';

require(['vue', 'jquery', 'jquery-form', 'renderTable.js', 'i18n!page/upgrade/nls/vars', 'simple_dialog', 'alert_dialog', 'fetch', 'ajax_service', 'progressbar'], function (Vue, $, jForm, renderTable, i18n, SimpleDialog, AlertDialog, Fetch, ajaxService, Progressbar) {
    // var ctx = ctx ? ctx : window.location.origin +":7001";
    var ctx = ctx ? ctx : '';
    var VERSION_UPGRADE_URL = '/api/v3/system/version/upgrade';
    var VERSION_UPGRADE_SELF_URL = '/api/v3/system/version/upgradeself';
    var VERSION_ROLLBACK_URL = '/api/v3/system/version/rollback';
    var VERSION_UPLOAD_URL = '/api/v3/system/version/upload';
    var VERSION_INFO_URL = '/api/v3/system/version/info';
    var VERSION_DECOMPRESS_URL = '/api/v3/system/version/decompress';
    var VERSION_CHECK_SOLUTION_URL = '/api/v3/system/version/checksolution';
    var CHECK_DISK_URL = "/api/v3/system/version/checkdisk";

    var MAX_TIME = 20 * 24 * 60 * 60 * 1000; // 时间最大值（20天）

    var oTable = null;
    var vm = new Vue({
        el: '#app',
        data: {
            i18n: i18n,
            curr_version: '',
            curr_time: '',
            up_version: '',
            up_time: '',
            file: '',
            upgradeData: null,
            upgradeProcess: {
                "total": 0,
                'step': 0,
                'information': []
            },
            patchStatus: false,
            patchId: '',
            last_version: '',
            operateType: 0, // 0--升级，1--回滚
            disabledUpload: false,
            versionInfo: [], // 用于保存版本信息（可能包括KE/GU/AU/DCIM/DCOM）
            upgradeSelfCount: 0,
            progressbar: null },
        // 进度条
        ready: function ready() {
            init(this);
        },
        methods: {
            uploadPatch: function uploadPatch(event) {
                // this.selectFile();
                // 解决第二次上传文件直接点击取消也会触发change事件问题
                if (event.currentTarget.files.length <= 0) {
                    return;
                }
                this.file = event.currentTarget.files[0].name;
                if (this.file == '') {
                    SimpleDialog.warning(i18n.selectPatchPackageFile);
                    return;
                }
                if (!this.file.match(/\.patch/i)) {
                    SimpleDialog.warning(i18n.selectTatGzPackage);
                    return;
                }
                // 检查patch包命名格式，解决方案-硬件平台-升级源版本_升级目标版本.patch
                // var fileObj = $("#fileField")[0].files;
                // if (fileObj || fileObj.length || !(/^.+-.+-V.+_V.+-.+\.patch$/.test(fileObj[0].name))) {
                //     SimpleDialog.showBox({
                //         boxType: 'warn',
                //         time: 2000,
                //         text: i18n.fileNameWarn
                //     });
                //     return;
                // }

                // 检查升级包名称，硬件平台-升级源版本--升级目标版本-版本属性.patch
                var infoArr = this.file.split("-");
                if (infoArr.length > 0) {
                    // 升级原版本需要与当前版本保持一致
                    if (infoArr[3] == this.curr_version) {
                        // 上传了相同的补丁包
                        SimpleDialog.warning(i18n.noSamePackage);
                        document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                        return;
                    }
                    /* else if (infoArr[1] != this.curr_version) {
                         // 提示“加载文件错误，请检查升级文件”（与后端保持一致）
                         SimpleDialog.warning(i18n.disabledUpload);
                         document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                         return;
                     }*/
                }
                this.disabledUpload = true;
                this.checkDisk(event.currentTarget.files[0].size);
            },
            // 版本回滚
            versionRollback: function versionRollback() {
                var self = this;
                var detailText = i18n.currentVersion + ": " + this.curr_version + '\<br>' + i18n.lastVersion + ": " + this.last_version + '\<br>' + i18n.sureToRollback; //显示的提示信息，可以传入html字符串
                AlertDialog.confirmBox({
                    title: i18n.prompt,
                    detail: detailText, //显示的提示信息，可以传入html字符串
                    confirm: i18n.confirm, //确认按钮文本默认确定
                    cancel: i18n.cancel, //取消按钮文本默认不展示
                    confirmFn: function confirmFn() {
                        self.operateType = 1;
                        ajaxService.get(VERSION_ROLLBACK_URL).then(function (json) {
                            if (json.error_code == '00') {
                                parent.vm.startGetProcess('rollback');
                            } else {
                                SimpleDialog.warning(json.error_msg);
                            }
                        })['catch'](function (err) {
                            SimpleDialog.error(i18n.rollbackFail);
                        });
                    }

                });
            },
            // 一键升级
            aKeyUpgrade: function aKeyUpgrade() {
                var detailText = i18n.currentVersion + ": " + this.curr_version + '\<br>' + i18n.upgradeVersion + ": " + this.up_version + '\<br>' + i18n.sureToUpgrade;
                AlertDialog.confirmBox({
                    title: i18n.prompt,
                    detail: detailText, //显示的提示信息，可以传入html字符串
                    confirm: i18n.confirm, //确认按钮文本默认确定
                    cancel: i18n.cancel, //取消按钮文本默认不展示
                    confirmFn: doUpgrade
                });
            },
            // 自升级,成功后才开始系统升级,自升级会出现挂掉的情况，所以需要发起第二次请求来决定是否是升级失败
            upgradeBySelf: function upgradeBySelf() {
                ++this.upgradeSelfCount;
                var self = this;
                ajaxService.get(VERSION_UPGRADE_SELF_URL, 60000).then(function (json) {
                    if (json.error_code === "00" && json.data) {
                        doUpgrade();
                        self.upgradeSelfCount = 0;
                    } else {
                        SimpleDialog.warning(json.error_msg);
                    }
                })['catch'](function (err) {
                    if (err.statusText == "timeout") {
                        SimpleDialog.error(i18n.timeout);
                    } else {
                        if (self.upgradeSelfCount == 1) {
                            setTimeout(function () {
                                self.upgradeBySelf();
                            }, 2000);
                        } else {
                            SimpleDialog.error(i18n.upgradeFailed);
                        }
                    }
                });
            },
            // 获取解压结果，解压成功后就去请求校验结果
            getDecompress: function getDecompress() {
                var self = this;
                ajaxService.get(VERSION_DECOMPRESS_URL, 180000).then(function (json) {
                    if (json.error_code == "00") {
                        $(".progress-bar p").html('<pre>2/3：   ' + i18n.decompressed + '    </pre>');
                        self.getCheckSolution();
                        $(".progress-bar p").html('<pre>3/3：   ' + i18n.checking + ' ...    </pre>');
                    } else {
                        SimpleDialog.warning(json.error_msg);
                        vm.progressbar.finished();
                        vm.progressbar = null;
                    }
                })['catch'](function (json) {
                    vm.up_version = '';
                    vm.up_time = '';
                    vm.patchStatus = false;
                    vm.patchId = '';
                    var errText = '';
                    vm.progressbar.finished();
                    vm.progressbar = null;
                    if (json.status == 500 || json.responseText == '') {
                        errText = i18n.patchFalse;
                    } else {
                        errText = JSON.parse(json.responseText).error_msg;
                    }
                    SimpleDialog.warning(errText, MAX_TIME);
                    vm.disabledUpload = false;
                    document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                });
            },
            // 获取检验结果
            getCheckSolution: function getCheckSolution() {
                var self = this;
                ajaxService.get(VERSION_CHECK_SOLUTION_URL, 180000).then(function (json) {
                    if (json.error_code == "00") {
                        var localJson = json.data;
                        self.up_version = localJson.uversion;
                        self.up_time = localJson.utime;
                        self.patchStatus = true;
                        self.patchId = localJson.upgrade_id;
                        self.versionInfo = localJson.versionInfo;
                        SimpleDialog.success(i18n.uploadSucceed);
                        document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                        var dataList = localJson.modules.sort(compareData('name'));
                        oTable.update({ dataSource: dataList });
                        self.disabledUpload = false;
                    } else {
                        SimpleDialog.warning(json.error_msg);
                    }
                    self.progressbar.close();
                    self.progressbar = null;
                })['catch'](function (json) {
                    vm.up_version = '';
                    vm.up_time = '';
                    vm.patchStatus = false;
                    vm.patchId = '';
                    var errText = '';
                    vm.progressbar.close();
                    vm.progressbar = null;
                    if (json.status == 500 || json.responseText == '') {
                        errText = i18n.patchFalse;
                    } else if (json.statusText && json.statusText == "timeout") {
                        errText = i18n.checkTimeout;
                    } else {
                        errText = JSON.parse(json.responseText).error_msg;
                    }
                    SimpleDialog.warning(errText, MAX_TIME);
                    vm.disabledUpload = false;
                    document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                });
            },
            checkDisk: function checkDisk(size) {
                if (!size || isNaN(size)) {
                    SimpleDialog.warning(i18n.getFileFailed);
                    return;
                }
                size = size / (1024 * 1024); // 转换成MB
                var param = {
                    patchsize: size
                };
                ajaxService.post(CHECK_DISK_URL, param).then(function (json) {
                    if (json.error_code == "00") {
                        uploadFile();
                    } else {
                        SimpleDialog.warning(json.error_msg);
                        vm.disabledUpload = false;
                    }
                })['catch'](function (json) {
                    var errText = '';
                    if (json.status == 500 || json.responseText == '') {
                        errText = i18n.getFileFailed;
                    } else if (json.statusText && json.statusText == "timeout") {
                        errText = i18n.checkTimeout;
                    } else {
                        errText = JSON.parse(json.responseText).error_msg;
                    }
                    SimpleDialog.error(errText);
                    vm.disabledUpload = false;
                    document.getElementById("fileField").value = ""; // 清除上传文件按钮值
                });
            }
        },
        computed: {
            disabledRollback: function disabledRollback() {
                return this.last_version == '' || this.last_version == undefined;
            },
            disabledUpgrade: function disabledUpgrade() {
                return this.up_version == '' || this.up_version == undefined;
            },
            upgradeTitleText: function upgradeTitleText() {
                var text = '';
                if (this.curr_version) {
                    text += i18n.currentVersion + ': ' + this.curr_version + '\n' + i18n.fbsj + ': ' + this.curr_time + '\n';
                }
                if (this.up_version) {
                    text += i18n.aKeyUpgrade + ': ' + this.up_version + '\n' + i18n.fbsj + ': ' + this.up_time + '\n';
                }
                return text;
            }
        }
    });

    // 一键升级
    function doUpgrade() {
        ajaxService.get(VERSION_UPGRADE_URL, 30000).then(function (json) {
            vm.operateType = 0;
            if (json.error_code === "00" && json.data) {
                parent.vm.upgradeProcess.information = {
                    type: 'ing',
                    text: i18n.upgradeText,
                    warn: i18n.upgradeWarn
                };
                parent.vm.startGetProcess('upgrade');
            } else {
                SimpleDialog.warning(i18n.upgradeFailed);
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
        });
    }

    // 上传文件，上传成功后就去请求解压
    function uploadFile() {
        $("#form1").ajaxSubmit({
            success: function success(json) {
                if (json.error_code == "00") {
                    $(".progress-bar p").html('<pre>2/3：   ' + i18n.decompressing + ' ...    </pre>');
                    vm.getDecompress();
                } else {
                    SimpleDialog.warning(json.error_msg);
                }
            }, error: function error(json) {
                vm.up_version = '';
                vm.up_time = '';
                vm.patchStatus = false;
                vm.patchId = '';
                var errText = '';
                vm.progressbar.close();
                vm.progressbar = null;
                if (json.status == 500 || json.responseText == '') {
                    errText = i18n.patchFalse;
                } else if (json.statusText == "timeout") {
                    errText = i18n.uploadTimeOut;
                } else {
                    errText = JSON.parse(json.responseText).error_msg;
                }
                SimpleDialog.error(errText, MAX_TIME);
                vm.disabledUpload = false;
                document.getElementById("fileField").value = ""; // 清除上传文件按钮值
            }, xhr: function xhr() {
                var myXhr = $.ajaxSettings.xhr();
                // 判断是否正在上传过程中，是就监听上传进度
                if (myXhr.upload) {
                    myXhr.upload.addEventListener('progress', function (ev) {
                        var loaded = ev.loaded; // 已经上传大小的情况
                        var total = ev.total;
                        // 获取进度，展示进度条
                        if (!vm.progressbar) {
                            vm.progressbar = new Progressbar({
                                text: "1/3:\t\t\t " + loaded + "/" + total + "\t\t\t\t",
                                success: i18n.uploadSucceed,
                                failed: i18n.patchFalse
                            }); // 初始化进度组件
                        }
                        // 更新进度条数据
                        vm.progressbar.loading(loaded, total, '<pre>1/3：   ' + loaded + ' / ' + total + ' ' + i18n.byte + '    </pre>'); // 加载进度
                    }, false);
                }
                return myXhr;
            },
            url: ctx + VERSION_UPLOAD_URL,
            async: true,
            data: $("#form1").formSerialize(),
            type: 'POST',
            dataType: 'json',
            timeout: 1800000
        });
    }

    function compareData(compareKey) {
        return function (obj1, obj2) {
            var value1 = obj1[compareKey];
            var value2 = obj2[compareKey];
            if (value1 < value2) {
                return -1;
            } else if (value1 > value2) {
                return 1;
            } else {
                return 0;
            }
        };
    }

    // 初始化，获取系统升级相关信息
    function init(Vue) {
        var url = ctx + VERSION_INFO_URL;
        var option = {
            method: 'GET',
            headers: {
                'Accept': 'application/json',
                'Content-Type': 'application/json'
            }
        };
        //获取当前版本信息
        fetchData(url, option).then(function (json) {
            if (json) {
                json = json.data;
                Vue.versionInfo = json.versionInfo;
                Vue.curr_version = json.version;
                Vue.curr_time = json.time;
                Vue.last_version = json.lversion;
                Vue.up_version = json.uversion;
                Vue.up_time = json.utime;
                json.modules = json.modules.sort(compareData('name'));
                // 设置表格高度
                setTimeout(function () {
                    var headerHeight = $('.config-content').height() - $('.up-first').height() - 24;
                    $('.up-second').css('height', headerHeight + 'px');
                }, 0);
            }
            oTable = renderTable(Vue.$els.table, Vue.upgradeData, json);
        });
    }

    function fetchData(url, option) {
        return Fetch(url, option).then(function (response) {
            if (response.ok) {
                return response.json();
            } else {
                var error = new Error(response.statusText);
                error.response = response;
                throw error;
            }
        })['catch'](function (error) {
            return console.error(error);
        });
    }
});

//# sourceMappingURL=upgrade.js.map