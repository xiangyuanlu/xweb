"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "指令代号", dataIndex: "Code" },
      { title: "指令名称", dataIndex: "PK_Type" },
      { title: "指令说明", dataIndex: "description" },
      {
        title: "操作",
        dataIndex: "",
        render: function (text) {
          const str = `<a href="javascript:void(0)" data-type="edit" data-index=${curIndex}>编辑</a>`;
          curIndex++;
          return str;
        },
        clickFn: function(text, index, record, ev) {
            if (ev.target.dataset.type === 'edit') {
                window.vm.editInstruct(ev.target.dataset.index);
            }
        }
      },
    ],
    noDataText: "暂无数据"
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
