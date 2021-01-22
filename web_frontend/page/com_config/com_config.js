/**
 * Created by zhangliang on 2016/6/22.
 */

require(['vue', 'table', 'renderTable.js', 'i18n!page/com_config/nls/vars'], function (Vue, Table,  renderTable,  i18n) {
    var oTable = null;
    var vm = new Vue({
        el: '#app',
        data: {
            i18n: i18n
        },
        ready: function ready() {
            this.mounted = true;
            oTable = renderTable(this.$els.table);
        }
    });
});