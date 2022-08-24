require(['vue2', 'iview', 'iview/locale', 'jquery', 'table', 'ajax_service', 'simple_dialog', 'js/component/panigition/panigition', 'alert_dialog', 'i18n!page/protocol_file/nls/vars', 'loading', 'util', 'jquery-form'],
    function(Vue, iview, locale, $, table, ajax, simpleDialog, Pagination, alertDialog, i18n, loading, Util) {
        Vue.use(iview, { locale: locale['default'] });

        var GET_LIST_URL = "/api/v3/protocol/list"; // 获取协议列表
        var UPLOAD_URL = "/api/v3/protocol/import"; // 导入协议描述文件
        var DELETE_URL = "/api/v3/protocol/delete?name="; // 删除协议

        var tableConfig = {
            order: { startIndex: 1 },
            // rowClick: function rowClick(record, index) {
            // },
            // rowSelection: {
            //     onSelect: function onSelect(record, selected, selectedRows, index) {
            //     },
            //     onSelectAll: function onSelectAll(selected, selectedRows, changeRows) {
            //     }
            // },
            columns: [{
                title: i18n.name,
                dataIndex: 'name',
                width: '10%'
            }, {
                title: i18n.desc,
                dataIndex: 'desc',
                width: '20%'
            }, {
                title: i18n.agent,
                dataIndex: 'agent'
            }, {
                title: i18n.version,
                dataIndex: 'version'
            }, {
                title: i18n.time,
                dataIndex: 'updated_at',
                render: function render(text, index, record) {
                    return Util.utcToDate(text);
                }
            }, {
                title: i18n.op,
                dataIndex: 'builtin',
                render: function render(text, index, record) {
                    if (text == 1) {
                        return '-';
                    }
                    return '<span class="p-table-operate" data-type="delete" title="' + i18n.delete + '">' + i18n.delete + '</span>';
                },
                clickFn: function clickFn(text, index, record, ev) {
                    switch (ev.target.dataset.type) {
                        case 'delete':
                            vm.deleteEvent(record);
                            break;
                        default:
                            break;
                    }
                }
            }]
        };
        var loadingInstance = new loading();
        window.vm = new Vue({
            el: '#app',
            data: function data() {
                return {
                    i18n: i18n,
                    currentPageSize: 20,
                    currentPageNum: 1,
                    pageSize: [10, 20, 50],
                    total: 0,
                    importModal: false, // 展示导入弹窗
                    fileName: "", // 上传的文件名
                    pageInstance: null, // 分页实例

                }
            },
            mounted: function mounted() {
                var _this = this;
                var tableDOM = document.querySelector("#main");
                var pageDOM = document.querySelector("#pagination");
                this.tableInstance = new table(tableDOM, tableConfig);
                this.pageInstance = new Pagination(pageDOM, this.pageLength, function(i) {
                    _this.currentPageNum = i;
                    _this.getTableData();
                });
                this.getTableData();
                this.$refs.file.onchange = function(e) {
                    _this.fileName = e.target.value;
                };
            },
            computed: {
                pageLength: function pageLength() {
                    return Math.ceil(this.total / this.currentPageSize);
                }
            },
            watch: {
                currentPageSize: function() {
                    this.getTableData();
                }
            },
            methods: {
                getTableData: function getTableData() {
                    var _this2 = this;

                    var offset = (this.currentPageNum - 1) * this.currentPageSize + 1;
                    ajax.get(GET_LIST_URL + '?number=' + this.currentPageNum + "&size=" + this.currentPageSize).then(function(res) {
                        _this2.total = res.data.page.total;
                        _this2.pageInstance.update({ pageSum: _this2.pageLength, current: _this2.curentPageNum });
                        _this2.tableInstance.update({ order: { startIndex: offset }, dataSource: res.data.protocols || [] });
                    })['catch'](function(err) {
                        simpleDialog.error(i18n.getDataFailed);
                    });
                },
                importEvent: function importEvent() {
                    this.importModal = true;
                    this.fileName = '';
                    document.querySelector('#uploadForm input[type=file]').value = "";
                },
                deleteEvent: function deleteEvent(data) {
                    var self = this;
                    alertDialog.confirmBox({
                        title: i18n.prompt,
                        detail: i18n.deleteContent, //显示的提示信息，可以传入html字符串
                        confirm: i18n.confirm, //确认按钮文本默认确定
                        cancel: i18n.cancel, //取消按钮文本默认不展示
                        confirmFn: function confirmFn() {
                            ajax.del(DELETE_URL + data.name).then(function(json) {
                                if (json.error_code == '00') {
                                    simpleDialog.success(i18n.deleteSuccess);
                                    self.getTableData();
                                } else {
                                    simpleDialog.warning(json.error_msg);
                                }
                            })['catch'](function(err) {
                                smpleDialog.error(i18n.deleteFailed);
                            });
                        }

                    });
                },
                importFile: function importFile() {
                    var self = this;

                    /**
                     * 上传文件
                     */
                    function uploadFile() {
                        var filePath = $('#uploadForm input[type=file]').val();
                        if (!filePath) {
                            return 0;
                        }
                        var suffixStart = filePath.lastIndexOf(".");
                        var suffix = filePath.substring(suffixStart, filePath.length).toUpperCase();
                        if (suffix === ".TAR" || suffix === ".JSON" || suffix === ".LUA") { //允许的文件类型
                            $("#uploadForm ").ajaxSubmit({
                                success: function success(json) {
                                    if (json && json.error_code === "00") {
                                        uploadStatus = 3;
                                    } else {
                                        uploadStatus = 2;
                                    }
                                },
                                error: function error(json) {
                                    uploadStatus = 2;
                                },
                                url: UPLOAD_URL,
                                async: false,
                                data: $('#uploadForm').formSerialize(),
                                type: 'POST',
                                dataType: 'json'
                            });
                            return uploadStatus;
                        }
                        return 1;
                    }

                    var result = uploadFile();
                    switch (result) {
                        case 0:
                            simpleDialog.warning(i18n.checkFile);
                            break;
                        case 1:
                            simpleDialog.warning(i18n.fileError);
                            break;
                        case 2:
                            simpleDialog.error(i18n.importFail);
                            break;
                        case 3:
                            this.importModal = false;
                            simpleDialog.success(i18n.importSuccess);
                            this.getTableData();
                            break;
                    }
                },
                chooseFile: function chooseFile(v) {
                    this.$refs[v].click();
                }
            }
        });
    });