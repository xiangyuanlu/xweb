"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "renderTable.js",
  "../schema_components/index.js",
], function (
  $,
  simpleDialog,
  alertDialog,
  ajax,
  loading,
  renderTable,
  schemaComponents
) {
  Vue.use(ELEMENT);
  let oTable = null;
  let vm = new Vue({
    el: "#app",
    data: {
      keywords: "",
      showDialog: false,
      currentFormData: {},
      instructArr: [],
      editIndex: 0,
      // schemaArr: {
      //   properties: {
      //     su_order: {
      //       title: "su告警序号",
      //       type: "string",
      //       default: "",
      //     },
      //     su_id: {
      //       title: "SUID",
      //       type: "string",
      //       default: "",
      //     },
      //     device_id: {
      //       title: "设备编码",
      //       type: "string",
      //       default: "",
      //     },
      //     monitor_point_id: {
      //       title: "监控点ID",
      //       type: "string",
      //       default: "",
      //     },
      //     alarm_start_time: {
      //       title: "告警开始时间",
      //       type: "string",
      //       default: "",
      //       "ui:widget": "DateTimePickerWidget",
      //       "ui:options": {
      //         style: {
      //           width: "100%",
      //         },
      //       },
      //     },
      //     alarm_end_time: {
      //       title: "告警结束时间",
      //       type: "string",
      //       default: "",
      //       "ui:widget": "DateTimePickerWidget",
      //       "ui:options": {
      //         style: {
      //           width: "100%",
      //         },
      //       },
      //     },
      //     alarm_trigger_value: {
      //       title: "告警触发值",
      //       type: "string",
      //       default: "420",
      //     },
      //     alarm_level: {
      //       title: "告警级别",
      //       type: "string",
      //       enum: ["0", "1", "2", "3", "4"],
      //       enumNames: ["0", "1", "2", "3", "4"],
      //       default: "1",
      //     },
      //     alarm_flag: {
      //       title: "告警标志",
      //       type: "string",
      //       enum: ["0", "1"],
      //       enumNames: ["0", "1"],
      //       default: "0",
      //     },
      //     alarm_time_text: {
      //       title: "告警时间标准文本",
      //       type: "string",
      //       default: "线电压Uab过高（420V）",
      //     },
      //   },
      // },
      formProps: {
        labelPosition: "right",
        labelWidth: "148px",
        labelSuffix: "",
      }, // 表单的初始化样式属性
      formKey: 0, // 表单key强制刷新
      parentUrlParams: ""
    },
    computed: {
      disabledConfirmButtonStyle: function () {
        return;
      },
    },
    methods: {
      formMountedFun() {},
      editInstruct(index) {
        this.editIndex = index;
        this.showDialog = true;
        this.currentFormData = {};
      },
      closeDialog() {
        this.showDialog = false;
      },
      confirmEdit() {
        this.closeDialog();
      },
      getTableData() {
        let _this = this;
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?" + _this.parentUrlParams +"action=commandSchema",
            type: "POST",
            async: true,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function (res) {
              res.forEach((item) => {
                for (let key in item.schema.properties) {
                  if (
                    item.schema.properties[key]["ui:widget"] === "schemaButton"
                  ) {
                    item.schema.properties[key]["ui:widget"] = schemaButton;
                  } else if (
                    item.schema.properties[key]["ui:widget"]?.match(/^schema/)
                  ) {
                    item.schema.properties[key]["ui:widget"] =
                      schemaComponents[
                        item.schema.properties[key]["ui:widget"]
                      ];
                  }
                  if (item.schema.properties[key].properties) {
                    for (let k in item.schema.properties[key].properties) {
                      if (
                        item.schema.properties[key].properties[k][
                          "ui:widget"
                        ] === "schemaButton"
                      ) {
                        item.schema.properties[key].properties[k][
                          "ui:widget"
                        ] = schemaButton;
                      } else if (
                        item.schema.properties[key].properties[k][
                          "ui:widget"
                        ]?.match(/^schema/)
                      ) {
                        item.schema.properties[key].properties[k]["ui:widget"] =
                          schemaComponents[
                            item.schema.properties[key].properties[k][
                              "ui:widget"
                            ]
                          ];
                      }
                    }
                  }
                }
              });
              resolve(res);
            },
            error: function () {
              simpleDialog.error("获取连接信息失败");
            },
          });
        });
      },
      getParentUrlParams() {
        const parentUrl = new URL(window.parent.location.href);
        const searchParams = parentUrl.searchParams;
        let tempStr = "";
        for (const [key, value] of searchParams) {
          tempStr += key + "=" + value + "&";
        }
        this.parentUrlParams = tempStr;
      },
    },
    created() {
      this.getParentUrlParams();
    },
    mounted() {
      this.getTableData().then((data) => {
        this.instructArr = data;
        oTable.update({
          order: {
            startIndex: 1,
          },
          dataSource: data,
        });
      });
      oTable = renderTable(this.$refs.table);
    },
  });
  window.vm = vm;
});
