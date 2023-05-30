"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "../schema_components/index.js",
], function ($, simpleDialog, alertDialog, ajax, loading, schemaComponents) {
  const ITEM_URL = "/api/v2/configs/xbroker/xnorth/";
  const NEW_URL = "/api/v2/configs/xbroker/xnorth"; // 新建或者修改北向的url
  const EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol="; // 导出配置表
  const UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol="; // 上传配置表

  const currentNorthConfig =
    window.parent.parent.allConfigJson.list[
      window.parent.parent.allConfigJson.current
    ];
  Vue.use(ELEMENT);
  let vm = new Vue({
    el: "#app",
    data: {
      currentFormData: {},
      schema: {},
      //   schema: {
      //     "type": "object",
      //     "properties": {
      //         "basics_info": {
      //             "title": "基础信息",
      //             "type": "object",
      //             "required": [],
      //             "properties": {
      //                 "name": {
      //                     "title": "系统名称",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SU_ID": {
      //                     "title": "SUID",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "manufacturer": {
      //                     "title": "制造商名称",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "hardwareModel": {
      //                     "title": "硬件型号",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "hardwareVersion": {
      //                     "title": "硬件版本号",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "softwareVersion": {
      //                     "title": "软件版本号",
      //                     "type": "string",
      //                     "default": ""
      //                 }
      //             }
      //         },
      //         "sc_info": {
      //             "title": "SC信息",
      //             "type": "object",
      //             "required": [],
      //             "properties": {
      //                 "registerName": {
      //                     "title": "注册用户名",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "registerPassword": {
      //                     "title": "注册密码",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:options": {
      //                         "autocomplete": "new-password"
      //                     },
      //                     "ui:widget": schemaComponents.schemaPasswordInput
      //                 },
      //                 "registerIP": {
      //                     "title": "SC注册机IP",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "registerPort": {
      //                     "title": "SC注册机端口",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SC_IP": {
      //                     "title": "SC采集机IP",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SC_port": {
      //                     "title": "SC采集机端口",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SC_address": {
      //                     "title": "SC webservice服务路径",
      //                     "type": "string",
      //                     "default": ""
      //                 }
      //             },
      //             "ui:order": ["registerName", "registerPassword", "registerIP", "registerPort", "SC_IP", "SC_port", "SC_address"]
      //         },
      //         "su_info": {
      //             "title": "SU信息",
      //             "type": "object",
      //             "required": [],
      //             "properties": {
      //                 "SU_IP": {
      //                     "title": "SU_IP",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SU_port": {
      //                     "title": "SU端口",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "SU_address": {
      //                     "title": "SU webservice服务路径",
      //                     "type": "string",
      //                     "default": ""
      //                 }
      //             }
      //         },
      //         "FTP_info": {
      //             "title": "FTP信息",
      //             "type": "object",
      //             "required": [],
      //             "properties": {
      //                 "FTP_port": {
      //                     "title": "FTP服务端口",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "FTP_user": {
      //                     "title": "FTP服务用户名",
      //                     "type": "string",
      //                     "default": ""
      //                 },
      //                 "FTP_password": {
      //                     "title": "FTP服务密码",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:widget": schemaComponents.schemaPasswordInput
      //                 }
      //             }
      //         },
      //         "access_info": {
      //             "title": "访问控制",
      //             "type": "object",
      //             "required": [],
      //             "properties": {
      //                 "whiteList": {
      //                     "title": "白名单",
      //                     "type": "string",
      //                     "default": "0.0.0.0",
      //                     "ui:options": {
      //                         "width": "100%",
      //                         "type": "textarea",
      //                         "resize": "none",
      //                         "autosize": true,
      //                         "fieldClass": {
      //                             "fullWidthTextArea": true
      //                         }
      //                     }
      //                 }
      //             }
      //         },
      //         "SC_webservice_info": {
      //             "title": "SC webservice服务",
      //             "type": "object",
      //             "properties": {
      //                 "requestSC": {
      //                     "title": "Request报文模板",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:options": {
      //                         "width": "100%",
      //                         "type": "textarea",
      //                         "resize": "none",
      //                         "autosize": true,
      //                         "fieldClass": {
      //                             "fullWidthTextArea": true
      //                         }
      //                     }
      //                 },
      //                 "SCresponse": {
      //                     "title": "Response报文模板",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:options": {
      //                         "width": "100%",
      //                         "type": "textarea",
      //                         "resize": "none",
      //                         "autosize": true,
      //                         "fieldClass": {
      //                             "fullWidthTextArea": true
      //                         }
      //                     }
      //                 }
      //             }
      //         },
      //         "SU_webservice_info": {
      //             "title": "SU webservice服务",
      //             "type": "object",
      //             "properties": {
      //                 "requestSU": {
      //                     "title": "",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:options": {
      //                         "width": "100%",
      //                         "type": "textarea",
      //                         "resize": "none",
      //                         "autosize": true,
      //                         "fieldClass": {
      //                             "fullWidthTextArea": true
      //                         }
      //                     }
      //                 },
      //                 "SUResponse": {
      //                     "title": "",
      //                     "type": "string",
      //                     "default": "",
      //                     "ui:options": {
      //                         "width": "100%",
      //                         "type": "textarea",
      //                         "resize": "none",
      //                         "autosize": true,
      //                         "fieldClass": {
      //                             "fullWidthTextArea": true
      //                         }
      //                     }
      //                 }
      //             }
      //         }
      //     }
      // },
      // schema: {
      //   "type": "object",
      //   "properties": {
      //     "service_protocol": {
      //       "title": "服务协议",
      //       "type": "object",
      //       "required": [],
      //       "properties": {
      //         "protocol_type": {
      //           "title": "接口名称",
      //           "type": "string",
      //           "enum": ["0", "1"],
      //           "enumNames": ["广东电信", "湖南电信"],
      //           "default": "0",
      //           "ui:options": {
      //             "disabled": true
      //           }
      //         }
      //       },
      //     },
      //     "sc_info": {
      //       "title": "SC信息",
      //       "type": "object",
      //       "required": [],
      //       "properties": {
      //         "ip": {
      //           "title": "SC注册机IP",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "port": {
      //           "title": "SC注册机端口",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "name": {
      //           "title": "SC注册机用户名",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "password": {
      //           "title": "SC注册机密码",
      //           "type": "string",
      //           "default": "",
      //           "ui:options": {
      //               "autocomplete": "new-password"
      //           },
      //           "ui:widget": schemaComponents.schemaPasswordInput,
      //           "ui:emptyValue": "",
      //         },
      //         "collector_ip": {
      //           "title": "SC采集机IP",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "collector_port": {
      //           "title": "SC采集机端口",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "requestAddr_suffix": {
      //           "title": "SC请求地址后缀",
      //           "type": "string",
      //           "default": "service/SCservice",
      //           "ui:emptyValue": "",
      //         }
      //       },
      //       "ui:order": ["ip", "port", "name", "password", "collector_ip", "collector_port", "requestAddr_suffix"]
      //     },
      //     "su_info": {
      //       "title": "SU信息",
      //       "type": "object",
      //       "required": [],
      //       "properties": {
      //         "id": {
      //           "title": "SUID",
      //           "type": "string",
      //           "default": "column",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_IP": {
      //           "title": "FSU_IP",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_PORT": {
      //           "title": "FSU端口",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_MANUFACTURER_NAME": {
      //           "title": "FSU的制造商名称",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_MODE": {
      //           "title": "FSU的型号",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_HARDWARE_VERSION": {
      //           "title": "FSU的硬件版本号",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_softWARE_VERSION": {
      //           "title": "FSU的软件版本号",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "FSU_requestAddr_suffix": {
      //           "title": "FSU请求地址后缀",
      //           "type": "string",
      //           "default": "service/FSUservice",
      //           "ui:emptyValue": "",
      //         }
      //       }
      //     },
      //     "FTP_info": {
      //       "title": "FTP信息",
      //       "type": "object",
      //       "required": [],
      //       "properties": {
      //         "ip": {
      //           "title": "FTP服务器IP",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "username": {
      //           "title": "FTP用户名称",
      //           "type": "string",
      //           "default": "",
      //           "ui:emptyValue": "",
      //         },
      //         "password": {
      //           "title": "FTP服务器密码",
      //           "type": "string",
      //           "default": "",
      //           "ui:widget": schemaComponents.schemaPasswordInput,
      //           "ui:emptyValue": "",
      //         }
      //       }
      //     },
      //     "access_control_list": {
      //       "title": "访问控制名单",
      //       "type": "object",
      //       "required": [],
      //       "properties": {
      //         "white_list": {
      //           "title": "白名单",
      //           "type": "string",
      //           "default": "0.0.0.0",
      //           "ui:emptyValue": "",
      //           "ui:options": {
      //             "readonly": true,
      //             "width": "100%",
      //             "type": "textarea",
      //             "resize": "none",
      //             "autosize": true,
      //             "fieldClass": {
      //               "fullWidthTextArea": true
      //             }
      //           }
      //         }
      //       },
      //     },
      //     "SC_WSDL": {
      //       "title": "SC的WSDL文件",
      //       "type": "object",
      //       "properties": {
      //         "SC_WSDL": {
      //           "title": "",
      //           "type": "string",
      //           "default": "<soapenv:Envelope xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\" xmlns:soapenv=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:scs=\"http://SCService.chinatelecom.com\">\n  <soapenv:Header/>\n  <soapenv:Body>\n    <scs:invoke soapenv:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\n      <xmlData xsi:type=\"soapenc:string\" xmlns:soapenc=\"http://schemas.xmlsoap.org/soap/encoding/\">?</xmlData>\n    </scs:invoke>\n </soapenv:Body>\n</soapenv:Envelope>",
      //           "ui:options": {
      //             "width": "100%",
      //             "type": "textarea",
      //             "resize": "none",
      //             "autosize": true,
      //             "fieldClass": {
      //               "fullWidthTextArea": true
      //             }
      //           }
      //         }
      //       }
      //     },
      //     "SU_WSDL": {
      //       "title": "SU的WSDL文件",
      //       "type": "object",
      //       "properties": {
      //         "SC_WSDL": {
      //           "title": "",
      //           "type": "string",
      //           "default": "<soapenv:Envelope xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\" xmlns:soapenv=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:scs=\"http://SCService.chinatelecom.com\">\n  <soapenv:Header/>\n  <soapenv:Body>\n    <scs:invoke soapenv:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\n      <xmlData xsi:type=\"soapenc:string\" xmlns:soapenc=\"http://schemas.xmlsoap.org/soap/encoding/\">?</xmlData>\n    </scs:invoke>\n </soapenv:Body>\n</soapenv:Envelope>",
      //           "ui:options": {
      //             "width": "100%",
      //             "type": "textarea",
      //             "resize": "none",
      //             "autosize": true,
      //             "fieldClass": {
      //               "fullWidthTextArea": true
      //             }
      //           }
      //         }
      //       }
      //     }
      //   }
      // },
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
    },
    computed: {
      disabledButtonStyle() {
        return false;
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
      completeEvent() {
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
                    simpleDialog.success("保存成功");
                    $(".interface-param button").attr("style", "");
                    vm.disabledButton = true;
                    vm.changeFileFlag = false;
                  } else {
                    simpleDialog.showBox({
                      boxType: "error",
                      time: 2000,
                      text: "保存失败：" + data.error_msg,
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
                simpleDialog.success("保存成功");
                $(".interface-param button").attr("style", "");
                vm.disabledButton = true;
                vm.changeFileFlag = false;
              }
              //   getInterfaceInfo(vm);
            } else {
              simpleDialog.showBox({
                boxType: "error",
                time: 2000,
                text: "保存失败：" + data.error_msg,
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
              text: "保存失败",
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
            success: function (res) {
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
              resolve(res);
            },
            error: function () {
              simpleDialog.error("获取连接信息失败");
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
              text: "获取失败",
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
              simpleDialog.error("下载失败" + this.status);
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
          simpleDialog.error("文件类型错误");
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
                simpleDialog.success("上传成功");
                vm.uploadFaildFlag = false;
              } else {
                simpleDialog.error(data.error_msg);
                vm.uploadFaildFlag = true;
              }
              vm.loadingInstance.stopLoading();
            },
            error: function error(error) {
              vm.loadingInstance.stopLoading();
              simpleDialog.error("上传失败");
              vm.uploadFaildFlag = true;
            },
          });
        };
      },
    },
    mounted() {
      let _this = this;
      this.getLinkBasic().then((data) => {
        _this.schema = data;
        _this.getLinkBasicData(window.parent.urlParams.id);
      });
      this.$nextTick(function () {
        $("#app").on("input", "input", function (e) {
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
