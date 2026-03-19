define(["echarts-v4", "underscore"], function (echarts, _) {
  let bodyStyle = getComputedStyle(document.documentElement);

  function getPropertyValue(vars, fallback) {
    const value = bodyStyle.getPropertyValue(vars).trim();
    return value ? value : fallback;
  }
  var spotChart = function (vm) {
    this._vm = vm;
    this._chart = echarts.init(vm.$els.line);
    this._drillStack = [];
    this._option = {};

    this.render = function (data, param) {
      const { time_series } = data;
      if (time_series.length === 0) return;

      const { points } = time_series[0];
      const startTime = new Date(param.start).getTime();
      const endTime = new Date(param.end).getTime();

      const yData = [];
      points.forEach((item) => {
        item[0] = parseInt(item[0]) * 1000;
        yData.push(item);
      });

      if (yData.length === 0) {
        yData.push([startTime, ""]);
        yData.push([endTime, ""]);
        this._option.series[0].symbolSize = 0;
      } else if (yData.length === 1) {
        // 在数组前端插入开始时间
        yData.unshift([startTime, ""]);
        // 在数组末端插入结束时间
        yData.push([endTime, ""]);
        // 设置单点大小
        this._option.series[0].symbolSize = 6;
      } else if (
        (yData.length === 3 && !yData[0][1] && !yData[yData.length - 1][1]) ||
        yData.length == 2
      ) {
        // 如果长度为 3 且首尾为空值，则显示大点，如果长度为 2，则显示大点
        this._option.series[0].symbolSize = 6;
      } else {
        this._option.series[0].symbolSize = 0;
      }

      if (param.timeType == 1) {
        if (yData[0][0] > startTime) {
          yData.unshift([startTime, ""]);
        }
        if (yData[yData.length - 1][0] < endTime) {
          yData.push([endTime, ""]);
        }
      }

      const interval = (endTime - startTime) / 5;
      this._option.series[0].data = yData;
      this._option.xAxis.interval = interval;
      this._option.xAxis.max = this._vm.formatTime(endTime);
      this._option.xAxis.min = this._vm.formatTime(startTime);
      this._chart.clear();

      // y轴刻度最大和最小值
      let max = Number.MIN_SAFE_INTEGER;
      let min = Number.MAX_SAFE_INTEGER;
      let valueCount = 0;
      for (var i = 0; i < yData.length; i++) {
        var item = yData[i];
        const value = +item[1];
        if (Number.isNaN(value) || item[1] === "") continue;

        valueCount++;
        if (value > max) {
          max = value;
        }
        if (value < min) {
          min = value;
        }
      }

      if (valueCount === 0) {
        max = 100;
        min = 0;
      } else {
        max = max > 0 ? max * 1.05 : max * 0.95;
        min = min > 0 ? min * 0.8 : min * 1.55;
        max = Math.ceil(max);
        min = Math.floor(min);
      }

      this._option.yAxis.max = max;
      this._option.yAxis.min = min;
      this._option.dataZoom.forEach((item) => {
        item.start = 0;
        item.end = 100;
      });

      this._chart.setOption(this._option);
      vm.loading.stopLoading();
      this.dispatchAction();
    };
    this.drillClear = () => {
      this._drillStack = [];
    };
    this.drillPop = () => {
      if (this._drillStack.length === 0) return 0;

      let range = this._drillStack.pop();

      if (!range) return 0;
      let { start, end } = range;
      const dataZoom = this._chart.getOption().dataZoom[0];
      while (range && start === dataZoom.start && end === dataZoom.end) {
        range = this._drillStack.pop();
        if (!range) continue;

        start = range.start;
        end = range.end;
      }
      this._option.dataZoom.forEach((item) => {
        item.start = start;
        item.end = end;
      });
      this._chart.clear();
      this._chart.setOption(this._option);
      this.dispatchAction();
      return this._drillStack.length;
    };
    this.destory = function () {
      this.drillClear();
      this._drillStack = null;
      this._chart.dispose();
      this._chart = null;
      this._option = null;
    };
    this.resize = () => {
      this._chart.resize();
    };
    this.setOption = function () {
      const spotName = decodeURI(document.URL.match(/spotName=([^&]+)/)?.[1] || '');
      let unit = document.URL.match(/unit=([^&]+)/)?.[1] || '';

      try {
        unit = decodeURI(unit);
      } catch (error) {
        // unit = unit;
      }
      const themeCookie = document.cookie.match(/THEME=(.+)\b/);
      let theme = "default";
      if (themeCookie) {
        theme = themeCookie[1].split(";")[0];
      }

      const labelColor = getPropertyValue("--XB-Main-Font", "#001833");

      // echart配置
      this._option = {
        color: [
          getPropertyValue("--XB-Chart-Color-1", "#3C7EFF"),
          getPropertyValue("--XB-Chart-Color-2", "#3FD4CF"),
          getPropertyValue("--XB-Chart-Color-3", "#8E51DA"),
          getPropertyValue("--XB-Chart-Color-4", "#E13DD8"),
          getPropertyValue("--XB-Chart-Color-5", "#FF9626"),
          getPropertyValue("--XB-Chart-Color-6", "#FBE94B"),
          getPropertyValue("--XB-Chart-Color-7", "#27C346"),
          getPropertyValue("--XB-Chart-Color-8", "#5AAAFB"),
          getPropertyValue("--XB-Chart-Color-9-Empty", "#D9DDE1"),
        ],
        tooltip: {
          // 坐标轴触发
          trigger: "axis",
          formatter: (params) => {
            if (!params || params.length === 0) return "";

            const param = params[0];
            const paramValue = param.value;
            if (!paramValue) return "";

            if (paramValue.length > 1 && !paramValue[1]) {
              paramValue[1] = paramValue[1] === 0 ? 0 : "";
            }

            return `${this._vm.formatTime(paramValue[0])}<br />
            ${param.seriesName}：${paramValue[1]} `;
          },
          axisPointer: {
            type: "line",
            lineStyle: {
              color: getPropertyValue("--XB-Chart-Hover-Line", "#5A6A7B"),
            },
          },
        },
        toolbox: {
          // 用于添加框选缩放功能
          show: true,
          feature: {
            dataZoom: {
              iconStyle: {
                opacity: 0,
              },
              yAxisIndex: "none",
            },
          },
        },
        dataZoom: [
          {
            //滑块样式固定，可通过height设置滑块大小
            type: "inside",
            xAxisIndex: [0],
            start: 0,
            end: 100,
          },
          {
            start: 0,
            end: 100,
            backgroundColor: getPropertyValue(
              "--XB-Chart-Color-9-Empty",
              "#d9dde1"
            ),
            fillerColor: getPropertyValue("--XB-From-Select", "#007aff"),
            height: 16,
            handleIcon:
              "M10.7,11.9v-1.3H9.3v1.3c-4.9,0.3-8.8,4.4-8.8,9.4c0,5, 3.9,9.1,8.8,9.4v1.3h1.3v-1.3c4.9-0.3,8.8-4.4,8.8-9.4C19.5,16.3,15.6,12.2, 10.7,11.9z M13.3,24.4H6.7V23h6.6V24.4z M13.3,19.6H6.7v-1.4h6.6V19.6z",
            handleSize: "100%",
            handleStyle: {
              color: getPropertyValue("--XB-ICON-Button-1", "#ffffff"),
              shadowBlur: 3,
              shadowColor: "rgba(0, 0, 0, 0.6)",
              shadowOffsetX: 2,
              shadowOffsetY: 2,
            },
            bottom: 38,
            textStyle: {
              color: labelColor,
            },
            showDataShadow: false,
          },
        ],
        grid: {
          left: "4%",
          right: "8%",
          containLabel: true,
          borderColor: getPropertyValue("--XB-Chart-Scale-Line", "#E6E8EB")
        },
        legend: {
          orient: "horizontal",
          bottom: "15px",
          data: [spotName],
          textStyle: {
            color: labelColor,
          },
          selectedMode: false,
          formatter: (name) => {
            return unit != "" && unit != undefined ? `${name}(${unit})` : name;
          },
        },
        xAxis: {
          type: "time",
          boundaryGap: false,
          splitLine: {
            show: false,
          },
          interval: 5000 * 60 * 1000,
          axisLabel: {
            color: getPropertyValue("--XB-Secondary-Font", "#405266"),
            formatter: (value) => {
              return this._vm.formatTime(value, "hh:mm:ss\nyyyy-MM-dd");
            },
          },
          axisLine: {
            lineStyle: {
              color: getPropertyValue("--XB-Chart-Scale-Line", "#E6E8EB"),
            },
          },
          splitNumber: 5,
          min: "dataMin",
          max: "dataMax",
        },
        yAxis: {
          axisTick: { show: false },
          type: "value",
          boundaryGap: [0, "10%"],
          axisLabel: {
            color: getPropertyValue("--XB-Secondary-Font", "#405266"),
          },
          axisLine: {
            lineStyle: {
              color: getPropertyValue("--XB-Chart-Scale-Line", "#E6E8EB"),
            },
          },
          splitLine: {
            lineStyle: {
              color: getPropertyValue("--XB-Chart-Scale-Line", "#E6E8EB"),
            }
          },
          max: "dataMax",
          min: "dataMin",
        },
        series: [
          {
            name: spotName,
            type: "line",
            smooth: true,
            sampling: "lttb",
            data: [],
            symbolSize: 0,
            markPoint: {
              data: [
                {
                  name: "max",
                  type: "max",
                  symbolOffset: [0, 20],
                  itemStyle: {
                    color: "rgba(255,255,255,0)",
                  },
                  label: {
                    color: getPropertyValue("--XB-Select-Font", "#007aff"),
                    formatter: (params) => {
                      let max = params.value;
                      const yData = this._option.series[0].data;
                      for (let i = 0, len = yData.length; i < len; i++) {
                        if (yData[i][2] > params.value) {
                          max = yData[i][2] > max ? yData[i][2] : max;
                        }
                      }
                      let maxValue =
                        params.value === parseInt(params.value)
                          ? params.value
                          : params.value.toFixed(2);
                      return max === params.value ? maxValue : max;
                    },
                  },
                },
                {
                  name: "min",
                  type: "min",
                  symbolOffset: [0, -10],
                  symbolRotate: 180,
                  itemStyle: {
                    color: "rgba(255,255,255,0)",
                  },
                  label: {
                    color: getPropertyValue("--XB-Select-Font", "#007aff"),
                    // position:[0,'10%']
                    formatter: (params) => {
                      let min = params.value;
                      const yData = this._option.series[0].data;
                      for (let i = 0, len = yData.length; i < len; i++) {
                        if (yData[i][2] < params.value) {
                          min = yData[i][2] < min ? yData[i][2] : min;
                        }
                      }
                      let minValue =
                        params.value === parseInt(params.value)
                          ? params.value
                          : params.value.toFixed(2);
                      return min === params.value ? minValue : min;
                    },
                  },
                },
              ],
            },
          },
        ],
      };

      // 主题配置
      switch (theme) {
        case "black":
          this._option.legend.textStyle.color = "#c8cbce";
          break;
        case "black2":
          this._option.legend.textStyle.color = "#c8cbce";
          this._option.color = ["#51b5e6"];
          this._option.series[0].markPoint.data[0].label.color = "#cccccc";
          this._option.series[0].markPoint.data[1].label.color = "#cccccc";
          this._option.dataZoom[1].backgroundColor = "#eaf4f0";
          this._option.dataZoom[1].fillerColor = "#30b578";
          break;
        case "orange":
          this._option.dataZoom[1].backgroundColor = "#eaf4f0";
          this._option.dataZoom[1].fillerColor = "#30b578";
          break;
        default:
          this._option.legend.textStyle.color = labelColor;
          break;
      }
      this._chart.setOption(this._option);
    };
    this.initEvent = () => {
      this._chart.on("dataZoom", (param) => {
        // 曲线钻取
        if (param.batch && param.batch[0]) {
          this.drillStackPush();
        } else {
          _.debounce(() => {
            this.drillStackPush();
          }, 2000)();
        }
      });
    };
    // 缓存当前的，无法拿到上一个。。。
    this.drillStackPush = () => {
      const { start, end } = this._chart.getOption().dataZoom[0];
      if (this._drillStack.length === 0) {
        this._drillStack.push({ start: 0, end: 100 });
      }

      this._drillStack.push({ start, end });
      this._vm.dataZoomCallback(this._drillStack.length);
    };
    this.dispatchAction = () => {
      this._chart.dispatchAction({
        type: "takeGlobalCursor",
        key: "dataZoomSelect",
        dataZoomSelectActive: true, // activate or inactivate
      });
    };
    this.setOption();
    this.initEvent();
  };

  return spotChart;
});
