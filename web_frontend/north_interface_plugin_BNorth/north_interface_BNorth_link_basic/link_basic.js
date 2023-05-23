"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "../schema_components/index.js",
], function ($, simpleDialog, alertDialog, ajax, loading, schemaComponents) {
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
        parentUrlParams: "",
      },
      saveDisabled: false,
      interfaceList: {
        current: 0,
        list: [[{ id: "", protocol: "" }]],
      },
    },
    computed: {
      disabledButtonStyle() {
        return false;
      },
    },
    methods: {
      formMountedFun() {
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.saveDisabled = false;
              $(".genFromComponent .genFormIcon-qs").attr("tabindex", "-1");
            });
          });
        $(".genFromComponent .genFormIcon-qs").attr("tabindex", "-1");
      },
      completeEvent() {},
      getLinkBasic() {
        let _this = this;
        return new Promise((resolve, reject) => {
          $.ajax({
            url:
              "/api/v2/configs/xbroker/xnorth/advanced?" +
              _this.parentUrlParams +
              "action=linkSchema",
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
      getLinkBasicData() {
        window.parent.parent.getInterface().then((data) => {
          var payload = data[0].payload;
          var payloadObj = JSON.parse(payload);
          var optionObj = JSON.parse(payloadObj.option);
          vm.interfacePayloadObj = payloadObj;
          vm.interfaceOptionObj = optionObj;
          vm.interfaceList.list[0].id = data[0].ID;
          vm.interfaceList.list[0].protocol = payloadObj.protocol;

          for (let dataKey in payloadObj) {
            Object.keys(vm.schema.properties).forEach((key) => {
              if (vm.schema.properties[key]["properties"]) {
                if (vm.schema.properties[key]["properties"].hasOwnProperty(dataKey)) {
                  vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                }
              } else {
                if (vm.schema.properties.hasOwnProperty(dataKey)) {
                  vm.currentFormData[dataKey] = payloadObj[dataKey];
                }
              }
            });
          }
          for (let dataKey in optionObj) {
            Object.keys(vm.schema.properties).forEach((key) => {
              if (vm.schema.properties[key]["properties"]) {
                if (vm.schema.properties[key]["properties"].hasOwnProperty(dataKey)) {
                  vm.currentFormData[key][dataKey] = optionObj[dataKey];
                }
              } else {
                if (vm.schema.properties.hasOwnProperty(dataKey)) {
                  vm.currentFormData[dataKey] = optionObj[dataKey];
                }
              }
            });
          }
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
      this.getLinkBasic().then((data) => {
        this.schema = data;
        this.getLinkBasicData();
      });
    },
  });
  let schemaPropTypesArr = ['oneOf', 'anyOf', 'allOf'];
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
    for(let prop in properties) {
      if (properties.hasOwnProperty(prop)) {
        schemaPropTypesArr.forEach(type => {
          let res = properties[prop][type];
          if (res) {
            !foundSet.has(prop) && (formData[prop] = {});
            for (let i = 0;i < properties[prop][type].length; i++) {
              findSchemaKeyToAssign(properties[prop][type][i].properties, key, formData[prop], value);
            }
          } 
        })
        if (properties[prop].type === 'object') {
          !foundSet.has(prop) && (formData[prop] = {});
          findSchemaKeyToAssign(properties[prop].properties, key, formData[prop], value);
        } else if (properties[prop].type === 'array') {
          !foundSet.has(prop) && (formData[prop] = []);
          findSchemaKeyToAssign(properties[prop].properties, key, formData[prop], value);
        } else if (prop === 'name' || prop === 'device_id') {
          prop === 'name' && (formData[prop] = vm.currentInfo.name);
          prop === 'device_id' && (formData[prop] = vm.currentInfo.device_id);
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
