"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "系统名称", dataIndex: "name" },
      { title: "SC采集器IP", dataIndex: "SC_IP" },
      { title: "SC采集器端口", dataIndex: "SC_port" },
      { title: "通信状态", dataIndex: "status" },
      { title: "SUID", dataIndex: "SU_ID" },
      { title: "SU制造商", dataIndex: "manufacturer" },
      { title: "SU型号", dataIndex: "hardwareModel" },
      {
        title: "操作",
        dataIndex: "",
        render: function (text) {
          const str = `<a href="javascript:void(0)" data-index=${curIndex} data-type="view">查看</a>
                             <a href="javascript:void(0)" data-index=${curIndex} data-type="delete">删除</a>`;
          curIndex++;
          return str;
        },
        clickFn: function(text, index, record, ev) {
            if (ev.target.dataset.type === 'delete') {
                window.vm.deleteBInterface(record.id, ev.target.dataset.index);
            } else if (ev.target.dataset.type === 'view') {
              window.vm.viewLinkEdit(record.id, record.name);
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
        dataSource: [],
      });
    }
    updateDetailTable();
    return instance;
  }

  return renderTable;
});
