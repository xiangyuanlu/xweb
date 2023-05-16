"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "指令序号", dataIndex: "order" },
      { title: "指令名称", dataIndex: "name" },
      { title: "指令说明", dataIndex: "info" },
      {
        title: "操作",
        dataIndex: "",
        render: function (text) {
          const str = `<a href="javascript:void(0)" data-type="edit" data-index=${curIndex}">编辑</a>`;
          curIndex++;
          return str;
        },
        clickFn: function(text, index, record, ev) {
            if (ev.target.dataset.type === 'edit') {
                window.vm.editInstruct();
            }
        }
      },
    ],
  };

  function renderTable(oTable) {
    const instance = Table(oTable, tableOption);
    function updateDetailTable() {
      instance.update({
        order: {
          startIndex: 1,
        },
        dataSource: [
          { order: "01", name: "SUREADY", info: "验证自身是否已在SC注册" },
          { order: "02", name: "SEND_ALARM", info: "主动向SC发送告警" },
        ],
      });
    }
    updateDetailTable();
  }

  return renderTable;
});
