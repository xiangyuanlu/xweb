require(["jquery", 'i18n!page/link_communicate_quality_AU/nls/vars', "alert_dialog", "table", "simple_dialog", 'loading'], function (
    $,
    i18n,
    AlertDialog,
    Table,
    simpleDialog,
    loading
) {
    Vue.use(ELEMENT);
    const GET_DEVICE_COMMUNICATION = '/api/v3/project/device/communication?resource='

    
    window.vm = new Vue({
        el: "#app",
        data: {
            i18n: i18n,
            statisticsHeader: [
                {
                    text: i18n.total,
                    key: "sum_count",
                    className: "blue",
                    number: 0,
                    displayImg: true,
                },
                {
                    text: i18n.normal,
                    key: "normal_count",
                    className: "green",
                    number: 0,
                    displayImg: true,
                },
                {
                    text: i18n.noResponse,
                    key: "no_response_count",
                    className: "grey",
                    number: 0,
                    displayImg: true,

                },
                {
                    text: i18n.errorCount,
                    key: "check_error_count",
                    number: 0,
                    displayImg: true,
                    className:'warning',
                },
                {
                    text: i18n.errorLength,
                    key: "not_enough_count",
                    number: 0,
                    displayImg: false,
                    className:'notEnough warning',
                },
                {
                    text: i18n.errorBits,
                    key: "bits_error_count",
                    number: 0,
                    displayImg: false,
                    className:'bitsError warning',
                },
                {
                    text: i18n.other,
                    key: "other_error_count",
                    number: 0,
                    displayImg: false,
                    className:'otherError warning',
                },
            ],
            countTableOption: {
                columns: [
                    { title: i18n.name, dataIndex: "decs", render: function render(text) {  return text || '-'  } },
                    { title: i18n.total, dataIndex: "sum_count", render: function render(text) {  return text || 0  }  },
                    { title: i18n.normal, dataIndex: "normal_count", render: function render(text) {  return text || 0  }   },
                    { title: i18n.noResponse, dataIndex: "no_response_count", render: function render(text) {  return text || 0  }   },
                    { title: i18n.errorCount, dataIndex: "check_error_count", width: "11%", render: function render(text) {  return text || 0  }   },
                    { title: i18n.errorLength, dataIndex: "not_enough_count", width: "16%", render: function render(text) {  return text || 0  }   },
                    { title: i18n.errorBits, dataIndex: "bits_error_count", width: "21%", render: function render(text) {  return text || 0  }   },
                    { title: i18n.other, dataIndex: "other_error_count", width: "14%", render: function render(text) {  return text || 0  }   },
                    { title: i18n.lastTime, dataIndex: "last_collect_time", width: "10%", render: function render(text) {  return text || '--' }   },
                ],
                noDataText: i18n.noDataText,
            },
            timeTableOption: {
                columns: [
                    { title: i18n.name, dataIndex: "decs", render: function render(text) {  return text || '-'  }  },
                    { title: i18n.averageTime, dataIndex: "average_send_interval", render: function render(text) {  return text || 0  }   },
                    { title: i18n.maxTime, dataIndex: "max_send_interval", render: function render(text) {  return text || 0  }   },
                    { title: i18n.minTime, dataIndex: "min_send_interval", render: function render(text) {  return text || 0  }   },
                ],
                noDataText: i18n.noDataText,
            },
            cycleTableOption: {
                columns: [
                    { title: i18n.averagePeriod, dataIndex: "average_collect_interval", render: function render(text) {  return text || 0  }   },
                    { title: i18n.maxPeriod, dataIndex: "max_collect_interval", render: function render(text) {  return text || 0  }   },
                    { title: i18n.minPeriod, dataIndex: "min_collect_interval", render: function render(text) {  return text || 0  }   },
                ],
                noDataText: i18n.noDataText,
            },
            activeNames: ["1", "2","3"],
            loadingInstance: new loading(),
        },
        mounted() {
            this.renderTable();
        },
        methods: {
            renderTable() {
                try {
                    this.addColumnStyle(this.countTableOption.columns);
                    this.addColumnStyle(this.timeTableOption.columns);
                    this.addColumnStyle(this.cycleTableOption.columns);
                    const instance1 = Table(
                        this.$refs.countTable,
                        this.countTableOption
                    );
                    const instance2 = Table(
                        this.$refs.timeTable,
                        this.timeTableOption
                    );
                    const instance3 = Table(
                        this.$refs.cycleTable,
                        this.cycleTableOption
                    );
                    this.getTableData(instance1, instance2, instance3);
                } catch (error) {
                    simpleDialog.error(error);
                }
            },
            getTableData(instance1, instance2, instance3) {
                let _this = this;
                const resourceId = this.getQueryString("resource_id");
                this.loadingInstance.init();
                $.ajax({
                    url: `${GET_DEVICE_COMMUNICATION}${resourceId}`,
                    type: "GET",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res, status, xhr) {
                        try {
                            if(xhr.status === 200 && res?.error_code == '00') {
                                _this.statisticsHeader.forEach((item) => {
                                    item.number = res[item.key] || 0;
                                });
                                const table1 = res.orders_count || [];
                                const table2 = res.orders_interval || [];
                                const table3 = [{
                                    average_collect_interval:res.average_collect_interval,
                                    max_collect_interval:res.max_collect_interval,
                                    min_collect_interval:res.min_collect_interval,
                                }]
                                instance1.update({ dataSource: table1 });
                                instance2.update({ dataSource: table2 });
                                instance3.update({ dataSource: table3 });
                            } else {
                                simpleDialog.error(res?.error_msg || i18n.requestError);
                            }
                            _this.loadingInstance.stopLoading();
                        }
                        catch(err) {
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
            },
            addColumnStyle(col) {
                col.forEach((item) => {
                    item.titleHTML = `<span class="addMargin">${item.title}</span>`;
                });
            },
            // 查询url中的数据接口
            getQueryString: function getQueryString(key) {
                var reValue = "";
                var url = document.URL;
                var ind = url.indexOf("?");

                if (ind > 0) {
                    var tmp = url.substr(ind + 1).split("&");
                    //遍历分解后的键值对
                    for (var i = 0; i < tmp.length; i++) {
                        //分解一个键值对
                        var param = tmp[i].split("=");
                        if ((param[0] == key) && (param[1] != "")) {
                            //找到匹配的的键,且值不为空
                            reValue = param[1];
                            break;
                        }
                    }
                }
                return reValue;
            },
        },
    });
});
