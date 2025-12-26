require([
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth_link_test/nls/vars",
  "jquery",
  "simple_dialog",
], function (vars, $, simpleDialog) {
  Vue.use(ELEMENT);
  Vue.component("loading", {
    template:
      '<div class="loading" v-show="show" transition="loading">\
                    <div>\
                        <span v-for="i in 8"></span>\
                    </div>\
                </div>',
    props: {
      show: {
        type: Boolean,
        required: true,
      },
    },
  });
  window.vm = new Vue({
    el: "#app",
    data: {
      i18n: vars,
      instructs: [],
      selectInstruct: "",
      curDebugInstruct: "",
      curInstructArgs: {},
      debugInfo: "",
      debugStart: false,
      timer: null,
      isLoading: false,
    },
    computed: {
      showIsLoading() {
        return (
          this.$refs.debugInfoRef?.$refs.textarea.clientHeight +
            this.$refs.debugInfoRef?.$refs.textarea.scrollTop ===
            this.$refs.debugInfoRef?.$refs.textarea.scrollHeight &&
          this.isLoading
        );
      },
    },
    methods: {
      getInstructs() {
        let _this = this;
        $.ajax({
          url:
            "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
            window.parent.urlParams.protocol +
            "&action=debugConfig",
          type: "POST",
          async: true,
          timeout: 3000,
          contentType: "*/*;charset=UTF-8",
          success: function (res) {
            _this.instructs = res.commandList.map((v) => {
              return {
                value: v,
                label: v,
              };
            });
            _this.selectInstruct = res.commandList[0] || "";
            _this.debugInterval = res.debugInterval;
          },
          error: function () {
            simpleDialog.error(vars.getInstructsListFailed);
          },
        });
      },
      async debug() {
        if (!this.debugStart && !this.selectInstruct) {
          return;
        }
        let _this = this;
        let textArea = this.$refs.debugInfoRef.$refs.textarea;
        this.timer && clearTimeout(this.timer);
        this.debugStart = !this.debugStart;
        if (this.debugStart) {
          // 启动调试
          this.curDebugInstruct = this.selectInstruct;
          this.getInstructArgs(_this.curDebugInstruct)
            .then((res) => {
              _this.curInstructArgs = res;
              async function fn() {
                try {
                  let param = {
                    PK_Type: _this.curDebugInstruct,
                    args: _this.curInstructArgs,
                  };
                  _this.isLoading = true;
                  const res = await _this.debugApi(param);
                  _this.isLoading = false;
                  _this.debugInfo += res + "\n\n";
                  requestAnimationFrame(() => {
                    // textArea.scrollTop = textArea.scrollHeight;
                    textArea.scroll({
                      top: textArea.scrollHeight,
                      left: 0,
                      behavior: "smooth",
                    });
                  });
                  _this.timer = setTimeout(function () {
                    fn();
                  }, _this.debugInterval * 1000);
                } catch (error) {
                  _this.isLoading = false;
                  simpleDialog.error(error?.error_msg || vars.debugFailed);
                  _this.debugStart = false;
                }
              }
              _this.curInstructArgs && fn();
            })
            .catch((error) => {
              simpleDialog.error(error?.error_msg || vars.getInstructsParamsFailed);
              this.debugStart = false;
            });
        } else {
          // 停止调试
          this.timer && clearTimeout(this.timer);
        }
      },
      debugApi(data) {
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
              window.parent.urlParams.protocol +
              "&action=debug" +
              "&id=" +
              window.parent.urlParams.id,
            type: "POST",
            async: true,
            timeout: 3000,
            contentType: "application/json",
            data: JSON.stringify(data),
            success: function (res) {
              if (res.error_code === "00") {
                resolve(res.data);
              } else {
                reject(res);
              }
            },
            error: function (err) {
              reject(err);
            },
          });
        });
      },
      getInstructArgs(option) {
        let _this = this;
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
              window.parent.urlParams.protocol +
              "&action=getCommandArgs&option=" +
              option +
              "&id=" +
              window.parent.urlParams.id,
            type: "POST",
            async: true,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function (res) {
              if (res && res.args) {
                resolve(res.args);
              } else {
                reject();
              }
            },
            error: function () {
              simpleDialog.error(vars.getInstructsParamsFailed);
              reject();
            },
          });
        });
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
    mounted() {
      this.getInstructs();
    },
    unmounted() {
      this.timer && clearTimeout(this.timer);
    },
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
