
require(['i18n!page/storage_config/nls/vars', 'vue', 'alert_dialog', 'ajax_service', 'validationEngine', 'jquery', 'simple_dialog'], function (i18n, Vue, AlertDialog, ajaxService, validationEngine, $, SimpleDialog) {
    var theme = document.cookie.match(/THEME=(.+)\b/);
    if (theme != null && theme[1].split(';')[0] == "black") {
        theme = theme[1].split(';')[0];
    }
    var data = {
        i18n: i18n,
        storageWay: "",
        combinationStorage: {
            periodCycleStorage: {
                enable: "",
                value: ""
            },
            changeStoragePercent: {
                enable: "",
                value: ""
            },
            changeRangeStorage: {
                enable: ""
            },
            singleSpotRealTimeStorage: {
                enable: "",
                spots: {},
                device: [],
                space: []
            }
        },
        storageTime: {
            fullDoseRealTimeData: "",
            combinationRealTimeData: "",
            putInOrderData: "",
            alarmEvent: "",
            record: ""
        },
        storageCapacityEstimation: "",
        diskTotalSpace: "",
        diskUseSpace: "",
        diskThresholdValue: "",
        diskCapacityAlarm: "",
        dataDelete: "",
        specialClassChangeStoragePercent: "validate[required,custom[integer],min[0]],max[100]",
        specialClassCombination: "validate[required,custom[integer],min[0]],max[100]",
        specialClassputInOrderData: "",
        specialClassFullTime: "disableInput",
        saveDisableSign: true,
        listenEvent: false
    };
    var vm = new Vue({
        el: "body",
        data: data,
        methods: {
            showSpotTree: function showSpotTree() {
                AlertDialog.boardBox({
                    title: i18n.spotChoose,
                    detail: '<iframe src="../spot_choose/spot_choose.html"></iframe>',
                    size: [document.body.offsetWidth * 0.4, document.body.offsetHeight * 0.8],
                    params: this.combinationStorage.singleSpotRealTimeStorage
                });
            },
            getStorageConfig: function getStorageConfig() {
                var _this = this;

                ajaxService.getAsync("/api/v2/project/storage").then(function (json) {
                    json = json.data;
                    _this.storageWay = json.strategy.method;
                    _this.combinationStorage.periodCycleStorage.enable = json.strategy.comb_storage.period.enable;
                    _this.combinationStorage.periodCycleStorage.value = json.strategy.comb_storage.period.minute;
                    _this.combinationStorage.changeStoragePercent.enable = json.strategy.comb_storage.rate_change.enable;
                    _this.combinationStorage.changeStoragePercent.value = json.strategy.comb_storage.rate_change.rate;
                    _this.combinationStorage.changeRangeStorage.enable = json.strategy.comb_storage.value_change.enable;
                    _this.combinationStorage.singleSpotRealTimeStorage.enable = json.strategy.comb_storage.real_spot.enable;
                    _this.combinationStorage.singleSpotRealTimeStorage.spots = json.strategy.comb_storage.real_spot.spots;
                    _this.combinationStorage.singleSpotRealTimeStorage.device = json.strategy.comb_storage.real_spot.device;
                    _this.combinationStorage.singleSpotRealTimeStorage.space = json.strategy.comb_storage.real_spot.space;
                    _this.storageTime.fullDoseRealTimeData = json.storage.expired.real_data;
                    _this.storageTime.combinationRealTimeData = json.storage.expired.comb_data;
                    _this.storageTime.putInOrderData = json.storage.expired.etl_data;
                    _this.storageTime.alarmEvent = json.storage.expired.alarm_event;
                    _this.storageTime.record = json.storage.expired.log;
                    _this.storageCapacityEstimation = json.storage.rate_estimate;
                    _this.diskTotalSpace = json.disk_capacity.total;
                    _this.diskThresholdValue = json.disk_capacity.limited;
                    _this.diskCapacityAlarm = json.disk_capacity.alarm;
                    _this.dataDelete = json.disk_capacity.auto_delete;
                })['catch'](function () {});
            },
            save: function save() {
                var _this2 = this;

                if (!$(".storage-config").validationEngine("validate") || this.saveDisableSign) {
                    return;
                }
                if (this.storageWay == 0) {
                    //组合存储，至少勾选一个复选框
                    var enableArr = [],
                        obj = this.combinationStorage;
                    for (var i in obj) {
                        if (obj.hasOwnProperty(i)) {
                            enableArr.push(obj[i].enable);
                        }
                    }
                    if (enableArr.every(function (i) {
                        return i === false;
                    })) {
                        SimpleDialog.showBox({
                            boxType: 'warn',
                            time: 2000,
                            text: i18n.chooseOneAtLeast
                        });
                        return;
                    }
                }
                var option = {
                    "strategy": {
                        "method": parseInt(this.storageWay),
                        "comb_storage": {
                            "period": {
                                "enable": this.combinationStorage.periodCycleStorage.enable,
                                "minute": parseInt(this.combinationStorage.periodCycleStorage.value)
                            },
                            "rate_change": {
                                "enable": this.combinationStorage.changeStoragePercent.enable,
                                "rate": parseInt(this.combinationStorage.changeStoragePercent.value)
                            },
                            "value_change": { "enable": this.combinationStorage.changeRangeStorage.enable },
                            "real_spot": {
                                "enable": this.combinationStorage.singleSpotRealTimeStorage.enable,
                                "spots": this.combinationStorage.singleSpotRealTimeStorage.spots,
                                "device": this.combinationStorage.singleSpotRealTimeStorage.device,
                                "space": this.combinationStorage.singleSpotRealTimeStorage.space
                            }
                        }
                    },
                    "storage": {
                        "expired": {
                            "real_data": parseInt(this.storageTime.fullDoseRealTimeData),
                            "comb_data": parseInt(this.storageTime.combinationRealTimeData),
                            "etl_data": parseInt(this.storageTime.putInOrderData),
                            "alarm_event": parseInt(this.storageTime.alarmEvent),
                            "log": parseInt(this.storageTime.record)
                        },
                        "rate_estimate": parseInt(this.storageCapacityEstimation)
                    },
                    "disk_capacity": {
                        "total": parseFloat(this.diskTotalSpace),
                        "limited": parseInt(this.diskThresholdValue),
                        "alarm": this.diskCapacityAlarm,
                        "auto_delete": this.dataDelete
                    }
                };
                ajaxService.postAsync('/api/v2/project/storage', option).then(function (json) {
                    SimpleDialog.showBox({
                        boxType: 'ok',
                        time: 2000,
                        text: i18n.saveSuccess
                    });
                    _this2.saveDisableSign = true;
                })['catch'](function () {
                    SimpleDialog.showBox({
                        boxType: 'error',
                        time: 2000,
                        text: i18n.saveFail
                    });
                });
            }
        },
        computed: {
            diskUnuseSpace: function diskUnuseSpace() {
                if (this.storageWay === "") {
                    return "";
                }
                var option = {
                    "strategy": {
                        "method": parseInt(this.storageWay),
                        "comb_storage": {
                            "period": {
                                "enable": this.combinationStorage.periodCycleStorage.enable,
                                "minute": parseInt(this.combinationStorage.periodCycleStorage.value)
                            },
                            "rate_change": {
                                "enable": this.combinationStorage.changeStoragePercent.enable,
                                "rate": parseInt(this.combinationStorage.changeStoragePercent.value)
                            },
                            "value_change": { "enable": this.combinationStorage.changeRangeStorage.enable },
                            "real_spot": {
                                "enable": this.combinationStorage.singleSpotRealTimeStorage.enable,
                                "spots": this.combinationStorage.singleSpotRealTimeStorage.spots,
                                "device": this.combinationStorage.singleSpotRealTimeStorage.device,
                                "space": this.combinationStorage.singleSpotRealTimeStorage.space
                            }
                        }
                    },
                    "storage": {
                        "expired": {
                            "real_data": parseInt(this.storageTime.fullDoseRealTimeData),
                            "comb_data": parseInt(this.storageTime.combinationRealTimeData),
                            "etl_data": parseInt(this.storageTime.putInOrderData),
                            "alarm_event": parseInt(this.storageTime.alarmEvent),
                            "log": parseInt(this.storageTime.record)
                        },
                        "rate_estimate": parseInt(this.storageCapacityEstimation)
                    },
                    "disk_capacity": {
                        "total": parseFloat(this.diskTotalSpace),
                        "limited": parseInt(this.diskThresholdValue),
                        "alarm": this.diskCapacityAlarm,
                        "auto_delete": this.dataDelete
                    }
                };
                if (this.combinationStorage.changeStoragePercent.enable) {
                    this.specialClassChangeStoragePercent = "validate[required,custom[integer],min[0]],max[100]";
                } else {
                    this.specialClassChangeStoragePercent = "disableInput";
                }
                if (this.storageWay == 0) {
                    this.specialClassCombination = "validate[required,custom[integer],min[0]],max[100]";
                } else {
                    this.specialClassCombination = "disableInput";
                }
                ajaxService.postAsync('/api/v2/project/storage/disk_calc', option, 30000).then(function (json) {
                    vm.diskUseSpace = json.data.disk_estimate;
                    if (parseFloat(vm.diskUseSpace) > parseFloat(vm.diskTotalSpace) * parseInt(vm.diskThresholdValue) * 0.01) {
                        $(".useSpace").css("color", "red");
                    } else {
                        //if(theme == "black"){
                        //$(".useSpace").css("color", "#cacaca");
                        //} else {
                        $(".useSpace").css("color", "black");
                        //}
                    }
                })['catch'](function () {});
                return "";
            }
        },
        watch: {
            storageWay: function storageWay(val) {
                if (val == 1 || val == 2) {
                    this.combinationStorage.periodCycleStorage.enable = false;
                    this.combinationStorage.changeStoragePercent.enable = false;
                    this.combinationStorage.changeRangeStorage.enable = false;
                    this.combinationStorage.singleSpotRealTimeStorage.enable = false;
                    this.specialClassChangeStoragePercent = "disableInput";
                    this.specialClassCombination = "disableInput";
                    if (val == 2) {
                        this.specialClassFullTime = "disableInput";
                        this.specialClassputInOrderData = "disableInput";
                    } else {
                        this.specialClassFullTime = "validate[required,custom[integer],min[0]],max[100]";
                        this.specialClassputInOrderData = "";
                    }
                } else {
                    if (this.listenEvent) {
                        this.combinationStorage.periodCycleStorage.enable = true;
                    }
                    this.specialClassFullTime = "disableInput";
                    this.specialClassputInOrderData = "";
                }
                if (this.listenEvent) {
                    this.saveDisableSign = false;
                    $("#saveBtn").attr("disabled", false);
                }
                this.listenEvent = true;
            }
        },
        ready: function ready() {
            this.getStorageConfig();
            document.onkeyup = function (event) {
                var e = event || window.event || arguments.callee.caller.arguments[0];
                vm.saveDisableSign = false;
                $("#saveBtn").attr("disabled", false);
            };
            document.onmouseup = function () {
                var e = event || window.event || arguments.callee.caller.arguments[0];
                if (e.target.className == "c-checkbox__label" || e.target.nodeName == 'SELECT') {
                    vm.saveDisableSign = false;
                    $("#saveBtn").attr("disabled", false);
                }
            };
        }
    });

    window.dialogCallback = function (callbackCode) {
        if (callbackCode) {
            $.extend(vm.combinationStorage.singleSpotRealTimeStorage, callbackCode);
            vm.saveDisableSign = false;
            $("#saveBtn").attr("disabled", false);
        }
        removeAlertDialog();
    };
});

//# sourceMappingURL=storage_config.js.map