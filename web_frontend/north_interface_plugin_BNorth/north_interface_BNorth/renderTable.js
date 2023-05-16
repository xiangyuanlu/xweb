"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "接口名称", dataIndex: "interface_name" },
      { title: "SC采集器IP", dataIndex: "ip" },
      { title: "SC采集器端口", dataIndex: "port" },
      { title: "通信状态", dataIndex: "status" },
      { title: "SUID", dataIndex: "SU_ID" },
      { title: "FSU制造商", dataIndex: "FSU_manufacturer" },
      { title: "FSU型号", dataIndex: "FSU_mode" },
      {
        title: "操作",
        dataIndex: "",
        render: function (text) {
          const str = `<a href="../north_interface_BNorth_link_edit/link_edit.html" data-index=${curIndex}>查看</a>
                             <a href="javascript:void(0)" data-index=${curIndex} data-type="delete">删除</a>`;
          curIndex++;
          return str;
        },
        clickFn: function(text, index, record, ev) {
            if (ev.target.dataset.type === 'delete') {
                window.vm.deleteBInterface();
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
          {
            ip: "10.10.10.10",
            port: "8080",
            interface_name: "广东电信",
            status: "通信正常",
          },
        ],
      });
    }
    updateDetailTable();
  }

  return renderTable;
});
