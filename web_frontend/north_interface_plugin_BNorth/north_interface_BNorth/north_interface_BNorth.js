"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "renderTable.js",
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth/nls/vars"
], function ($, simpleDialog, alertDialog, ajax, loading, renderTable, vars) {
  Vue.use(ELEMENT);
  const ITEM_URL = "/api/v2/configs/xbroker/xnorth/";
  const currentNorthConfig =
    window.parent.allConfigJson.list[window.parent.allConfigJson.current];
  let oTable = null;
  let vm = new Vue({
    el: "#north_main",
    data: {
      i18n: vars,
      loadingInstance: new loading(),
      interfaceList: {
        current: 0,
        list: [],
      },
      tableDataSource: [],
      timer: null,
    },
    computed: {
      disabledButtonStyle() {
        return false;
      },
    },
    created() {},
    async mounted() {
      oTable = await renderTable(this.$refs.table);
      window.oTable = oTable;
      let _this = this;
      if (oTable) {
        this.getTableData().done(() => {
          fn();
        });
      }
      function fn() {
        _this.timer = setTimeout(function () {
          if (_this.tableDataSource.length) {
            _this.getTableData();
          }
          fn();
        }, 5 * 60000);
      }
    },
    unmounted() {
      this.timer && clearTimeout(this.timer);
    },
    methods: {
      getTableData() {
        let _this = this;
        return $.ajax({
          url:
            "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
            window.parent.allConfigJson.list[
              window.parent.allConfigJson.current
            ].schema.properties.protocol.default +
            "&action=clientList",
          type: "POST",
          async: true,
          timeout: 3000,
          contentType: "*/*;charset=UTF-8",
          success: function (res) {
            if (res.error_code === "00") {
              _this.tableDataSource = res.clientList.map((v) => {
                return {
                  id: v.id,
                  ...v.option,
                };
              });
              oTable.update({
                dataSource: _this.tableDataSource,
              });
            } else {
              simpleDialog.error(res.error_msg);
            }
          },
          error: function (err) {
            simpleDialog.error(err?.error_msg || vars.requestError);
          },
        });
      },
      confirmSave() {},
      addNewBInterface() {
        window.localStorage.setItem(
          "currentTabItem",
          JSON.stringify(window.parent.allConfigJson)
        );
        window.location.href =
          "../north_interface_BNorth_add/north_interface_BNorth_add.html";
      },
      deleteBInterface(id, index) {
        alertDialog.confirmBox({
          title: vars.tip,
          detail: vars.confirmText,
          confirm: vars.confirm,
          cancel: vars.cancel,
          confirmFn: function confirmFn() {
            const deleteProgress = currentNorthConfig?.progressAction?.includes(
              "delete"
            );
            if (!deleteProgress) {
              vm.loadingInstance.init();
            }
            $.ajax({
              url: ITEM_URL + encodeURIComponent(id),
              type: "DELETE",
              contentType: "*/*;charset=UTF-8",
              async: true,
              processData: false,
              success: function success(data) {
                if (data && data.error_code == "00") {
                  const progressUrl =
                    currentNorthConfig.progressURI +
                    "?protocol=" +
                    currentNorthConfig.schema.properties.protocol.default +
                    "&option=delete";
                  if (deleteProgress) {
                    window.parent.vm.getStatus(progressUrl).then((ok) => {
                      if (ok) {
                        simpleDialog.showBox({
                          boxType: "ok",
                          time: 3000,
                          text: vars.deleteSuccess,
                        });
                        removeAlertDialog();
                        vm.interfaceList.list.splice(index, 1);
                      }
                    });
                  } else {
                    simpleDialog.showBox({
                      boxType: "ok",
                      time: 3000,
                      text: vars.deleteSuccess,
                    });
                    removeAlertDialog();
                    vm.interfaceList.list.splice(index, 1);
                  }
                }
                vm.loadingInstance.stopLoading();
                Promise.resolve(vm.getTableData());
              },
              error: function error(error) {
                vm.loadingInstance.stopLoading();
                simpleDialog.showBox({
                  boxType: "error",
                  time: 2000,
                  text: vars.deleteFailed,
                });
              },
            });
          },
        });
      },
      viewLinkEdit(id, name) {
        window.location.href =
          "../north_interface_BNorth_link_edit/link_edit.html?protocol=" +
          currentNorthConfig.schema.properties.protocol.default +
          "&id=" +
          id +
          "&name=" +
          name;
      },
      updateItemStatus(id, index) {
        var _this = this;
        ajax
          .get(ITEM_URL + id + ":check")
          .then(function (json) {
            if (json.error_code == "00") {
              if (json.status) {
                var item = JSON.parse(
                  JSON.stringify(_this.tableDataSource[index])
                );
                item.status = json.status;
                _this.$set(_this.tableDataSource, index, item);
                oTable.update({
                  order: {
                    startIndex: 1,
                  },
                  dataSource: _this.tableDataSource,
                });
              }
            }
          })
          .catch(function (err) {});
      },
    },
  });
  window.vm = vm;
});
