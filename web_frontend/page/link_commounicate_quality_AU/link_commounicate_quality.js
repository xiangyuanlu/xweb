require(["jquery", "alert_dialog", "table", "simple_dialog", 'loading'], function (
    $,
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
            leftHeader: [
                {
                    text: "发包总数",
                    key: "sum_count",
                    className: "blue",
                    number: 0,
                },
                {
                    text: "正常回包数",
                    key: "normal_count",
                    className: "green",
                    number: 0,
                },
                {
                    text: "没有回包数",
                    key: "no_response_count",
                    className: "grey",
                    number: 0,
                },
            ],
            rightHeader: [
                {
                    text: "异常回包数:校验错误数",
                    key: "check_error_count",
                    number: 0,
                    displayImg: true,
                },
                {
                    text: "异常回包数:长度不够（收包超时）",
                    key: "not_enough_count",
                    number: 0,
                    displayImg: false,
                },
                {
                    text: "异常回包数:特征位不符（比如包头/包尾不对）",
                    key: "bits_error_count",
                    number: 0,
                    displayImg: false,
                },
                {
                    text: "其他异常包（解析函数失败）",
                    key: "other_error_count",
                    number: 0,
                    displayImg: false,
                },
            ],
            countTableOption: {
                columns: [
                    { title: "命令名称", dataIndex: "decs" },
                    { title: "发包总数", dataIndex: "sum_count" },
                    { title: "正常回包数", dataIndex: "normal_count" },
                    { title: "没有回包数", dataIndex: "no_response_count" },
                    { title: "异常回包数-校验错误数", dataIndex: "check_error_count", width: "11%" },
                    { title: "异常回包数-长度不够（收包超时）", dataIndex: "not_enough_count", width: "16%" },
                    { title: "异常回包数-特征位不符（比如包头/包尾不对）", dataIndex: "bits_error_count", width: "21%" },
                    { title: "其他异常包（解析函数失败）", dataIndex: "other_error_count", width: "14%" },
                    { title: "最后一次采集时间", dataIndex: "last_collect_time", width: "10%" },
                ],
            },
            timeTableOption: {
                columns: [
                    { title: "命令名称", dataIndex: "decs" },
                    { title: "平均收发包时间", dataIndex: "average_send_interval" },
                    { title: "最大收发包时间", dataIndex: "max_send_interval" },
                    { title: "最小收发包时间", dataIndex: "min_send_interval" },
                ],
            },
            activeNames: ["1", "2"],
            loadingInstance: new loading(),
        },
        mounted() {
            this.renderTable();
        },
        methods: {
            renderTable() {
                try {
                    console.log(this.countTableOption);
                    this.addColumnStyle(this.countTableOption.columns);
                    this.addColumnStyle(this.timeTableOption.columns);
                    const instance1 = Table(
                        this.$refs.countTable,
                        this.countTableOption
                    );
                    const instance2 = Table(
                        this.$refs.timeTable,
                        this.timeTableOption
                    );
                    this.getTableData(instance1, instance2);
                } catch (error) {
                    simpleDialog.error(error);
                }
            },
            getTableData(instance1, instance2) {
                let _this = this;
                const resourceId = this.getQueryString("resource_id");
                this.loadingInstance.init();
                $.ajax({
                    url: `${GET_DEVICE_COMMUNICATION}${resourceId}`,
                    type: "GET",
                    async: true,
                    timeout: 3000,
                    contentType: "*/*;charset=UTF-8",
                    success: function (res) {
                        if(res.error_code == '00') {
                            _this.leftHeader.forEach((item) => {
                                item.number = res[item.key];
                            });
                            _this.rightHeader.forEach((item) => {
                                item.number = res[item.key];
                            });
                            const table1 = res.orders_count;
                            const table2 = res.orders_interval;
                            instance1.update({ dataSource: table1 });
                            instance2.update({ dataSource: table2 });
                        } else {
                            simpleDialog.error(res.error_msg);
                        }
                        _this.loadingInstance.stopLoading();
                    },
                    error: function (err) {
                        instance1.update({ dataSource: [] });
                        instance2.update({ dataSource: [] });
                        simpleDialog.error(err?.error_msg || '请求出错');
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
