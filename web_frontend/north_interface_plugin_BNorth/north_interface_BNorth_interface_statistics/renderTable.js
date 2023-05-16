"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "方法名称", dataIndex: "func_name" },
      { title: "调用方法", dataIndex: "func_call" },
      { title: "调用次数", dataIndex: "calls_number" },
      { title: "调用成功率", dataIndex: "call_success_rate" },
      { title: "最大耗时", dataIndex: "maxtime_consumption" },
      { title: "最小耗时", dataIndex: "mintime_consumption" },
      { title: "平均耗时", dataIndex: "avgtime_consumption" },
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
            func_name: "FSU验证自身是否注册",
            func_call: "SUREADY",
            calls_number: "60",
            call_success_rate: "100%",
            maxtime_consumption: "500ms",
            mintime_consumption: "20ms",
            avgtime_consumption: "100ms"
          },
          {
            func_name: "FSU上报告警",
            func_call: "SEND_ALARM",
            calls_number: "60",
            call_success_rate: "100%",
            maxtime_consumption: "500ms",
            mintime_consumption: "20ms",
            avgtime_consumption: "100ms"
          },
        ],
      });
    }
    updateDetailTable();
  }

  return renderTable;
});
