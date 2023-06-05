"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "renderTable.js",
], function ($, simpleDialog, alertDialog, ajax, loading, renderTable) {
  Vue.use(ELEMENT);
  const ITEM_URL = "/api/v2/configs/xbroker/xnorth/";
  const currentNorthConfig =
    window.parent.allConfigJson.list[window.parent.allConfigJson.current];
  let oTable = null;
  let vm = new Vue({
    el: "#north_main",
    data: {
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
        this.getTableData().then(() => {
          fn();
        }).catch((err) => {
          console.log(err);
        })
      }
      function fn() {
        _this.timer = setTimeout(function () {
          if (_this.interfaceList.list[0]?.ID) {
            _this.interfaceList.list.forEach(function (i, index) {
              _this.updateItemStatus(i.ID, index);
            });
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
        return new Promise((resolve,reject) => {
          window.parent
            .getInterface()
            .then((res) => {
              this.interfaceList.list = res;
              this.tableDataSource = res.map((item) => {
                const payloaObj = JSON.parse(item.payload);
                const optionObj = JSON.parse(payloaObj.option);
                return { name: payloaObj.name, id: payloaObj.id, ...optionObj };
              });
              oTable.update({
                order: {
                  startIndex: 1,
                },
                dataSource: vm.tableDataSource,
              });
              if (this.interfaceList.list[0]?.ID) {
                this.interfaceList.list.forEach((i, index) => {
                  this.updateItemStatus(i.ID, index);
                });
              }
              resolve();
            })
            .catch((err) => {
              window.parent.getCatch(err);
              reject(err);
            });
        })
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
          title: "提示",
          detail: "确认要删除该B接口吗？",
          confirm: "确认",
          cancel: "取消",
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
                    currentNorthConfig.schema.properties.protocol
                      .default +
                    "&option=delete";
                  if (deleteProgress) {
                    window.parent.vm.getStatus(progressUrl).then((ok) => {
                      if (ok) {
                        simpleDialog.showBox({
                          boxType: "ok",
                          time: 3000,
                          text: "删除成功",
                        });
                        removeAlertDialog();
                        vm.interfaceList.list.splice(index, 1);
                      }
                    });
                  } else {
                    simpleDialog.showBox({
                      boxType: "ok",
                      time: 3000,
                      text: "删除成功",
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
                  text: "删除失败",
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
