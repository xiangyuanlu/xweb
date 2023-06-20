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
    methods: {
    },
    created() {},
    mounted() {
      oTable = renderTable(this.$refs.table);
    },
  });
  window.vm = vm;
});
