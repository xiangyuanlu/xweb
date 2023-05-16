require(["jquery", "alert_dialog"], function ($, AlertDialog) {
  Vue.use(ELEMENT);
  window.vm = new Vue({
    el: "#app",
    data: {
      instructs: [
        {
          value: "0",
          label: "SEND_ALARM",
        },
        {
          value: "1",
          label: "SUREADY",
        },
      ],
      selectInstruct: "1",
      debugInfo: `调试命令：suready\n发送：14:41:15.687 snd: 01 03 00 00 00 04 44 09\n接收：\n<?xml version=“1.0” encoding=“UTF-8”?>\n<Response>\n<PK_Type>\n\t\t<Name>SUREADY_ACK</Name>\n\t\t<Code>104</Code>\n\t</PK_Type>\n\t<Info>\n\t\t<SUID>00-EF-10-A0-22-98</SUID>\n\t\t<Result>SUCCESS</Result>\n<FailureCode></FailureCode>\n\t\t<FailureCause></FailureCause>\n\t</Info>\n</Response>\n异常信息：无`,
      debugStart: false,
      timer: null,
    },
    methods: {
      debug() {
        let _this = this;
        let textArea = this.$refs.debugInfoRef.$refs.textarea;
        this.timer && clearTimeout(this.timer);
        this.debugStart = !this.debugStart;
        if (this.debugStart) {
          this.debugInfo = this.debugInfo + "\n调试中......";
          fn();
        } else {
          this.debugInfo = this.debugInfo + "\n停止调试";
          requestAnimationFrame(() => {
            textArea.scrollTop = textArea.scrollHeight;
          });
        }
        function fn() {
          _this.timer = setTimeout(() => {
            const rLength = Math.floor(Math.random()*10 + 40);
            const rTagLength = Math.floor(Math.random()*3 + 2);
            const rTag = `debug-${generateRandomString(rTagLength)}`;
            _this.debugInfo = `${
              _this.debugInfo
            }\n\t<${rTag}>${generateRandomString(rLength)}</${rTag}>`;
            requestAnimationFrame(() => {
              textArea.scrollTop = textArea.scrollHeight;
            });
            fn();
          }, 1000);
        }
      },
      exportDebugInfo() {
        const blob = new Blob([this.debugInfo], { type: "text/plain" });
        const blobUrl = window.URL.createObjectURL(blob);
        const a = document.createElement("a");
        a.href = blobUrl;
        a.style.display = "none";
        a.download = "调试信息.txt";
        document.body.appendChild(a);
        a.click();
        a.remove();
        window.URL.revokeObjectURL(blobUrl);
      },
      clearDebugInfo() {
        this.debugInfo = "";
      },
      watchOverflowDom(dom) {
        const config = {
          attributes: true,
          childList: true,
          subtree: true,
        };
        const observer = new MutationObserver(() => {
          dom.scrollTop = dom.scrollHeight;
        });
        observer.observe(dom, config);
      },
    },
    mounted() {},
  });
  function generateRandomString(length) {
    const characters =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-=/_?:";
    const randomStringArr = [];
    for (let i = 0; i < length; i++) {
      const randomIndex = Math.floor(Math.random() * characters.length);
      randomStringArr.push(characters.charAt(randomIndex));
    }
    return randomStringArr.join("");
  }
});
