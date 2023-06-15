"use strict";

require([
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth_link_basic/nls/vars",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "../schema_components/index.js",
], function (vars, $, simpleDialog, alertDialog, ajax, loading, schemaComponents) {
  const ITEM_URL = "/api/v2/configs/xbroker/xnorth/";
  const NEW_URL = "/api/v2/configs/xbroker/xnorth"; // 新建或者修改北向的url
  const EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol="; // 导出配置表
  const UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol="; // 上传配置表

  const currentNorthConfig =
    window.parent.parent.allConfigJson?.list[
      window.parent.parent.allConfigJson?.current
    ];
  Vue.use(ELEMENT);

  const headerButton = {
    data() {
      return {
        type: "button",
      };
    },
    props: ["props", "value"],
    template: `
        <span style="margin-left: 4px">
          <button @click="clickHandler" :style="isDisabled">
          <input
            v-if="isUpload"
            type="file"
            name="uploadFile"
            hidden
            :accept="acceptFileSuffix"
            ref="upload_file"
            @change="fileChange"
          />
          <span>{{props.text}}</span>
          </button>
        </span>
        `,
    computed: {
      acceptFileSuffix: function () {
        return this.props.importAction.fileSuffix.join(",") || "";
      },
      iconPath: function iconPath() {
        const basePath = "../../images/shortcut/";
        return (
          basePath +
          (this.props.type === "download" ? "download.png" : "upload.png")
        );
      },
      isUpload: function isUpload() {
        return this.props.type === "upload";
      },
      isDisabled: function isDisabled() {
        // 配置了availableBeforeCreate为true才可在创建北向前使用
        if (
          (!this.isUpload && this.props.exportAction?.availableBeforeCreate) ||
          (this.isUpload && this.props.importAction?.availableBeforeCreate)
        ) {
          return this.buttonStyle;
        } else {
          return store.state.interfaceListId
            ? this.buttonStyle
            : "cursor: not-allowed;" + this.buttonStyle;
        }
      },
      // 上传按钮旁边的下载文件功能
      exportDisabled: function exportDisabled() {
        if (this.props.exportAction?.availableBeforeCreate || !this.props.related) {
          return false;
        } else {
          if (
            !store.state.interfaceListId ||
            this.props.exportAction.primaryName === this.value ||
            (!store.state.disabledButtonStyle && store.state.changeFileFlag)
          ) {
            return true;
          } else {
            return false;
          }
        }
      },
      buttonStyle: function buttonStyle() {
        let s = [];
        for (let i in this.props.buttonStyle) {
          s.push(i + ":" + this.props.buttonStyle[i]);
        }
        return s.join(";");
      },
      textStyle: function textStyle() {
        let s = [];
        for (let i in this.props.textStyle) {
          s.push(i + ":" + this.props.textStyle[i]);
        }
        return s.join(";");
      },
    },
    methods: {
      clickHandler: function clickHandler() {
        if (this.props.type === "download") {
          this.downloadFile();
        } else {
          this.uploadFile();
        }
      },
      downloadFile: function downloadFile() {
        if (this.exportDisabled) {
          return;
        }
        if (
          this.props.exportAction.availableBeforeCreate ||
          vm.interfaceList.list[0].id
        ) {
          let _this = this;
          let schemaUrlParams = "?";
          if (_this.props.exportAction.param_const) {
            Object.keys(_this.props.exportAction.param_const).forEach((key) => {
              const keyVal =
                key + "=" + _this.props.exportAction.param_const[key] + "&";
              schemaUrlParams += keyVal;
            });
          }
          if (_this.props.exportAction.param_variable) {
            Object.keys(_this.props.exportAction.param_variable).forEach(
              (key) => {
                const keyVal =
                  key +
                  "=" +
                  vm.currentFormData[
                    _this.props.exportAction.param_variable[key]
                  ] +
                  "&";
                schemaUrlParams += keyVal;
              }
            );
          }
          if (
            typeof this.props.exportAction.withProcess === "boolean" &&
            this.props.exportAction.withProcess
          ) {
            getStatus(
              _this.props.exportAction.url +
                ":progress" +
                schemaUrlParams.slice(0, -1)
            ).then(function (data) {
              if (data) {
                //下载点表文件
                vm.progressError = false;
                var url =
                  _this.props.exportAction.url + schemaUrlParams.slice(0, -1);
                var xhr = new XMLHttpRequest();
                xhr.open("GET", url, true);
                xhr.responseType = "blob";
                xhr.onload = function () {
                  if (this.readyState === 4) {
                    if (this.status === 200) {
                      const blob = this.response;
                      const blobUrl = window.URL.createObjectURL(blob);
                      const filename = _this.props.exportAction.fileName;
                      const a = document.createElement("a");
                      a.href = blobUrl;
                      a.style.display = "none";
                      a.setAttribute("download", filename);
                      document.body.appendChild(a);
                      a.click();
                      a.remove();
                      window.URL.revokeObjectURL(blobUrl);
                    } else {
                      vm.progressError = true;
                      simpleDialog.error(vars.downloadFailed + this.status);
                    }
                  }
                };
                xhr.send();
              }
            });
          } else {
            vm.progressError = false;
            var url =
              _this.props.exportAction.url + schemaUrlParams.slice(0, -1);
            var xhr = new XMLHttpRequest();
            xhr.open("GET", url, true);
            xhr.responseType = "blob";
            xhr.onload = function () {
              if (this.readyState === 4) {
                if (this.status === 200) {
                  const blob = this.response;
                  const blobUrl = window.URL.createObjectURL(blob);
                  const filename = _this.props.exportAction.fileName;
                  const a = document.createElement("a");
                  a.href = blobUrl;
                  a.style.display = "none";
                  a.setAttribute("download", filename);
                  document.body.appendChild(a);
                  a.click();
                  a.remove();
                  window.URL.revokeObjectURL(blobUrl);
                } else {
                  vm.progressError = true;
                  simpleDialog.error(vars.downloadFailed + this.status);
                }
              }
            };
            xhr.send();
          }
        }
      },
      uploadFile: function uploadFile() {
        if (
          this.props.importAction.availableBeforeCreate ||
          vm.interfaceList.list[0].id
        ) {
          this.$refs.upload_file.click();
          this.$refs.upload_file.value = null;
        }
      },
      fileChange: function fileChange(e) {
        const fileName = e.target.files[0].name;
        let reg = new RegExp(
          "(" + this.props.importAction.fileSuffix.join("|") + ")" + "$",
          "i"
        );
        if (!reg.test(fileName)) {
          simpleDialog.error(vars.fileTypeError);
          return;
        }
        let _this = this;
        let schemaUrlParams = "?";
        if (_this.props.importAction.param_const) {
          Object.keys(_this.props.importAction.param_const).forEach((key) => {
            const keyVal =
              key + "=" + _this.props.importAction.param_const[key] + "&";
            schemaUrlParams += keyVal;
          });
        }
        if (_this.props.importAction.param_variable) {
          Object.keys(_this.props.importAction.param_variable).forEach(
            (key) => {
              const keyVal =
                key +
                "=" +
                vm.currentFormData[
                  _this.props.importAction.param_variable[key]
                ] +
                "&";
              schemaUrlParams += keyVal;
            }
          );
        }
        vm.loadingInstance.init();
        var reader = new FileReader();
        reader.readAsArrayBuffer(e.target.files[0]);
        reader.onloadend = function (e) {
          $.ajax({
            url: _this.props.importAction.url + schemaUrlParams.slice(0, -1),
            type: "post",
            contentType: "application/octet-stream",
            data: e.target.result,
            async: true,
            processData: false,
            success: function success(data) {
              if (data.error_code === "00") {
                vm.changeFileFlag = true;
                simpleDialog.success(vars.uploadSuccess);
                vm.uploadFaildFlag = false;
                _this.$emit("input", {key: _this.props.related, value: fileName + "\u200d"});
              } else {
                simpleDialog.error(data.error_msg);
                vm.uploadFaildFlag = true;
              }
              vm.loadingInstance.stopLoading();
            },
            error: function error(error) {
              vm.loadingInstance.stopLoading();
              simpleDialog.error(vars.uploadFailed);
              vm.uploadFaildFlag = true;
            },
          });
        };
      },
    },
  };
  const store = new Vuex.Store({
    state: {
      interfaceListId: window.parent.urlParams.id,
      disabledButtonStyle: false,
      changeFileFlag: false,
    },
    mutations: {
      changeId(state, val) {
        state.interfaceListId = val;
      },
      changeDisabledButton(state, val) {
        state.disabledButtonStyle = val;
      },
      changeFileFlag(state, val) {
        state.changeFileFlag = val;
      },
    },
    getters: {
      interfaceListId: (state) => state.interfaceListId,
    },
  });
  let vm = new Vue({
    components: { headerButton },
    el: "#app",
    data: {
      i18n: vars,
      currentFormData: {},
      schema: {},
      formProps: {
        labelPosition: "right",
        labelWidth: "148px",
        labelSuffix: "：",
      },
      disabledButton: true,
      loadingInstance: new loading(),
      info: {},
      interfaceInfo: {},
      interfacePayloadObj: {},
      interfaceOptionObj: {},
      uploadFaildFlag: false,
      formKey: 0,
      interfaceList: {
        list: [{id: window.parent.urlParams.id}]
      },
      headerConfig: [],
      headerConfigData: {}
    },
    computed: {
      disabledButtonStyle() {
        return false;
      },
      interfaceListId: function () {
        return window.parent.urlParams.id;
      }
    },
    watch: {
      interfaceListId: function (val) {
        store.dispatch("changeId", val);
      },
      disabledButtonStyle: function (val) {
        store.dispatch("changeDisabledButton", val);
      },
      changeFileFlag: function (val) {
        store.dispatch("changeFileFlag", val);
      },
    },
    methods: {
      formMountedFun(formRef, data) {
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
              vm.uploadFaildFlag = false;
            });
          });
        document
          .querySelectorAll(".el-input-number span[role=button]")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
              vm.uploadFaildFlag = false;
            });
          });
        $(".genFromComponent .genFormIcon-qs").attr("tabindex", "-1");
      },
      async completeEvent() {
        let _this = this;
        let validateRes;
        if ($(".formItemErrorBox").length > 0) {
          simpleDialog.error(vars.validateFailed);
          return;
        }
        try {
          validateRes = await this.validateCurrentForm(_this.schema);
          if (!validateRes) {
            simpleDialog.error(vars.validateFailed);
            return;
          }
        } catch (error) {
          console.log(error);
        }
        const updateProgress = currentNorthConfig?.progressAction?.includes(
          "update"
        );
        const createProgress = currentNorthConfig?.progressAction?.includes(
          "create"
        );
        var data = getParam();
        vm.loadingInstance.init();
        $.ajax({
          url: NEW_URL,
          type: window.parent.urlParams.id ? "PATCH" : "POST",
          contentType: "*/*;charset=UTF-8",
          data: JSON.stringify(data),
          async: true,
          processData: false,
          success: function success(data) {
            if (data && data.error_code == "00") {
              const progressUrl =
                currentNorthConfig.progressURI +
                "?protocol=" +
                vm.currentFormData.protocol +
                "&option=" +
                (window.parent.urlParams.id ? "update" : "create");
              if (
                (updateProgress && window.parent.urlParams.id) ||
                (createProgress && !window.parent.urlParams.id)
              ) {
                getStatus(progressUrl).then((ok) => {
                  if (ok) {
                    var payload = data.payload;
                    var payloadObj = JSON.parse(payload);
                    var optionObj = JSON.parse(payloadObj.option);

                    for (let dataKey in payloadObj) {
                      findSchemaKeyToAssign(
                        vm.schema.properties,
                        dataKey,
                        vm.currentFormData,
                        payloadObj[dataKey]
                      );
                    }
                    for (let dataKey in optionObj) {
                      findSchemaKeyToAssign(
                        vm.schema.properties,
                        dataKey,
                        vm.currentFormData,
                        optionObj[dataKey]
                      );
                    }
                    simpleDialog.success(vars.saveSuccess);
                    $(".interface-param button").attr("style", "");
                    vm.disabledButton = true;
                    vm.changeFileFlag = false;
                  } else {
                    simpleDialog.showBox({
                      boxType: "error",
                      time: 2000,
                      text: vars.saveFailed + "：" + data.error_msg,
                    });
                    vm.disabledButton = false;
                  }
                });
              } else {
                var payload = data.payload;
                var payloadObj = JSON.parse(payload);
                var optionObj = JSON.parse(payloadObj.option);

                for (let dataKey in payloadObj) {
                  findSchemaKeyToAssign(
                    vm.schema.properties,
                    dataKey,
                    vm.currentFormData,
                    payloadObj[dataKey]
                  );
                }
                for (let dataKey in optionObj) {
                  findSchemaKeyToAssign(
                    vm.schema.properties,
                    dataKey,
                    vm.currentFormData,
                    optionObj[dataKey]
                  );
                }
                simpleDialog.success(vars.saveSuccess);
                $(".interface-param button").attr("style", "");
                vm.disabledButton = true;
                vm.changeFileFlag = false;
              }
              //   getInterfaceInfo(vm);
            } else {
              simpleDialog.showBox({
                boxType: "error",
                time: 2000,
                text: vars.saveFailed + "：" + data.error_msg,
              });
              vm.disabledButton = false;
            }
            vm.loadingInstance.stopLoading();
          },
          error: function error(_error3) {
            vm.disabledButton = false;
            vm.loadingInstance.stopLoading();
            simpleDialog.showBox({
              boxType: "error",
              time: 2000,
              text: vars.saveFailed,
            });
          },
        });
      },
      getLinkBasic() {
        let _this = this;
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?protocol=" +
              window.parent.urlParams.protocol +
              "&action=linkSchema" +
              "&id=" +
              window.parent.urlParams.id,
            type: "OPTIONS",
            async: true,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function (data) {
              const { header, schema: res } = data;
              for (let key in res.properties) {
                if (res.properties[key]["ui:widget"] === "schemaButton") {
                  res.properties[key]["ui:widget"] = schemaButton;
                } else if (res.properties[key]["ui:widget"]?.match(/^schema/)) {
                  res.properties[key]["ui:widget"] =
                    schemaComponents[res.properties[key]["ui:widget"]];
                }
                if (res.properties[key].properties) {
                  for (let k in res.properties[key].properties) {
                    if (
                      res.properties[key].properties[k]["ui:widget"] ===
                      "schemaButton"
                    ) {
                      res.properties[key].properties[k][
                        "ui:widget"
                      ] = schemaButton;
                    } else if (
                      res.properties[key].properties[k]["ui:widget"]?.match(
                        /^schema/
                      )
                    ) {
                      res.properties[key].properties[k]["ui:widget"] =
                        schemaComponents[
                          res.properties[key].properties[k]["ui:widget"]
                        ];
                    }
                  }
                }
              }
              resolve({header, res});
            },
            error: function () {
              simpleDialog.error(vars.obtainLinkInfoFailed);
            },
          });
        });
      },
      getLinkBasicData(id) {
        $.ajax({
          url: ITEM_URL + id,
          type: "GET",
          contentType: "*/*;charset=UTF-8",
          async: true,
          processData: false,
          success: function success(data) {
            if (data) {
              const { error_code, error_msg, ...realData } = data;
              vm.info = realData;
              vm.info.template_uri = "xbroker/xnorth/xnorth_xbt";

              vm.interfaceInfo = JSON.parse(data.payload);
              vm.interfaceInfo.id = data.ID;
              data = JSON.parse(data.payload);
              var payloadObj = data;
              var optionObj = JSON.parse(payloadObj.option || "{}");
              vm.interfacePayloadObj = data;
              vm.interfaceOptionObj = optionObj;
              vm.$nextTick(() => {
                for (const dataKey in payloadObj) {
                  findSchemaKeyToAssign(
                    vm.schema.properties,
                    dataKey,
                    vm.currentFormData,
                    payloadObj[dataKey]
                  );
                }
                for (const dataKey in optionObj) {
                  findSchemaKeyToAssign(
                    vm.schema.properties,
                    dataKey,
                    vm.currentFormData,
                    optionObj[dataKey]
                  );
                }
                vm.formKey++;
              });
            }
          },
          error: function error(_error) {
            simpleDialog.showBox({
              boxType: "error",
              time: 2000,
              text: vars.requestError,
            });
          },
        });
      },
      exportConfigTable() {
        var url =
          EXPORT_URL +
          window.parent.urlParams.protocol +
          "&id=" +
          window.parent.urlParams.id +
          "&option=initMap";
        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.responseType = "blob";
        xhr.onload = function () {
          if (this.readyState === 4) {
            if (this.status === 200) {
              const blob = this.response;
              const blobUrl = window.URL.createObjectURL(blob);
              const filename = "config.csv";
              const a = document.createElement("a");
              a.href = blobUrl;
              a.style.display = "none";
              a.setAttribute("download", filename);
              document.body.appendChild(a);
              a.click();
              a.remove();
              window.URL.revokeObjectURL(blobUrl);
            } else {
              vm.progressError = true;
              simpleDialog.error(vars.downloadFailed + this.status);
            }
          }
        };
        xhr.send();
      },
      importConfigTable() {
        this.$refs.uploadConfigFile.click();
        this.$refs.uploadConfigFile.value = null;
      },
      fileChange(e) {
        this.loadingInstance.init();
        this.interfaceInfo.uploadFile = e.target.files[0];
        const fileName = e.target.files[0].name;
        if (!/\.csv$/i.test(fileName)) {
          simpleDialog.error(vars.fileTypeError);
          return;
        }
        const reader = new FileReader();
        reader.readAsArrayBuffer(e.target.files[0]);
        reader.onloadend = function (e) {
          $.ajax({
            url:
              UPLOAD_URL +
              window.parent.urlParams.protocol +
              "&id=" +
              window.parent.urlParams.id +
              "&option=initMap",
            type: "post",
            contentType: "application/octet-stream",
            data: e.target.result,
            async: true,
            processData: false,
            success: function success(data) {
              if (data.error_code === "00") {
                simpleDialog.success(vars.uploadSuccess);
                vm.uploadFaildFlag = false;
              } else {
                simpleDialog.error(data.error_msg);
                vm.uploadFaildFlag = true;
              }
              vm.loadingInstance.stopLoading();
            },
            error: function error(error) {
              vm.loadingInstance.stopLoading();
              simpleDialog.error(vars.uploadFailed);
              vm.uploadFaildFlag = true;
            },
          });
        };
      },
      bindingHeaderValue(data) {
        const {key, value} = data;
        this.$set(this.headerConfigData, key, value);
      },
      async validateCurrentForm(curSchema) {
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
      let _this = this;
      this.getLinkBasic().then(({header, res}) => {
        _this.headerConfig = header;
        _this.schema = res;
        _this.getLinkBasicData(window.parent.urlParams.id);
      });
      this.$nextTick(function () {
        $("#app").on("input", "input", function (e) {
          vm.disabledButton = false;
          vm.uploadFaildFlag = false;
        });
        $("#app").on("input", "textarea", function (e) {
          vm.disabledButton = false;
          vm.uploadFaildFlag = false;
        });
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
              vm.uploadFaildFlag = false;
            });
          });
        document
          .querySelectorAll(".el-input-number span[role=button]")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.disabledButton = false;
              vm.uploadFaildFlag = false;
            });
          });
      });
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

  function getParam() {
    if (vm.currentFormData.readCommunityKey) {
      vm.currentFormData.readCommunityKey = vm.currentFormData.readCommunityKey.trim();
    }
    if (vm.currentFormData.writeCommunityKey) {
      vm.currentFormData.writeCommunityKey = vm.currentFormData.writeCommunityKey.trim();
    }
    var param = JSON.parse(JSON.stringify(vm.currentFormData));
    param = transferObj(param);
    if (param.hasOwnProperty("breakPoint")) {
      param["breakPoint"] = Number(param["breakPoint"]);
    }
    if (param.hasOwnProperty("timingPush")) {
      param["timingPush"] = Number(param["timingPush"]);
    }
    const {
      target,
      id,
      protocol,
      enable,
      name,
      guid,
      breakPoint,
      continueTime,
      timingPush,
      pushInterval,
      isStandard,
      ...optionObjTemp
    } = param;
    var payloadObj = vm.interfacePayloadObj;
    var optionObj =
      Object.keys(vm.interfaceOptionObj).length === 0
        ? optionObjTemp
        : vm.interfaceOptionObj;
    for (let dataKey in payloadObj) {
      Object.keys(vm.schema.properties).forEach((key) => {
        if (vm.schema.properties[key]["properties"]) {
          if (vm.schema.properties[key]["properties"].hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(
              typeof payloadObj[dataKey],
              param[dataKey]
            );
            if (dataKey == "breakPoint" || dataKey === "timingPush") {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        } else {
          if (vm.schema.properties.hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(
              typeof payloadObj[dataKey],
              param[dataKey]
            );
            if (dataKey == "breakPoint" || dataKey === "timingPush") {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        }
      });
    }

    // 保存时根据获取参数的接口的optionObj的字段的值的类型重新做类型转换
    for (let dataKey in optionObj) {
      Object.keys(vm.schema.properties).forEach((key) => {
        if (vm.schema.properties[key]["properties"]) {
          if (vm.schema.properties[key].hasOwnProperty(dataKey)) {
            param[key][dataKey] = getTypeValueFromSchema(
              typeof optionObj[dataKey],
              param[key][dataKey]
            );
          }
        } else {
          if (vm.schema.properties.hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(
              typeof optionObj[dataKey],
              param[dataKey]
            );
          }
        }
      });
    }
    var paramOptionObj = {};
    Object.keys(optionObj).forEach((key) => {
      paramOptionObj[key] =
        typeof param[key] === "string" ? param[key].trim() : param[key];
      if (key == "breakPoint" || key === "timingPush") {
        paramOptionObj[key] = Number(paramOptionObj[key]);
      }
    });
    Object.keys(vm.headerConfigData).forEach((key) => {
      paramOptionObj[key] = vm.headerConfigData[key];
    })
    var snmpObj = {
      target: param?.target || "", // 无关参数，后端设计
      id: window.parent.urlParams.id,
      protocol: param.protocol,
      name: param.name.trim(),
      guid: param?.guid || "", // 无关参数
      breakPoint: param?.breakPoint || 0, // 无关参数
      continueTime: param?.continueTime || 3, // 无关参数
      timingPush: param?.timingPush || 0, // 无关参数
      pushInterval: param?.pushInterval || 15, // 无关参数
      isStandard: param?.isStandard || false, // 无关参数
      option: JSON.stringify(paramOptionObj),
    };
    if (currentNorthConfig.leftModel === "toggle") {
      snmpObj.enable = true;
    }
    vm.info.payload = JSON.stringify(snmpObj);
    return vm.info || {};
  }

  // 扁平化一层嵌套的对象
  function transferObj(obj) {
    const result = {};
    Object.keys(obj).forEach((key) => {
      if (typeof obj[key] === "object") {
        Object.assign(result, JSON.parse(JSON.stringify(obj[key])));
      } else {
        result[key] = obj[key];
      }
    });
    return result;
  }
  /**
   * 显示进度条
   * @params progressUrl {String} - 进度的url
   */
  function getStatus(progressUrl) {
    return new Promise(function (resolve, reject) {
      const valueObj = $(".progress-br-value");
      const brObj = $(".progress-br-bar");
      $("#showProcessDetail").show();
      // 初始化
      valueObj.text("0%");
      brObj.css({ width: "0%" });
      vm.progressMsg = "加载中";
      setTimeout(function () {
        request();
      }, 1000);
      function request() {
        $.ajax({
          url: progressUrl,
          type: "GET",
          contentType: "*/*;chartset=UTF-8",
          success: function success(res) {
            if (res.error_code === "00") {
              if (res.status !== 3) {
                vm.progressMsg = res.msg;
                let greenWidth = Math.ceil(
                  (Number(res.current || 0) * 100) / Number(res.total || 1)
                );
                valueObj.text(parseInt(greenWidth || 0) + "%");
                brObj.css({ width: parseInt(greenWidth || 0) + "%" });
              }
              if (res.status === 2 || res.status === 4) {
                if (res.status === 4) {
                  simpleDialog.error(res.msg);
                }
                setTimeout(() => {
                  $("#showProcessDetail").hide();
                  valueObj.text("0%");
                  brObj.css({ width: "0%" });
                }, 1000);
                resolve(res.status === 2);
                return;
              }
              request();
            } else {
              simpleDialog.error(res.error_msg);
              setTimeout(() => {
                $("#showProcessDetail").hide();
                valueObj.text("0%");
                brObj.css({ width: "0%" });
              }, 1000);
              vm.progressMsg = res.msg || "加载中";
              resolve(false);
              return;
            }
          },
          error: function error() {
            simpleDialog.error("请求失败！");
            valueObj.text("0%");
            brObj.css({ width: "0%" });
            $("#showProcessDetail").hide();
            vm.progressMsg = res.msg || "加载中";
            reject(false);
            return;
          },
        });
        if (vm.progressError) {
          return;
        }
      }
    });
  }
  /**
   * 类型映射
   * @param {string} type
   * @param {*} val
   * @returns
   */
  function getTypeValueFromSchema(type, val) {
    switch (type) {
      case "string":
        return String(val);
      case "number":
        return Number(val);
      case "boolean":
        return Boolean(val);
      default:
        return val;
    }
  }
  window.vm = vm;
});
