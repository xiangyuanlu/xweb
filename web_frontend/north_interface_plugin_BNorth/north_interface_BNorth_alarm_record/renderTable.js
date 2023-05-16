"use strict";

define(["jquery", "table"], function ($, Table) {
  var curIndex = 0;
  const tableOption = {
    order: { startIndex: 1 },
    columns: [
      { title: "GUID", dataIndex: "gu_id" },
      { title: "本地测点ID", dataIndex: "spot_id" },
      { title: "本地测点名称", dataIndex: "spot_name" },
      { title: "告警序号", dataIndex: "order" },
      { title: "监控点编码", dataIndex: "point_code" },
      { title: "监控点名称", dataIndex: "point_name" },
      { title: "告警开始时间", dataIndex: "start_time" },
      { title: "告警结束时间", dataIndex: "end_time" },
      { title: "告警发送时间", dataIndex: "send_time" },
      { title: "告警触发值", dataIndex: "trigger_value" },
      { title: "告警级别", dataIndex: "level" },
      { title: "告警标志", dataIndex: "flag" },
      { title: "告警事件标准文本", dataIndex: "event_standard_text" },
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
            gu_id: "11111",
            spot_id: "0_375_1_4_0",
            spot_name: "线电压Ua",
            order: "0012345678",
            point_code: "210100010010",
            point_name: "高压变配电系统线电压Uab过高",
            start_time: "2015-06-10 11:19:31",
            end_time: "",
            send_time: "",
            trigger_value: "420.1",
            level: "MAJOR",
            flag: "BEGIN",
            event_standard_text: "线电压Uab过高 (420.1V)"
          },
        ],
      });
    }
    updateDetailTable();
  }

  return renderTable;
});
