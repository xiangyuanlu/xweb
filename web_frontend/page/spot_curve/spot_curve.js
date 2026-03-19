window.XB_STYLE_INJECTED_MONITOR = true;
require([
  "vue",
  "jquery",
  "i18n!page/spot_curve/nls/vars",
  "simple_dialog",
  "ajax_service",
  "loading",
  "./lineChart.js",
], function (
  Vue,
  $,
  i18n,
  SimpleDialog,
  ajaxService,
  loading,
  lineChart
) {
  const resId = /resId=(\w+)/.exec(document.URL)[1];
  const HOUR = 60 * 60 * 1000;
  const A_DAY_TIME = 24 * HOUR;

  /**
   * 判断是否为空对象
   */
  function isEmptyObject(value) {
    if (typeof value !== 'object' || value === null) {
      return false
    }
    return Object.keys(value).length === 0;
  }

  const vm = new Vue({
    el: "#spotCurve",
    data: {
      i18n: i18n,
      param: {},
      chart: null,
      loading: new loading(),
      timer: 0,
      drillStackLength: 0,
      uuid: Date.now(),
    },
    computed: {},
    ready() {
      this.chart = new lineChart(this);
      this.query();

      window.addEventListener("resize", () => {
        this.chart.resize();
      });
    },
    methods: {
      query() {
        this.clearTimer();

        this.uuid = Date.now();
        this.drillStackLength = 0;
        this.chart.drillClear();

        if (!resId) {
          SimpleDialog.warning("测点不存在");
          return;
        }

        this.loading.init({
          target: "#line",
          loadingBackgroundColor: "rgba(255,255,255,0)",
        });

        this.chart.drillClear();

        this.getServerTime();
        this.setLast6hRange();
        this.getHistoryData();
      },
      dataZoomCallback(length) {
        this.clearTimer();
        this.drillStackLength = length;
      },
      back() {
        if (this.drillStackLength === 0) return;

        this.drillStackLength = this.chart.drillPop();
      },
      // 固定最近24小时时间范围，供图表使用
      setLast6hRange() {
        const serverTime = this.getServerTime();
        const startTime = serverTime - 6 * HOUR;
        this.param.start = this.formatTime(startTime);
        this.param.end = this.formatTime(serverTime);
        this.param.timeType = 1;
      },
      // 新接口：固定请求最近24小时数据
      getHistoryData() {
        const uuid = this.uuid;
        const serverTime = this.getServerTime();
        const timeBegin = new Date(serverTime - 6 * HOUR);
        const timeBeginStr = this.formatTime(timeBegin.getTime()).replace(/ /g, "%20");
        const url = `/api/v3/project/device/history_data?action=get_data&time_begin=${timeBeginStr}&time_end=-1&oid=${encodeURIComponent(resId)}`;

        $.ajax({
          url: url,
          type: "GET",
          timeout: 20000,
          success: (json) => {
            if (json.error_code !== "00" || !json.data || !json.data.data) {
              this.loading.stopLoading();
              SimpleDialog.error(
                isEmptyObject(json.data) ? i18n.getHistoryValueEmpty : i18n.getHistoryValueErr
              );
              return;
            }

            const list = json.data.data;
            if (!list || list.length === 0) {
              this.loading.stopLoading();
              SimpleDialog.error(i18n.getHistoryValueEmpty);
              return;
            }

            const values = list[0].values || [];
            const points = values.map((v) => {
              const tsSec = Math.floor(new Date(v.time).getTime() / 1000);
              const val = v.val_snap !== undefined && v.val_snap !== null && v.val_snap !== "" ? parseFloat(v.val_snap) : "";
              return [tsSec, val];
            });

            const chartData = { time_series: [{ points: points }] };
            if (this.uuid === uuid) this.chart.render(chartData, this.param);
          },
          error: (err) => {
            console.error(err);
            SimpleDialog.error(i18n.getHistoryValueErr);
            this.loading.stopLoading();
          },
        });
      },
      // 获取服务器时间
      getServerTime: function () {
        return Date.now();
      },
      formatTime(target, fmt = "yyyy-MM-dd hh:mm:ss") {
        if (!target) return;
        const date = new Date(target);

        var o = {
          "M+": date.getMonth() + 1, //月份
          "d+": date.getDate(), //日
          "h+": date.getHours(), //小时
          "m+": date.getMinutes(), //分
          "s+": date.getSeconds(), //秒
          "q+": Math.floor((date.getMonth() + 3) / 3),
          S: date.getMilliseconds(),
        };
        if (/(y+)/.test(fmt))
          fmt = fmt.replace(
            RegExp.$1,
            (date.getFullYear() + "").substr(4 - RegExp.$1.length)
          );
        for (var k in o)
          if (new RegExp("(" + k + ")").test(fmt))
            fmt = fmt.replace(
              RegExp.$1,
              RegExp.$1.length == 1
                ? o[k]
                : ("00" + o[k]).substr(("" + o[k]).length)
            );
        return fmt;
      },
      clearTimer() {
        if (!this.timer) return;
        clearTimeout(this.timer);
      },
    },
    destory() {
      this.clearTimer();
      this.chart.destory();
    },
  });
});
