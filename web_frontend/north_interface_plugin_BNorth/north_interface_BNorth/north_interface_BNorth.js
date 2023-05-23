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
  let GET_LIST_URL = "";
  let oTable = null;
  let vm = new Vue({
    el: "#north_main",
    data: {},
    computed: {
      disabledButtonStyle() {
        return false;
      },
    },
    created() {},
    mounted() {
      oTable = renderTable(this.$refs.table);
      window.oTable = oTable;
      this.getTableData();
    },
    methods: {
      getTableData() {
        window.parent.getInterface().then((res) => {
          oTable.update({
            order: {
              startIndex: 1,
            },
            dataSource: res,
          });
        }).catch(err => {
          window.parent.getCatch(err);
        });
      },
      confirmSave() {},
      addNewBInterface() {
        window.localStorage.setItem('currentTabItem', JSON.stringify(window.parent.allConfigJson))
        window.location.href =
          "../north_interface_BNorth_add/north_interface_BNorth_add.html";
      },
      deleteBInterface() {
        alertDialog.confirmBox({
          title: "提示",
          detail: "确认要删除该B接口吗？",
          confirm: "确认",
          cancel: "取消",
          confirmFn: function confirmFn() {
            return;
          },
        });
      },
      viewLinkEdit() {
        window.location.href = "../north_interface_BNorth_link_edit/link_edit.html?protocol=" + window.parent.allConfigJson.list[window.parent.allConfigJson.current].northName
      }
    },
  });
  window.vm = vm;
});
