"use strict";

require([
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth_instruct_list/nls/vars",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "renderTable.js",
  "../schema_components/index.js",
], function (
  vars,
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
      i18n: vars,
      keywords: "",
      showDialog: false,
      currentFormData: {},
      instructArr: [],
      editIndex: 0,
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
      async confirmEdit() {
        let _this = this;
        let validateRes;
        if ($(".formItemErrorBox").length > 0) {
          simpleDialog.error(vars.validateFailed);
          return;
        }
        try {
          validateRes = await this.validateCurrentForm(_this.instructArr[_this.editIndex].schema);
          if (!validateRes) {
            simpleDialog.error(vars.validateFailed);
            return;
          }
        } catch (error) {
          console.log(error);
        }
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
              simpleDialog.error(vars.getInstructsListFailed);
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
            simpleDialog.error(vars.getInstructsParamsFailed);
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
              simpleDialog.success(vars.modifiedSuccess);
              _this.closeDialog();
            } else {
              simpleDialog.error(vars.modefiedFailed);
            }
          },
          error: function () {
            simpleDialog.error(modefiedFailed);
          },
        });
      },
      validateCurrentForm: async function validateCurrentForm(curSchema) {
        return new Promise(async function (res, rej) {
          let validateResult;
          validateResult = await vm.$refs.vueForm.$$uiFormRef.validate();
          fn(curSchema);
          res(validateResult);
          function fn(schema) {
            // 检查必填项的辅助函数
            if (!schema) return;
            if (schema.required?.length > 0) {
              if (
                schema.required.some(
                  (key) =>
                    vm.currentFormData[key] === "" ||
                    vm.currentFormData[key] === undefined
                )
              ) {
                validateResult = false;
                return;
              }
            }
            const schemaProps = schema.properties || schema.items;
            for (let prop in schemaProps) {
              if (
                schemaProps[prop].type === "object" ||
                schemaProps[prop].type === "array"
              ) {
                fn(schemaProps[prop]);
              }
            }
          }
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
