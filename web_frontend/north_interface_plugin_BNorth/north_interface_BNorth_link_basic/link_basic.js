"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading"
], function ($, simpleDialog, alertDialog, ajax, loading) {
  Vue.use(ELEMENT);
  const schemaPasswordInput = {
    // 要解决改变输入框类型时输入框会被vue2清空内容的窘境
    data() {
      return {
        inputVal: "",
        inputType: "password",
      };
    },
    props: ["props", "value"],
    template: `<el-input ref="input1" v-model="inputVal" :type="inputType" v-bind="$attrs" v-on="$listeners">       
            <i slot="suffix" v-if="showIcon" class="el-input__icon fa" :class="eyeIcon" @click="changeType"></i>
        </el-input>`,
    computed: {
      eyeIcon() {
        return this.inputType === "password" ? "fa-eye-slash" : "fa-eye";
      },
      showIcon() {
        return this.inputVal && this.inputVal.length > 0;
      }
    },
    methods: {
      changeType(e) {
        this.$nextTick(() => {
          this.inputType = this.inputType === "password" ? "text" : "password";
          // this.$refs.input1.focus(); // 无效？？
        });
      },
    },
  };
  let vm = new Vue({
    el: "#app",
    data: {
      currentFormData: {},
      schema: {
        "type": "object",
        "properties": {
          "service_protocol": {
            "title": "服务协议",
            "type": "object",
            "required": [],
            "properties": {
              "protocol_type": {
                "title": "接口名称",
                "type": "string",
                "enum": ["0", "1"],
                "enumNames": ["广东电信", "湖南电信"],
                "default": "0",
                "ui:options": {
                  "disabled": true
                }
              }
            },
          },
          "sc_info": {
            "title": "SC信息",
            "type": "object",
            "required": [],
            "properties": {
              "ip": {
                "title": "SC注册机IP",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "port": {
                "title": "SC注册机端口",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "name": {
                "title": "SC注册机用户名",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "password": {
                "title": "SC注册机密码",
                "type": "string",
                "default": "",
                "ui:options": {
                    "autocomplete": "new-password"
                },
                "ui:widget": schemaPasswordInput,
                "ui:emptyValue": "",
              },
              "collector_ip": {
                "title": "SC采集机IP",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "collector_port": {
                "title": "SC采集机端口",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "requestAddr_suffix": {
                "title": "SC请求地址后缀",
                "type": "string",
                "default": "service/SCservice",
                "ui:emptyValue": "",
              }
            },
            "ui:order": ["ip", "port", "name", "password", "collector_ip", "collector_port", "requestAddr_suffix"]
          },
          "su_info": {
            "title": "SU信息",
            "type": "object",
            "required": [],
            "properties": {
              "id": {
                "title": "SUID",
                "type": "string",
                "default": "column",
                "ui:emptyValue": "",
              },
              "FSU_IP": {
                "title": "FSU_IP",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_PORT": {
                "title": "FSU端口",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_MANUFACTURER_NAME": {
                "title": "FSU的制造商名称",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_MODE": {
                "title": "FSU的型号",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_HARDWARE_VERSION": {
                "title": "FSU的硬件版本号",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_softWARE_VERSION": {
                "title": "FSU的软件版本号",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "FSU_requestAddr_suffix": {
                "title": "FSU请求地址后缀",
                "type": "string",
                "default": "service/FSUservice",
                "ui:emptyValue": "",
              }
            }
          },
          "FTP_info": {
            "title": "FTP信息",
            "type": "object",
            "required": [],
            "properties": {
              "ip": {
                "title": "FTP服务器IP",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "username": {
                "title": "FTP用户名称",
                "type": "string",
                "default": "",
                "ui:emptyValue": "",
              },
              "password": {
                "title": "FTP服务器密码",
                "type": "string",
                "default": "",
                "ui:widget": schemaPasswordInput,
                "ui:emptyValue": "",
              }
            }
          },
          "access_control_list": {
            "title": "访问控制名单",
            "type": "object",
            "required": [],
            "properties": {
              "white_list": {
                "title": "白名单",
                "type": "string",
                "default": "0.0.0.0",
                "ui:emptyValue": "",
                "ui:options": {
                  "disabled": true,
                  "width": "100%",
                  "type": "textarea",
                  "resize": "none",
                  "autosize": true,
                  "fieldClass": {
                    "fullWidthTextArea": true
                  }
                }
              }
            },
          },
          "SC_WSDL": {
            "title": "SC的WSDL文件",
            "type": "object",
            "properties": {
              "SC_WSDL": {
                "title": "",
                "type": "string",
                "default": "<soapenv:Envelope xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\" xmlns:soapenv=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:scs=\"http://SCService.chinatelecom.com\">\n  <soapenv:Header/>\n  <soapenv:Body>\n    <scs:invoke soapenv:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\n      <xmlData xsi:type=\"soapenc:string\" xmlns:soapenc=\"http://schemas.xmlsoap.org/soap/encoding/\">?</xmlData>\n    </scs:invoke>\n </soapenv:Body>\n</soapenv:Envelope>",
                "ui:options": {
                  "width": "100%",
                  "type": "textarea",
                  "resize": "none",
                  "autosize": true,
                  "fieldClass": {
                    "fullWidthTextArea": true
                  }
                }
              }
            }
          },
          "SU_WSDL": {
            "title": "SU的WSDL文件",
            "type": "object",
            "properties": {
              "SC_WSDL": {
                "title": "",
                "type": "string",
                "default": "<soapenv:Envelope xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\" xmlns:soapenv=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:scs=\"http://SCService.chinatelecom.com\">\n  <soapenv:Header/>\n  <soapenv:Body>\n    <scs:invoke soapenv:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\n      <xmlData xsi:type=\"soapenc:string\" xmlns:soapenc=\"http://schemas.xmlsoap.org/soap/encoding/\">?</xmlData>\n    </scs:invoke>\n </soapenv:Body>\n</soapenv:Envelope>",
                "ui:options": {
                  "width": "100%",
                  "type": "textarea",
                  "resize": "none",
                  "autosize": true,
                  "fieldClass": {
                    "fullWidthTextArea": true
                  }
                }
              }
            }
          }
        }
      },
      formProps: {
        labelPosition: "right",
        labelWidth: "148px",
        labelSuffix: "：",
      },
      saveDisabled: false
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
    },
    created() {},
    mounted() {
    },
  });
  window.vm = vm;
});
