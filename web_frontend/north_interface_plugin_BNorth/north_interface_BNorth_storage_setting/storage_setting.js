require(["jquery", "alert_dialog"], function ($, AlertDialog) {
    Vue.use(ELEMENT);
    window.vm = new Vue({
      el: "#app",
      data: {
        dataStorage: [
          {
            value: "7",
            label: "7天",
          },
          {
            value: "30",
            label: "30天",
          },
        ],
        selectDataStorage: "7",
        alarmStorage: [
            {
                value: "7",
                label: "7天"
            },
            {
                value: "30",
                label: "30天"
            },
        ],
        selectAlarmStorage: "7",
        storageConfig: [
            {
                id: 0,
                content: `触发条件：当0_143：山特蓄电池总电压低于51V时，开始进入记录准备。\n记录频率：当0_143：山特蓄电池电压每变化大小0.02V时，记录电压电流。\n额外存储条件：当0_143：山特蓄电池电压大于53V时，每60s记录一次电压电流。\n结束条件：记录时间超过10小时且满足以下所有特定条件：\n当0_143：山特蓄电池组总电压大于53V\n当0_143：山特蓄电池组充电电流大于10A`
            },
        ]
      },
      methods: {
          delConfig(index) {
              this.storageConfig.splice(index, 1);
          }
      },
      mounted() {},
    });
  });
  