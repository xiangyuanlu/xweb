'use strict';

require(['vue', 'table', 'util', 'ajax_service', 'loading', 'simple_dialog', '../../js/component/panigition/panigition.js', 'i18n!page/upgrade_record/nls/vars'], function (Vue, Table, Util, ajaxService, Loading, simpleDialog, Panigition, i18n) {
    var loadingInstance = new Loading();
    loadingInstance.init({
        template: 'cubeGrid'
    });
    var UPGRADE_HISTORY_URL = '/api/v3/system/version/history';
    var utcToDate = function utcToDate(time) {
        return Util.utcToDate(time);
    };
    var TABLECONFIG = {
        order: { startIndex: 1 },
        columns: [{
            title: i18n.version,
            dataIndex: 'version',
            width: '30%'
        }, {
            title: i18n.releaseTime,
            dataIndex: 'releasetime',
            width: '30%'
        }, {
            title: i18n.upgradeTime,
            dataIndex: 'upgradetime',
            width: '30%'
        }, {
            title: i18n.operator,
            dataIndex: 'operator',
            width: '30%'
        }]
    };

    window.vm = new Vue({
        el: '.container',
        data: {
            i18n: i18n,
            tableInstance: null,
            recordList: [],
            showNoRecord: false,
            showPanigition: true
        },
        watch: {
            'recordList': function recordList(newVal) {
                this.tableInstance.update({
                    order: {
                        startIndex: 1
                    },
                    dataSource: newVal
                });
            }
        },
        computed: {
            tableHeight: function tableHeight() {
                if (this.showNoRecord) {
                    return {};
                } else {
                    return {
                        'height': 'calc(100% - 60px)'
                    };
                }
            }
        },
        methods: {
            toPage: function toPage(pageIndex) {
                var _this = this;

                loadingInstance.init({
                    template: 'cubeGrid'
                });
                var option = {
                    /*"sorts": [{
                        "field": "upgrade_time",
                        "type": "DESC"
                    }],*/
                    "page": {
                        "number": pageIndex + "",
                        "size": "20"
                    }
                };
                ajaxService.postAsync(UPGRADE_HISTORY_URL, option).then(function (json) {
                    if (json && json.data && json.data.total > 0) {
                        _this.recordList = json.data.history;
                    } else {
                        _this.recordList = [];
                    }
                    loadingInstance.stopLoading();
                })['catch'](function (err) {
                    _this.recordList = [];
                    loadingInstance.stopLoading();
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: i18n.queryFailed
                    });
                });
            },
            getRecords: function getRecords() {
                var _this2 = this;

                var option = {
                    /*"sorts": [{
                        "field": "upgrade_time",
                        "type": "DESC"
                    }],*/
                    "page": {
                        "number": "1",
                        "size": "20"
                    }
                };
                ajaxService.postAsync(UPGRADE_HISTORY_URL, option).then(function (json) {
                    if (json && json.data && json.data.total > 0) {
                        _this2.recordList = json.data.history;
                        var sumPage = Math.ceil(json.data.total / 20);
                        new Panigition(_this2.$els.panigition, sumPage, _this2.toPage);
                    } else {
                        _this2.showNoRecord = true;
                        _this2.showPanigition = false;
                    }
                    loadingInstance.stopLoading();
                })['catch'](function (err) {
                    _this2.showNoRecord = false;
                    _this2.showPanigition = false;
                    loadingInstance.stopLoading();
                    simpleDialog.showBox({
                        boxType: 'error',
                        time: 3000,
                        text: i18n.queryFailed
                    });
                });
            }
        },
        ready: function ready() {
            this.tableInstance = new Table(this.$els.table, TABLECONFIG);
            this.getRecords();
        }
    });
});

//# sourceMappingURL=upgrade_record.js.map