require(["jquery", "alert_dialog"], function ($, AlertDialog) {
    Vue.use(ELEMENT);
    window.vm = new Vue({
      el: "#app",
      data: {
        interface: [
          {
            value: "0",
            label: "SEND_ALARM",
          },
          {
            value: "1",
            label: "SUREADY",
          },
        ],
        selectInterface: "1",
        fileSize: [
            {
                value: "10",
                label: "10M"
            },
            {
                value: "20",
                label: "20M"
            },
            {
                value: "50",
                label: "50M"
            },
            {
                value: "100",
                label: "100M"
            }
        ],
        selectFileSize: "10",
        startFlag: true,
      },
      methods: {
        startAndDownload() {
            this.startFlag = !this.startFlag;
        }
      },
      mounted() {},
    });
  });
  