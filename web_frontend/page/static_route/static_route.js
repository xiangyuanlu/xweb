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
  var fieldTimers = [];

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
      // 源码的fadeOut会导致暂时修改display导致点击校验框让其消失后一小段时间校验框出不来
      $(document).off("click", ".formError");
      $(document).on("click", ".formError", function () {
        $(this).fadeTo(150, 0, function () {
          $(this).closest(".formErrorOuter").remove();
          $(this).css("pointerEvents", "none");
        });
      });
    },
    methods: {
      /* 初始化校验*/
      initValidation() {
        $.validationEngineLanguage.allRules["ip"] = {
          regex: /^((25[0-5]|2[0-4]\d|((1\d{2})|([1-9]?\d)))\.){3}(25[0-5]|2[0-4]\d|((1\d{2})|([1-9]?\d)))$/,
          alertText: i18n.validateIp,
        };
        $.validationEngineLanguage.allRules["notZeroIp"] = {
          func: function (field, rules, i, options) {
            return field.val() !== "0.0.0.0";
          },
          alertText: i18n.validateNoZeroIp,
        };
        $.validationEngineLanguage.allRules["mask"] = {
          regex: /^(254|252|248|240|224|192|128|0)\.0\.0\.0|255\.(254|252|248|240|224|192|128|0)\.0\.0|255\.255\.(254|252|248|240|224|192|128|0)\.0|255\.255\.255\.(254|252|248|240|224|192|128|0)$/,
          alertText: i18n.validateMask,
        };

        $(".row-container").validationEngine({
          validationEventTrigger: "keyup blur change",
          scroll: true,
          focusFirstField: false,
          promptPosition: "centerRight",
          validateNonVisibleFields: true,
          onFieldFailure: function (field) {
            $("." + field.attr("id") + "formError").css(
              "pointerEvents",
              "auto"
            );
            const curTimerIndex = fieldTimers.findIndex(
              (v) => v.id === field.attr("id")
            );
            if (curTimerIndex > -1) {
              clearTimeout(fieldTimers[curTimerIndex].timer);
              fieldTimers.splice(curTimerIndex, 1);
            }
            const fieldTimer = setTimeout(() => {
              $("." + field.attr("id") + "formError").fadeTo(
                300,
                0,
                function () {
                  $(this).css("pointerEvents", "none");
                  $(this).closest(".formErrorOuter").remove();
                }
              );
            }, 5000);
            fieldTimers.push({ id: field.attr("id"), timer: fieldTimer });
          },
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
        if (!$(".row-container").validationEngine("validate")) {
          return;
        }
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
function validateMaskIp(field, rules, i, option) {
  if (field.val() === "1") {
    return "xxx";
  }
}
