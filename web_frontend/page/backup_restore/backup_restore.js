require(['jquery', 'i18n!page/backup_restore/nls/vars', 'alert_dialog', 'simple_dialog', 'jquery-form', "table", 'util', 'loading'], function ($, i18n, alertDialog, simpleDialog, jForm, Table, Util, loading) {

    var BACKUP_URL = '/api/v3/system/backup/export'; //  系统备份(配置导出)
    var RESTORE_URL = '/api/v3/system/backup/import'; // 系统还原(配置导入)
    const GET_DEVICE_VERSION = '/api/v2/system/info/version' //系统设备信息
    const BACK_EVENT = '/api/v3/system/backup/backup?backupname=' //备份
    const RESTORE_EVENT = '/api/v3/system/backup/restore?backupname=' //还原
    const DELETE_EVENT = '/api/v3/system/backup/delete?backupname=' //删除
    const GET_EVENT_LIST = '/api/v3/system/backup/list' //获取列表数据
    const CHECK_DEVICE_BACKUP_STATUS = '/api/v3/system/backup/status' //检测设备是否有正在进行的操作

    Vue.use(ELEMENT);
    window.vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                loaded: 0,
                restoreIntervalInstance: null,
                isC02Pro: false,
                dialogVisible: false,
                dialogLoading: false,
                onlyOneIsContinue: false,
                operateType: '',
                backupName: '',
                filePath: '',
                tableSelectName: '',
                instance1: null,
                loadingInstance: new loading(),
                tableData: [],
                processName: {
                    backup: i18n.backupN,
                    upload: i18n.uploadN,
                    delete: i18n.deleteN,
                    restore: i18n.restoreN,
                },
                tableOptions: {
                    columns: [{
                        title: i18n.no,
                        dataIndex: 'index',
                        width: '100px',
                        render: function (text, index, record) {
                            return index + 1;
                        }
                    },
                    {
                        title: i18n.backupName,
                        dataIndex: 'backupname',
                    },
                    {
                        title: i18n.backupTime,
                        dataIndex: 'backuptime',
                    },
                    {
                        title: i18n.operation,
                        dataIndex: 'operate',
                        width: '200px',
                        render: function (text, index, record) {
                            return `<span class='blue operate' data-type='download'>${i18n.downloadN}</span><span class='blue restore operate' data-type='restore'>${i18n.restoreN}</span><span class='red operate' data-type='delete'>${i18n.deleteN}</span>`
                        },
                        clickFn: function clickFn(text, index, record, ev) {
                            const name = record.backupname;
                            const type = ev.target.dataset.type;
                            if (type === 'download') {
                                vm.downloadBackupEvent(name);
                            } else {
                                vm.tableSelectName = name;
                                vm.openDialog(type);
                            }
                        }
                    }],
                    noDataText: i18n.noDataText,
                }
            }
        },
        computed: {
            dialogTitle() {
                if (this.operateType === 'backup') {
                    return i18n.backupN;
                } else if (this.operateType === 'upload') {
                    return i18n.uploadBackupFile;
                }
                return i18n.notification;
            },
            loadingText() {
                return `正在${this.processName[this.operateType]}`
            }
        },
        created() {
            this.getDeviceVersion();
        },
        methods: {
            /* ---------------- C02Pro相关代码开始 ---------------------- */
            conFirm() {
                switch (this.operateType) {
                    case 'backup':
                        this.backupEvent();
                        break;
                    case 'delete':
                        this.deleteBackupEvent();
                        break;
                    case 'restore':
                        this.resetBackupEvent();
                        break;
                    case 'upload':
                        this.uploadBackupEvent();
                        break;
                }
            },
            // 获取设备信息判断是C02还是C02Pro
            getDeviceVersion() {
                var _this = this;
                $.ajax({
                    url: `${GET_DEVICE_VERSION}`,
                    type: "GET",
                    async: false,
                    timeout: 3000,
                    success: function success(data) {
                        _this.isC02Pro = (data?.data?.hardware || '').includes('彩虹C02-PRO');
                        _this.$nextTick(() => {
                            // 是彩虹C02Pro
                            if(_this.isC02Pro) {
                                _this.getBackupStatus();
                                _this.renderTable();
                            }
                        })
                    },
                    error: function error(err) { 
                        simpleDialog.error(err?.error_msg || i18n.getDeviceError);
                    }
                })
            },
            // 获取此时备份状态--备份、删除、还原只能同时进行一个操作，且进行中不能进行其他操作
            getBackupStatus() {
                var _this = this;
                $.ajax({
                    url: `${CHECK_DEVICE_BACKUP_STATUS}`,
                    type: "GET",
                    async: false,
                    timeout: 3000,
                    success: function success(res, status, xhr) {
                        try {
                            if (xhr.status === 200 && res?.error_code == '00') {
                                if(res?.data && res.data !== '') {
                                    _this.onlyOneIsContinue = true;
                                    _this.operateType = res.data;
                                    alertDialog.confirmBox({
                                        title: i18n.notification,
                                        detail: `正在${_this.processName[_this.operateType]}中，${i18n.tryAgain}`,
                                    });
                                }
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.getStatusError);
                            }
                        }
                        catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.getStatusError);
                        }
                    },
                    error: function error(err) {
                        simpleDialog.error(err?.error_msg || i18n.getStatusError);
                     }
                })
            },
            // 表格初始化
            addColumnStyle(col) {
                col.forEach((item, index) => {
                    if (index >= 1) {
                        item.titleHTML = `<span class="addMargin">${item.title}</span>`;
                    }
                });
            },
            renderTable() {
                try {
                    this.addColumnStyle(this.tableOptions.columns);
                    this.instance1 = Table(
                        this.$refs.table,
                        this.tableOptions
                    );
                    this.getTableData()
                } catch (error) {
                    console.error(error)
                    simpleDialog.error(error);
                }
            },
            // 获取表格数据
            getTableData() {
                let _this = this;
                this.loadingInstance.init();
                $.ajax({
                    url: `${GET_EVENT_LIST}`,
                    type: "GET",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if (xhr.status === 200 && res?.error_code == '00') {
                                _this.tableData = res.data || [];
                                _this.tableData.forEach((item)=> {
                                    item.backupname = decodeURIComponent(item.backupname)
                                })
                                // 按最新时间排序
                                _this.tableData.sort((a,b)=> new Date(b.backuptime) - new Date(a.backuptime))
                                _this.instance1.update({
                                    dataSource: _this.tableData
                                });
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.requestError);
                            }
                            _this.loadingInstance.stopLoading();
                        }
                        catch (err) {
                            console.error(err);
                            simpleDialog.error(i18n.requestError);
                            _this.loadingInstance.stopLoading();
                        }
                    },
                    error: function (err) {
                        simpleDialog.error(err?.error_msg || i18n.requestError);
                        _this.loadingInstance.stopLoading();
                    },
                });
                // _this.tableData = [{order:"1",backupname:"backup_20250619113515",backuptime:"2025-6-21 14:46:00"}];
                // instance1.update({
                //     dataSource: _this.tableData
                // });
            },
            // 下载备份
            downloadBackupEvent: function downloadBackupEvent(name) {
                window.open(`${BACKUP_URL}${this.isC02Pro ? '?backupname=' + name : ''}`);
            },
            // 打开弹窗
            openDialog(type) {
                this.operateType = type;
                if (type === 'backup') {
                    if (this.tableData.length >= 10) {
                        simpleDialog.error(i18n.maximum);
                        return;
                    }
                    const time = Util.utcToDate(new Date().getTime() / 1000, 'yyyyMMddhhmmss');
                    this.backupName = `backup_${time}`;
                } else if (type === 'upload') {
                    if (this.tableData.length >= 10) {
                        simpleDialog.error(i18n.maximum);
                        return;
                    }
                    this.dialogLoading = false;
                } else {
                    if (this.onlyOneIsContinue) return;
                }
                this.dialogVisible = true;
            },
            // 对文件名称校验
            checkFileName(name) {
                const regex = /^[\w\u4e00-\u9fff-]+$/u;
                if (name === '') {
                    simpleDialog.error(i18n.noEmpty);
                    return false
                }
                if (!regex.test(name)) {
                    simpleDialog.error(i18n.special);
                    return false
                }
                if (this.tableData.find((item) => item.backupname === `${name}.tgz`)) {
                    simpleDialog.error(i18n.alreadyExists);
                    return false
                }
                return true
            },
            // 备份、还原、删除，只允许一个任务执行
            // 直接备份
            async backupEvent() {
                if (!this.checkFileName(this.backupName)) return;
                this.onlyOneIsContinue = true;
                this.dialogLoading = true;
                await this.sendAjax(`${BACK_EVENT}${this.backupName}`, 'POST');
            },
            // 还原备份
            async resetBackupEvent() {
                this.onlyOneIsContinue = true;
                this.dialogLoading = true;
                await this.sendAjax(`${RESTORE_EVENT}${this.tableSelectName}`, 'POST');
            },
            // 删除备份
            async deleteBackupEvent() {
                this.onlyOneIsContinue = true;
                this.dialogLoading = true;
                await this.sendAjax(`${DELETE_EVENT}${this.tableSelectName}`, 'DELETE');
            },
            sendAjax(url, method) {
                var _this = this;
                const type = this.operateType;
                const errorMsg = type !== 'restore' ? i18n.requestError : i18n.restoreError;
                return new Promise((resolve, reject) => {
                    $.ajax({
                        url: url,
                        type: method,
                        async: true,
                        contentType: "*/*;charset=UTF-8",
                        success: function (res, status, xhr) {
                            try {
                                if (xhr.status === 200 && res?.error_code == '00') {
                                    _this.dialogVisible = false;
                                    simpleDialog.success(`${_this.processName[type]}成功${ type === 'restore' ? `，${i18n.refresh}` : ''}`);
                                    if (type !== 'restore') {
                                        // 备份、删除成功后刷新列表数据
                                        _this.getTableData();
                                    }
                                } else {
                                    simpleDialog.error(res?.error_msg || errorMsg);
                                }
                                _this.onlyOneIsContinue = false;
                                _this.dialogLoading = false;
                                resolve();
                            }
                            catch (err) {
                                console.error(err);
                                simpleDialog.error(errorMsg);
                                _this.onlyOneIsContinue = false;
                                _this.dialogLoading = false;
                                reject();
                            }
                        },
                        error: function (err) {
                            simpleDialog.error(err?.error_msg || errorMsg);
                            _this.onlyOneIsContinue = false;
                            _this.dialogLoading = false;
                            reject();
                        },
                    });
                })
            },

            /**
             * C02Pro上传文件
             */
            openUploadFile() {
                $('#uploadFileUpload').click();
            },
            changeFile(el) {
                //判断文件类型
                const file = el.target.files[0];
                if (file) {
                    const name = file.name;
                    var suffixStart = name.lastIndexOf(".");
                    var realName = name.substring(0, suffixStart);
                    var suffix = name.substring(suffixStart, name.length).toUpperCase();
                    if (realName.length > 32) {
                        simpleDialog.error(i18n.limit);
                        document.getElementById('uploadFileUpload').value = '';
                        return false;
                    }
                    if (!this.checkFileName(realName)) {
                        document.getElementById('uploadFileUpload').value = '';
                        return false;
                    }
                    if (suffix !== ".TGZ") {
                        simpleDialog.error(i18n.incorrect + i18n.fileTypeError);
                        document.getElementById('uploadFileUpload').value = '';
                        return false;
                    }
                    this.filePath = name;
                }
            },
            uploadBackupEvent() {
                var _this = this;
                this.dialogLoading = true;
                $("#form1").ajaxSubmit({
                    url: `${RESTORE_URL}?filename=${this.filePath}`,
                    cache: false,
                    async: true,
                    data: $("#form1").formSerialize(),
                    type: 'POST',
                    dataType: 'json',
                    contentType: "*/*;charset=UTF-8",
                    success: function success(json) {
                        _this.dialogLoading = false;
                        if (json && json.error_code !== "00") {
                            simpleDialog.error(i18n.error + '：' + json.error_msg);
                        } else {
                            simpleDialog.success(i18n.uploadSuccess);
                            _this.dialogVisible = false;
                            // 刷新列表
                            _this.getTableData();
                        }
                    },
                    error: function error(json) {
                        _this.dialogLoading = false;
                        simpleDialog.error(i18n.error + '：' + i18n.restoreFail);
                    },
                });
            },

            /* ------------------- C02Pro相关代码结束--------------- */

            // C02还原事件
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
                    mountFn: function mountFn(e) {
                        // 修改“开始还原”按钮的样式及监听文件选择框的change事件
                        var confirmBtnEl = $(e).find(".c-alertBox__option-confirm");
                        confirmBtnEl.addClass("btn-upload").attr("disabled", true);
                        $("#uploadFileUpload").change(function (e) {
                            var fileName = e.target.value;
                            if (fileName && fileName.length > 0) {
                                confirmBtnEl.removeAttr("disabled");
                            } else {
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
             * C02上传文件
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
                        } else {
                            parent.vm && parent.vm.restoreFinish('success', json.error_msg);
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
                this.restoreIntervalInstance = setInterval(function () {
                    _this.showProgress();
                }, 1000);
            },
            showProgress: function showProgress() {
                parent.vm && parent.vm.showRestoreBox({
                    title: i18n.restore,
                    total: 100,
                    step: 0,
                    text: i18n.restoring
                });
                this.updateProgress();
            },
            updateProgress: function updateProgress() {
                if (++this.loaded >= 100) {
                    this.loaded = 99;
                }
                parent.vm && parent.vm.updateRestoreProgress(this.loaded);
            }
        }
    });
});
