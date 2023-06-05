"use strict";

define(["jquery", "table", "simple_dialog"], function ($, Table, simpleDialog) {
  let curIndex = 0;
  let tableOption = {
    order: { startIndex: 1 },
    columns: [
      // { title: "接口名称", dataIndex: "name" },
      // { title: "SC采集器IP", dataIndex: "SC_IP" },
      // { title: "SC采集器端口", dataIndex: "SC_port" },
      // { title: "通信状态", dataIndex: "status" },
      // { title: "SUID", dataIndex: "SU_ID" },
      // { title: "SU制造商", dataIndex: "manufacturer" },
      // { title: "SU型号", dataIndex: "hardwareModel" },
      {
        title: "操作",
        dataIndex: "",
        render: function (text) {
          const str = `<a href="javascript:void(0)" data-index=${curIndex} data-type="view">查看</a>
                             <a href="javascript:void(0)" data-index=${curIndex} data-type="delete">删除</a>`;
          curIndex++;
          return str;
        },
        clickFn: function (text, index, record, ev) {
          if (ev.target.dataset.type === "delete") {
            window.vm.deleteBInterface(record.id, ev.target.dataset.index);
          } else if (ev.target.dataset.type === "view") {
            window.vm.viewLinkEdit(record.id, record.name);
          }
        },
      },
    ],
  };
  /**
   * 获取表格列
   */
  function getTableColumns() {
    return new Promise((resolve, reject) => {
      $.ajax({
        url:
          "/api/v2/configs/xbroker/xnorth/advanced?protocol=" + 
          window.parent.allConfigJson.list[window.parent.allConfigJson.current]
            .schema.properties.protocol.default +
          "&action=columnSchema",
        type: "POST",
        async: true,
        timeout: 3000,
        contentType: "*/*;charset=UTF-8",
        success: function (res) {
          if (res?.error_code === "00") {
            resolve(res.data.concat(tableOption.columns));
          } else {
            reject(res?.error_msg || "请求失败");
          }
        },
        error: function (err) {
          reject(err?.error_msg || "请求失败");
        },
      });
    });
  }
  /**
   * 渲染表格
   * @param {*} oTable 表格dom节点
   * @returns 表格实例
   */
  async function renderTable(oTable) {
      try {
        const tableColumns = await getTableColumns();
        if (tableColumns.length < 2) {
          return;
        }
        tableOption.columns = tableColumns;
        const instance = Table(oTable, tableOption);
        return instance;
      } catch (error) {
        simpleDialog.error(error);
      }
  }

  return renderTable;
});
