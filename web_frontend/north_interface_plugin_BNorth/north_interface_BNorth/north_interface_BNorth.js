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
  let oTable = null;
  let vm = new Vue({
    el: "#north_main",
    data: {
    },
    computed: {
      disabledButtonStyle() {
        return false;
      },
    },
    methods: {
      confirmSave() {},
      addNewBInterface() {
        window.location.href="../north_interface_BNorth_add/north_interface_BNorth_add.html"
      },
      deleteBInterface() {
        alertDialog.confirmBox({
          title: '提示',
          detail: '确认要删除该B接口吗？',
          confirm: '确认',
          cancel: '取消',
          confirmFn: function confirmFn() {
            return
          }
        })
      }
    },
    created() {},
    mounted() {
      oTable = renderTable(this.$refs.table);
    },
  });
  window.vm = vm;
});
