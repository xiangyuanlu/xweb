require([
  "jquery",
  "i18n!page/static_route/nls/vars",
  "vue2",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "validationEngine",
], function (
  $,
  i18n,
  Vue,
  simpleDialog,
  alertDialog,
  ajaxService,
  loading,
  validation
) {
  var ROUTE_URL = "/api/v2/system/network_route";
  var ROUTE_URL_DEL = "/api/v2/system/network_route_del";
  var NETWORK_URL = "/api/v2/system/network_addr";

  window.vm = new Vue({
    el: "#app",
    data() {
      return {
        i18n: i18n,
        btnDisabled: true,
        loadingInstance: new loading(),
        defaultEmptyStatus: true,
        routes: [
          {
            target: "",
            netmask: "",
            via: "",
            interface: "",
          },
        ],
        lans: [
          {
            label: i18n.notSpecified,
            value: "",
          },
        ],
      };
    },
    computed: {},
    mounted() {
      this.initValidation();
      this.init();
    },
    methods: {
      /* 初始化校验*/
      initValidation() {
        $.validationEngineLanguage.allRules["ip"] = {
          regex: /^((25[0-5]|2[0-4]\d|((1\d{2})|([1-9]?\d)))\.){3}(25[0-5]|2[0-4]\d|((1\d{2})|([1-9]?\d)))$/,
          alertText: i18n.validateIp,
        };
        $.validationEngineLanguage.allRules["notZeroIp"] = {
          regex: /^(?!0\.0\.0\.0$)(\d+\.)+\d+$/,
          alertText: i18n.validateNoZeroIp,
        };
        $.validationEngineLanguage.allRules["mask"] = {
          regex: /^(254|252|248|240|224|192|128|0)\.0\.0\.0|255\.(254|252|248|240|224|192|128|0)\.0\.0|255\.255\.(254|252|248|240|224|192|128|0)\.0|255\.255\.255\.(254|252|248|240|224|192|128|0)$/,
          alertText: i18n.validateMask,
        };
        $.validationEngineLanguage.allRules["viaOrInterface"] = {
          func: function func(field, rules, i, options) {
            const value = field.val();
            let result = true;
            rules.push("required");
            if (!/^[\S]+$/.test(value)) {
              result = false;
              if (field.attr("data-interface") !== undefined) {
                /^[\S]+$/.test(field.attr("data-interface")) && (result = true);
              } else if (field.attr("data-via") !== undefined) {
                /^[\S]+$/.test(field.attr("data-via")) && (result = true);
              }
            }
            if (result) {
              rules.pop("required");
            }
            return result;
          },
          alertText: i18n.validateViaOrInterface,
        };

        $(".row-container").validationEngine({
          validationEventTrigger: "keyup blur change",
          scroll: true,
          focusFirstField: false,
          autoPositionUpdate: true,
          promptPosition: "centerRight",
          validateNonVisibleFields: true,
        });
      },
      save() {
        if (!this.defaultEmptyStatus) {
            if (!$(".row-container").validationEngine("validate")) {
              return;
            }
        }
        this.loadingInstance.init();
        let params = {
          routes: this.routes,
        };
        ajaxService
          .post(ROUTE_URL, params)
          .then((json) => {
            this.loadingInstance.stopLoading();
            if (json.error_code == "00") {
              this.btnDisabled = true;
              simpleDialog.success(this.i18n.saveSuccess);
              this.getRoutes();
            } else {
              simpleDialog.warning(
                json.failed_list.err_msg || this.i18n.saveFail
              );
            }
          })
          .catch((err) => {
            this.loadingInstance.stopLoading();
            let detailText = "";
            try {
              JSON.parse(err.responseText).failed_list.forEach((item) => {
                detailText += `<li><span>${item.target}</span><span>${item.err_msg}</span></li>`;
              });
            } catch (error) {
              detailText = this.i18n.saveFail;
            }
            alertDialog.confirmBox({
              title: this.i18n.errorTitle, //配置title内容，默认值为：确认框
              detail: `<ul class="detail-err-ul">${detailText}</ul>`, //显示的提示信息，可以传入html字符串
              contentStyle: {
                display: "flex",
                flexDirection: "column",
                justifyContent: "center",
                alignItems: "center",
                overflow: "auto",
              },
              confirm: this.i18n.confirm, //确认按钮文本默认确定
              size: [600, 250],
              confirmFn: function confirmFn() {},
            });
          });
      },
      async init() {
        let _this = this;
        $(".row-container").on("input", "input", function () {
          _this.dataChange();
        });
        $(".row-container").on("change", "select", function () {
          _this.dataChange();
        });
        try {
          await this.getLans();
          this.getRoutes();
        } catch (error) {}
      },
      dataChange() {
        this.btnDisabled = false;
        this.defaultEmptyStatus = false;
      },
      getRoutes() {
        ajaxService
          .get(ROUTE_URL)
          .then((json) => {
            if (json.error_code == "00") {
              if (json.routes.length) {
                this.defaultEmptyStatus = false;
                this.routes = json.routes;
              }
            } else {
              simpleDialog.warning(json.error_msg);
            }
          })
          .catch((err) => {
            simpleDialog.error(this.i18n.getFail);
          });
      },
      getLans() {
        return new Promise((resolve, reject) => {
          ajaxService
            .get(NETWORK_URL)
            .then((json) => {
              if (json.error_code == "00") {
                json.data.interfaces.forEach((item) => {
                  this.lans.push({
                    label: item.hardname,
                    value: item.interface_id,
                  });
                });
              } else {
                simpleDialog.warning(json.error_msg);
              }
              resolve();
            })
            .catch((err) => {
              simpleDialog.error(this.i18n.getFail);
              reject();
            });
        });
      },
      addRoute() {
        let rowContainer = this.$refs.rowContainer;
        this.routes.push({
          target: "",
          netmask: "",
          via: "",
          interface: "",
        });
        this.$nextTick(() => {
          if (rowContainer.scrollHeight > rowContainer.clientHeight) {
            rowContainer.scroll({
              top: rowContainer.scrollHeight,
              left: 0,
              behavior: "smooth",
            });
            $("#app > .row").css("paddingRight", "12px");
          }
        });
      },
      delRoute(i) {
        this.dataChange();
        this.routes.splice(i, 1);
        if (this.routes.length === 0) {
          this.routes.push({
            target: "",
            netmask: "",
            via: "",
            interface: "",
          });
          this.defaultEmptyStatus = true;
        }
      },
    },
  });
});
