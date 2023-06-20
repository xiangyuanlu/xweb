"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "本地设备ID", dataIndex: "device_id" },
      { title: "本地测点ID", dataIndex: "spot_id" },
      { title: "本地测点名称", dataIndex: "spot_name" },
      { title: "监控点编码", dataIndex: "point_code" },
      { title: "监控点名称", dataIndex: "point_name" },
      { title: "当前值", dataIndex: "value" },
      { title: "当前状态", dataIndex: "status" },
      { title: "数据时间", dataIndex: "time" },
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
            device_id: "0_375_1",
            spot_id: "0_375_1_4_0",
            spot_name: "输入相电压Ua",
            point_code: "230400040010",
            point_name: "UPS系统输入相电压Ua",
            value: "50",
            status: "正常",
            time: "2015-06-10 11:19:31" 
          },
          {
            device_id: "0_375_1",
            spot_id: "0_375_1_5_0",
            spot_name: "输入相电压Ub",
            point_code: "230400050010",
            point_name: "UPS系统输入相电压Ub",
            value: "50",
            status: "正常",
            time: "2015-06-10 11:19:31" 
          },
        ],
      });
    }
    updateDetailTable();
  }

  return renderTable;
});
