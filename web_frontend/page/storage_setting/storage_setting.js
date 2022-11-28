'use strict';

require(['jquery', 'i18n!page/storage_setting/nls/vars', 'vue2', 'simple_dialog', 'alert_dialog', 'ajax_service'], function ($, i18n, Vue, simpleDialog, alertDialog, ajaxService) {
    var SETTING_SET = "/api/v2/storage/xtsdb/set";
    var SETTING_GET = "/api/v2/storage/xtsdb/get";

    var vm = new Vue({
        el: '#app',
        data: function data() {
            return {
                i18n: i18n,
                storageWith: 0,
                storageWithArr: [{ label: i18n.y, value: 1 }, { label: i18n.n, value: 0 }],
                period: "1",
                storage_cycle: ['1', '5', '10', '15'],
                storage_time: ['1', '2', '3', '4', '5', '6', '7', '8', '9', '10', '11', '12'],
                time_select: '1',
                tf_volume: '',
                use_volume: '',
                max_event: '10000',
                max_event_arr: ['1000','2000','3000','5000','8000','10000']
            };
        },
        mounted: function mounted() {
            this.init();
        },
        methods: {
            save: function save() {
                var _this = this;

                var params = {
                    storage_switch: Number(this.storageWith),
                    period: Number(this.period),
                    storage_time: Number(this.time_select),
                    max_event: Number(this.max_event)
                };
                ajaxService.post(SETTING_SET, params).then(function (json) {
                    if (json.error_code == "00") {
                        simpleDialog.success(_this.i18n.saveSuccess);
                        _this.init();
                    } else {
                        simpleDialog.warning(json.error_msg);
                        _this.storageWith = 0;
                    }
                })['catch'](function (err) {
                    simpleDialog.error(_this.i18n.saveFail);
                });
            },
            init: function init() {
                var _this2 = this;

                ajaxService.get(SETTING_GET).then(function (json) {
                    if (json.error_code == "00") {
                        _this2.storageWith = Number(json.data.storage_switch);
                        _this2.period = json.data.period;
                        _this2.time_select = json.data.storage_time;
                        _this2.tf_volume = json.data.tf_volume === 0 ? json.data.tf_volume : Number(json.data.tf_volume).toFixed(2);
                        _this2.use_volume = json.data.use_volume === 0 ? json.data.use_volume : Number(json.data.use_volume).toFixed(2);
                        _this2.max_event = json.data.max_event;
                    } else {
                        simpleDialog.warning(json.error_msg);
                    }
                })['catch'](function (err) {
                    simpleDialog.error(_this2.i18n.getFail);
                });
            },
            changeTime: function changeTime() {
                console.log(this.time_select);
            }
        }
    });
});

//# sourceMappingURL=storage_setting.js.map