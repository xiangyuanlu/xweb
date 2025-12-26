"use strict";

define([
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth_instruct_list/nls/vars",
  "jquery",
  "table",
], function (vars, $, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: vars.instructCode, dataIndex: "Code" },
      { title: vars.instructName, dataIndex: "PK_Type" },
      { title: vars.instructDescription, dataIndex: "description" },
      {
        title: vars.operation,
        dataIndex: "",
        render: function (text) {
          const str = `<a href="javascript:void(0)" data-type="edit" data-index=${curIndex}>${vars.edit}</a>`;
          curIndex++;
          return str;
        },
        clickFn: function (text, index, record, ev) {
          if (ev.target.dataset.type === "edit") {
            window.vm.editInstruct(ev.target.dataset.index);
          }
        },
      },
    ],
    noDataText: vars.noDataText,
  };

  function renderTable(oTable) {
    const instance = Table(oTable, tableOption);
    function updateDetailTable() {
      instance.update({
        order: {
          startIndex: 1,
        },
        dataSource: [],
      });
    }
    updateDetailTable();
    return instance;
  }

  return renderTable;
});
