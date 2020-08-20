require(['vue', 'table', 'renderTable.js',  'i18n!page/hardware_config/nls/vars'], function (Vue, Table,  renderTable,  i18n) {
    var vm = new Vue({
        el: '#app',
        data: {
            i18n: i18n
        },
        ready: function ready() {
            this.mounted = true;
            renderTable(this.$els.table, this.$els.table2 , this.$els.table3);
        }
    });
});