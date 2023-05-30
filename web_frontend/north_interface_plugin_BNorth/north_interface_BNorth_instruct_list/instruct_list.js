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
      //       "value-format": "yyyy-MM-dd HH-mm-ss"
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
      disabledButton: true,
    },
    computed: {
      disabledConfirmButtonStyle: function () {
        return this.disabledButton;
      },
    },
    methods: {
      formMountedFun() {
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
            });
          });
        document
          .querySelectorAll(".el-input-number span[role=button]")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
            });
          });
        $(".genFromComponent .genFormIcon-qs").attr("tabindex", "-1");
      },
      editInstruct(index) {
        this.editIndex = index;
        this.showDialog = true;
        this.currentFormData = {};
        this.getCurrentInstructData(this.instructArr[index].PK_Type);
      },
      closeDialog() {
        this.showDialog = false;
        this.disabledButton = true;
      },
      confirmEdit() {
        this.setCurrentInstructData(this.instructArr[this.editIndex].PK_Type);
      },
      getTableData() {
        let _this = this;
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
              window.parent.urlParams.protocol +
              "&action=commandSchema" +
              "&id=" +
              window.parent.urlParams.id,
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
              simpleDialog.error("获取指令列表失败");
            },
          });
        });
      },
      getCurrentInstructData(option) {
        let _this = this;
        $.ajax({
          url:
            "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
            window.parent.urlParams.protocol +
            "&action=getCommandArgs&option=" +
            option +
            "&id=" +
            window.parent.urlParams.id,
          type: "POST",
          async: true,
          timeout: 3000,
          contentType: "*/*;charset=UTF-8",
          success: function (res) {
            if (res && res.args) {
              for (const key in res.args) {
                findSchemaKeyToAssign(
                  _this.instructArr[_this.editIndex].schema.properties,
                  key,
                  _this.currentFormData,
                  res.args[key]
                );
              }
            }
          },
          error: function () {
            simpleDialog.error("获取指令信息失败");
          },
        });
      },
      setCurrentInstructData(option) {
        let _this = this;
        const params = {
          PK_Type: option,
          args: _this.currentFormData,
        };
        $.ajax({
          url:
            "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
            window.parent.urlParams.protocol +
            "&action=setCommandArgs" +
            "&id=" +
            window.parent.urlParams.id,
          type: "POST",
          async: true,
          timeout: 3000,
          contentType: "*/*;charset=UTF-8",
          data: JSON.stringify(params),
          success: function (res) {
            if (res.error_code === "00") {
              simpleDialog.success("修改成功");
              _this.closeDialog();
            } else {
              simpleDialog.error("修改失败");
            }
          },
          error: function () {
            simpleDialog.error("修改失败");
          },
        });
      },
    },
    mounted() {
      $("#app").on("input", "input", function (e) {
        vm.disabledButton = false;
      });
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

  let schemaPropTypesArr = ["oneOf", "anyOf", "allOf"];
  let foundSet = new Set(); // 存储已经找到且赋值完毕的key
  /**
   * @description 找到schema里的key然后把要回显的数据赋值到绑定的数据结构中
   * @param {Object} properties schema的properties
   * @param {string} key 要回显赋值的key
   * @param {Object} formData 双向绑定的数据
   * @param {*} value 值
   * @returns 返回true即为找到了key并赋值
   */
  function findSchemaKeyToAssign(properties, key, formData, value) {
    if (!properties) return;
    for (let prop in properties) {
      if (properties.hasOwnProperty(prop)) {
        schemaPropTypesArr.forEach((type) => {
          let res = properties[prop][type];
          if (res) {
            !foundSet.has(prop) && (formData[prop] = {});
            for (let i = 0; i < properties[prop][type].length; i++) {
              findSchemaKeyToAssign(
                properties[prop][type][i].properties,
                key,
                formData[prop],
                value
              );
            }
          }
        });
        if (properties[prop].type === "object") {
          if (!foundSet.has(prop)) {
            formData[prop] = {};
            foundSet.add(prop);
          }
          findSchemaKeyToAssign(
            properties[prop].properties,
            key,
            formData[prop],
            value
          );
        } else if (properties[prop].type === "array") {
          if (!foundSet.has(prop)) {
            formData[prop] = [];
            foundSet.add(prop);
          }
          findSchemaKeyToAssign(
            properties[prop].properties,
            key,
            formData[prop],
            value
          );
        } else if (key === prop) {
          formData[prop] = value;
          foundSet.add(prop);
          return true;
        }
      }
    }
  }
  window.vm = vm;
});
