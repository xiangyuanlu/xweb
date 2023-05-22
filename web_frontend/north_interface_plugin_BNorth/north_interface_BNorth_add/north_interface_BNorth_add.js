"use strict";

require([
  "i18n!page/north_interface/nls/vars",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "../schema_components/index.js"
], function (vars, $, simpleDialog, AlertDialog, ajax, loading, schemaComponents) {
  var NEW_URL = "/api/v2/configs/xbroker/xnorth"; //新建或者修改北向的url
  var EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol="; // 导出点表
  var UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol="; // 上传点表
  Vue.use(ELEMENT);
  Vue.use(Vuex);
  var GET_LIST_URL = "/api/v2/configs/xbroker/xnorth:list"; // 获取北向平台实例出来子系统模块的配置list
  var ITEM_URL = "/api/v2/configs/xbroker/xnorth/"; // 单项配置的url
  const schemaButton = {
    data() {
      return {
        type: "button",
      };
    },
    props: ["props", "value"],
    template: `
        <div class="interface-param schema-button" style="padding-left: 0">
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
          <img
              :src="iconPath"
              width="20"
              height="20"
              referrerpolicy="no-referrer"
          />
          <span>{{props.text}}</span>
          </button>
          <span :class="exportDisabled ? 'exportDisabled' : 'exportFile'" @click="downloadFile" :style="textStyle">{{value}}</span>
        </div>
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
        if (this.props.exportAction?.availableBeforeCreate) {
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
            vm.getStatus(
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
                      simpleDialog.error("下载失败" + this.status);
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
                  simpleDialog.error("下载失败" + this.status);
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
          simpleDialog.error("文件类型错误");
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
                simpleDialog.success("上传成功");
                vm.uploadFaildFlag = false;
                _this.$emit("input", fileName + "\u200d");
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
  };

  const store = new Vuex.Store({
    state: {
      interfaceListId: "",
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
  var vm = new Vue({
    el: ".north_main",
    data: {
      tabList: {
        current: 0,
        list: [],
      },
      i18n: vars,
      configInfo: {}, //config_ui.json
      allInterfaceList: [], //所有的北向连接
      interfaceList: {
        current: 0,
        list: [],
      },
      interfaceListToggle: {
        current: 0,
        list: [{ id: "", protocol: "" }],
      },
      showGu: true,
      frameSrc: "",
      loadingInstance: new loading(),
      showDetailErrorBox: false,
      contentTitle: "",
      contentDetail: "",
      showMore: false,
      addInterfaceShow: true,
      snmpToggle: false,
      IEC61850Toggle: false,
      progressMsg: "",
      progressError: false, // 使用进度条的操作请求错误标记
      extraInfo: "", // 进度框里的额外信息
      formProps: {
        labelPosition: "right",
        labelWidth: "160px",
      }, // 表单的初始化样式属性
      currentFormData: {}, // 当前的表单绑定数据
      currentCustomRule: null, // 当前的表单绑定校验规则
      disabledButton: false,
      interfaceInfo: {
        // 标准北向的配置信息
        target: "",
        id: "",
        name: "",
        guid: "",
        breakPoint: 0,
        continueTime: 3,
        timingPush: 0,
        pushInterval: 15,
        isStandard: true,
      },
      info: {
        ID: "",
        payload: "",
        name: "-",
        template_uri: "xbroker/xnorth/xnorth_xbt",
      },
      fileName: "",
      isUpload: false,
      uploadNorthFile: null,
      uploadFaildFlag: false, // 上传自定义点表失败标志,
      interfacePayloadObj: {},
      interfaceOptionObj: {},
      changeFileFlag: false, // schemaButton上传文件的文件名改变
    },
    // 加载效果实例
    methods: {
      addNewInterface: function addNewInterface() {
        this.currentFormData = {};
        this.currentCustomRule = null;
        this.currentCustomRule = new Function(
          `return ${vm.tabList.list[vm.tabList.current].customRule}`
        )();
        this.disabledButton = true;
        this.setGuidDisabled(false);
        this.interfaceList.current = 99999999999;
        this.interfaceInfo.id = "";
        vm.info = {
          ID: "",
          payload: "",
          name: "-",
          template_uri: "xbroker/xnorth/xnorth_xbt",
        };
        // this.interfaceListToggle.current = 99999999999;
      },
      showAlertDialog: function showAlertDialog(
        text,
        contentStyle,
        _confirmFn,
        _cancelFn
      ) {
        if (contentStyle === undefined)
          contentStyle = { textAlign: "center", lineHeight: "92px" };

        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: text, //显示的提示信息，可以传入html字符串
          contentStyle: contentStyle,
          confirm: vars.confirm, //确认按钮文本默认确定
          cancel: vars.cancel, //取消按钮文本默认不展示
          confirmFn: function confirmFn() {
            if (typeof _confirmFn == "function") {
              _confirmFn();
            }
          },
          cancelFn: function cancelFn() {
            if (typeof _cancelFn == "function") {
              _cancelFn();
            }
          },
        });
      },
      /**
       * 获取正确的展示数据
       * @param arr 需要转换的数据
       * @returns {Array} 转换后的数据
       */
      formatJson: function formatJson(arr) {
        try {
          if (!arr || arr.length == 0) {
            return [];
          }
          var resultArr = [];
          arr.forEach(function (i) {
            var obj = JSON.parse(i.payload);
            var param = {};
            for (var k in obj) {
              param[k] = obj[k];
            }
            param.id = i.ID;
            resultArr.push(param);
          });
        } catch (e) {
          resultArr = [];
        }
        return resultArr;
      },
      showDetailError: function showDetailError() {
        this.showMore = !this.showMore;
      },
      renderDetailInfo: function renderDetailInfo(info) {
        this.showDetailErrorBox = true;
        this.contentTitle = info.main;
        this.contentDetail = info.more;
      },
      closeMoreBox: function closeMoreBox() {
        this.showDetailErrorBox = false;
      },
      setGuidDisabled: function setGuidDisabled(disable) {
        $(".fieldItem.__pathRoot_guid .el-input input").attr(
          "readonly",
          disable
        );
      },
      getConfigInfo: function getConfigInfo(vm) {
        return new Promise(function (resolve, reject) {
          $.ajax({
            url: "/api/v2/plugin/north/config",
            type: "GET",
            async: false,
            timeout: 3000,
            contentType: "*/*;charset=UTF-8",
            success: function success(json) {
              json.norths.forEach((item) => {
                for (let key in item.schema.properties) {
                  if (
                    item.schema.properties[key]["ui:widget"] === "schemaButton"
                  ) {
                    item.schema.properties[key]["ui:widget"] = schemaButton;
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
                      } else if (item.schema.properties[key].properties[k][
                        "ui:widget"
                      ].match(/^schema/)) {
                        item.schema.properties[key].properties[k][
                          "ui:widget"
                        ] = schemaComponents[item.schema.properties[key].properties[k]["ui:widget"]]
                      }
                    }
                  }
                }
              });
              //   resolve(json.norths);
              var jsonStr = {
                norths: [
                  {
                    "northName": "CTCBNorth",
                    "title": "电信B接口",
                    "protocolName": "ctcb",
                    "descrption": "广东电信B接口",
                    "detail": true,
                    "heatbeat": false,
                    "version": "1.0.0",
                    "leftModel": "list",
                    "schema": {
                        "properties": {
                            "name": {
                              "err:options": {
                                  "required": "不能为空"
                              },
                              "title": "系统名称",
                              "type": "string",
                              "default": "",
                              "ui:options": {
                                  "placeholder": "请输入系统名称"
                              }
                            },
                            "protocol": {
                                "default": "ctcb",
                                "ui:hidden": true,
                                "type": "string"
                            },
                            "registerIP": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SC注册机IP",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入IP"
                                }
                            },
                            "registerPort": {
                                "default": 8090,
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SC注册机端口",
                                "type": "number",
                                "ui:options": {
                                    "placeholder": "（0~65535）"
                                },
                                "minimum": 0,
                                "maximum": 65535
                            },
                            "registerName": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SC注册机用户名",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入用户名"
                                }
                            },
                            "registerPassword": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SC注册机密码",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入密码",
                                    "autocomplete": "new-password"
                                },
                            },
                            "SU_ID": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SU_ID",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入id"
                                }
                            },
                            "SU_IP": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SU_IP",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入IP"
                                }
                            },
                            "SU_port": {
                                "default": 8090,
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SU端口",
                                "type": "number",
                                "ui:options": {
                                    "placeholder": "（0~65535）"
                                },
                                "minimum": 0,
                                "maximum": 65535
                            },
                        },
                        "required": [
                            "name",
                            "protocol",
                            "registerIP",
                            "registerName",
                            "registerPassword",
                            "SU_ID",
                            "SU_IP",
                            "SU_outputTemplate"
                        ],
                        "type": "object",
                        "ui:order": [
                            "name",
                            "protocol",
                            "registerIP",
                            "registerPort",
                            "registerName",
                            "registerPassword",
                            "SU_ID",
                            "SU_IP",
                            "SU_port",
                            "SU_address"
                        ]
                    }
                }
                  // {
                  //   customRule:
                  //     '({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: "name",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return "不能为空字符";\n } else if (value.length > 32) {\n return "字符长度不能超过32位";\n }\n },\n },\n {\n rule: "port",\n validator(value, rootFormData) {\n if (\n Number(value) < 1 ||\n Number(value) > 65535 ||\n /\\D+/.test(value)\n ) {\n return "请输入1~65535之间的有效端口";\n }\n },\n },\n {\n rule: "readCommunityKey",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return "不能为空字符";\n }else if (value.length > 32) {\n return "字符长度不能超过32位";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return "不能为中文";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return "字符中间不能有空格";\n } else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:\'",<.>/?]).)+/.test(value)) {\n return "不能包含特殊字符";\n }\n },\n },\n {\n rule: "writeCommunityKey",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return "不能为空字符";\n }else if (value.length > 32) {\n return "字符长度不能超过32位";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return "不能为中文";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return "字符中间不能有空格";\n }else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:\'",<.>/?]).)+/.test(value)) {\n return "不能包含特殊字符";\n }\n },\n },\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n "[object RegExp]" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }',
                  //   leftModel: "toggle",
                  //   progressURI: "/api/v2/configs/xbroker/xnorth:progress",
                  //   progressAction: ["start"],
                  //   protocolName: "snmpProtocol",
                  //   schema: {
                  //     "properties": {
                  //       "SC_IP": {
                  //         "default": "",
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "SC注册机IP",
                  //         "type": "string",
                  //         "ui:options": {
                  //           "placeholder": "请输入IP",
                  //         },
                  //       },
                  //       "SC_port": {
                  //         "default": 161,
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "SC注册机端口",
                  //         "type": "number",
                  //         "ui:options": {
                  //           "placeholder": "（1~65535）",
                  //         },
                  //       },
                  //       "SC_username": {
                  //         "default": "",
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "SC注册机用户名",
                  //         "type": "string",
                  //         "ui:options": {
                  //           "placeholder": "请输入用户名",
                  //         },
                  //       },
                  //       "SC_password": {
                  //         "default": "",
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "SC注册机密码",
                  //         "type": "string",
                  //         "ui:options": {
                  //           "placeholder": "请输入密码",
                  //           "autocomplete": "new-password"
                  //         },
                  //         "ui:widget": schemaPasswordInput,
                  //       },
                  //       "SU_id": {
                  //         "default": "",
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "SUID",
                  //         "type": "string",
                  //         "ui:options": {
                  //           "placeholder": "请输入id",
                  //         },
                  //       },
                  //       "FSU_IP": {
                  //         "default": "",
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "FSUIP",
                  //         "type": "string",
                  //         "ui:options": {
                  //           "placeholder": "请输入IP",
                  //         },
                  //       },
                  //       "FSU_port": {
                  //         "default": 161,
                  //         "err:options": {
                  //           "required": "不能为空",
                  //         },
                  //         "title": "FSU端口",
                  //         "type": "number",
                  //         "ui:options": {
                  //           "placeholder": "（1~65535）",
                  //         },
                  //       },
                  //       "uploadWSDL_SC": {
                  //         "type": "object",
                  //         "properties": {
                  //           "uploadBtn": {
                  //             "default": "请先上传点表",
                  //             "ui:widget": schemaButton,
                  //             "type": "string",
                  //             "ui:options": {
                  //               "style": {
                  //                 "width": "100%",
                  //               },
                  //             },
                  //             "ui:props": {
                  //               "type": "upload",
                  //               "text": "上传",
                  //               "importAction": {
                  //                 "fileSuffix": [".xlsx", ".xls"],
                  //                 "url": "/api/v3/xboard/import",
                  //                 "method": "post",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                 },
                  //               },
                  //               "exportAction": {
                  //                 "primaryUploadText": "请先上传点表",
                  //                 "url": "/api/v3/xboard/export",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                   "option": "oidRule",
                  //                 },
                  //               },
                  //               "textStyle": {
                  //                 "display": "inline-flex",
                  //                 "height": "100%",
                  //                 "align-items": "center",
                  //                 "justify-content": "center",
                  //                 "border-radius": "5px",
                  //                 "margin-left": "5px",
                  //                 "padding": "10px",
                  //                 "background": "#EFF5F9",
                  //               },
                  //             },
                  //             "type": "string",
                  //           }
                  //         },
                  //         "title": "SC的WSDL文件：",
                  //       },
                  //       "uploadWSDL_SU": {
                  //         "title": "SU的WSDL文件：",
                  //         "type": "object",
                  //         "properties": {
                  //           "uploadBtn": {
                  //             "default": "请先上传点表",
                  //             "ui:widget": schemaButton,
                  //             "type": "string",
                  //             "ui:options": {
                  //               "style": {
                  //                 "width": "100%",
                  //               },
                  //             },
                  //             "ui:props": {
                  //               "type": "upload",
                  //               "text": "上传",
                  //               "importAction": {
                  //                 "fileSuffix": [".xlsx", ".xls"],
                  //                 "url": "/api/v3/xboard/import",
                  //                 "method": "post",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                 },
                  //               },
                  //               "exportAction": {
                  //                 "primaryUploadText": "请先上传点表",
                  //                 "url": "/api/v3/xboard/export",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                   "option": "oidRule",
                  //                 },
                  //               },
                  //               "textStyle": {
                  //                 "display": "inline-flex",
                  //                 "height": "100%",
                  //                 "align-items": "center",
                  //                 "justify-content": "center",
                  //                 "border-radius": "5px",
                  //                 "margin-left": "5px",
                  //                 "padding": "10px",
                  //                 "background": "#EFF5F9",
                  //               },
                  //             },
                  //             "type": "string",
                  //           }
                  //         },
                  //       },
                  //       "upload_config": {
                  //         "title": "配置文件：",
                  //         "type": "object",
                  //         "properties": {
                  //           "uploadBtn": {
                  //             "default": "请先上传点表",
                  //             "ui:widget": schemaButton,
                  //             "type": "string",
                  //             "ui:options": {
                  //               "style": {
                  //                 "width": "100%",
                  //               },
                  //             },
                  //             "ui:props": {
                  //               "type": "upload",
                  //               "text": "上传",
                  //               "importAction": {
                  //                 "fileSuffix": [".xlsx", ".xls"],
                  //                 "url": "/api/v3/xboard/import",
                  //                 "method": "post",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                 },
                  //               },
                  //               "exportAction": {
                  //                 "primaryUploadText": "请先上传点表",
                  //                 "url": "/api/v3/xboard/export",
                  //                 "param_const": {
                  //                   "app": "xnorth",
                  //                 },
                  //                 "param_variable": {
                  //                   "protocol": "protocol",
                  //                   "option": "oidRule",
                  //                 },
                  //               },
                  //               "textStyle": {
                  //                 "display": "inline-flex",
                  //                 "height": "100%",
                  //                 "align-items": "center",
                  //                 "justify-content": "center",
                  //                 "border-radius": "5px",
                  //                 "margin-left": "5px",
                  //                 "padding": "10px",
                  //                 "background": "#EFF5F9",
                  //               },
                  //             },
                  //             "type": "string",
                  //           }
                  //         },
                  //       },
                  //     },
                  //     "required": ["SC_IP", "SC_port", "SC_username", "SC_password", "SU_id", "FSU_IP", "FSU_port"],
                  //     "type": "object",
                  //     "ui:order": [
                  //       "SC_IP",
                  //       "SC_port",
                  //       "SC_username",
                  //       "SC_password",
                  //       "SU_id",
                  //       "FSU_IP",
                  //       "FSU_port",
                  //       "uploadWSDL_SC",
                  //       "uploadWSDL_SU",
                  //       "upload_config"
                  //     ],
                  //   },
                  //   "northName": "SnmpNorth",
                  //   "title": "SNMP北向",
                  //   "detail": true,
                  //   "version": "1.0.6",
                  // },
                ],
              };
              resolve(jsonStr.norths);
            },
            error: function error(error) {
              simpleDialog.error("获取config失败");
            },
          });
        });
      },
      /**
       * 显示进度条
       * @params progressUrl {String} - 进度的url
       */
      getStatus: function getStatus(progressUrl) {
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
      },
      formMountedFun: function formMountedFun(formRef, data) {
        // id = getQueryString("id");
        // ip = getQueryString("ip");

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
      },
      confirmSave: function confirmSave() {
        if (vm.disabledButtonStyle) {
          return;
        }
        if ($(".formItemErrorBox").length > 0) {
          return;
        }
        if (vm.uploadFaildFlag) {
          return;
        }
        if (vm.info.ID) {
          saveInterfaceInfo(vm.info.ID);
        } else {
          saveInterfaceInfo();
        }
      },
      uploadNorth: function uploadNorth() {
        this.isUpload = true;
      },
      changeFile: function changeFile(event) {
        if (event.currentTarget.files.length > 0) {
          this.fileName = $("#uploadFile").val();
          this.uploadNorthFile = event.currentTarget.files[0];
        } else {
          this.fileName = "";
          this.uploadNorthFile = null;
          $("#uploadFile").val("");
        }
      },
      upgradeConfirm: function upgradeConfirm() {
        let _this = this;
        if (!$("#uploadFile").val()) {
          return;
        }
        if (!$("#uploadFile").val().match(/.tar$/i)) {
          simpleDialog.warning("不支持的文件类型");
          return;
        }
        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: "导入插件包需要重启采集模块，确认导入？", //显示的提示信息，可以传入html字符串
          confirm: vars.confirm, //确认按钮文本默认确定
          cancel: vars.cancel, //取消按钮文本默认不展示
          confirmFn: function confirmFn() {
            vm.loadingInstance.init();
            let reader = new FileReader();
            reader.readAsArrayBuffer(vm.uploadNorthFile);
            reader.onloadend = function (e) {
              $.ajax({
                url: "/api/v2/plugin/north/import",
                type: "post",
                contentType: "application/octet-stream",
                data: e.target.result,
                async: true,
                processData: false,
                success: function success(res) {
                  if (res.error_code === "00") {
                    vm.loadingInstance.stopLoading();
                    vm.closeUploadDialog();
                    simpleDialog.showBox({
                      boxType: "ok",
                      time: 3000,
                      text: res.error_msg,
                    });
                    setTimeout(() => {
                      vm.loadingInstance.init();
                      $(".ui-loading .loading-cube-grid")
                        .append(`<div class="extraLoadingText">
                        <span>等待采集模块重启</span>
                          <span class="msg-dots">
                              <li>.</li>
                              <li>.</li>
                              <li>.</li>
                          </span>
                      </div>`);
                      getAliveStatus();
                    }, 3000);
                    function getAliveStatus() {
                      $.ajax({
                        url: "/api/v3/xboard/keep_alive",
                        type: "get",
                        contentType: "*/*;chartset=UTF-8",
                        async: true,
                        processData: false,
                        success: function success(res) {
                          vm.loadingInstance.stopLoading();
                          location.replace(location.href);
                        },
                        error: function error() {
                          setTimeout(() => {
                            getAliveStatus();
                          }, 1000);
                        },
                      });
                    }
                  } else {
                    vm.loadingInstance.stopLoading();
                    simpleDialog.error(res.error_msg);
                  }
                },
                error: function error(error) {
                  vm.loadingInstance.stopLoading();
                  simpleDialog.error("上传失败");
                  vm.uploadFaildFlag = true;
                },
              });
            };
          },
        });
      },
      closeUploadDialog: function closeUploadDialog() {
        $("#uploadFile").val("");
        this.fileName = "";
        this.isUpload = false;
      },
      backHandler: function backHandler() {
        window.location.href = "../north_interface_BNorth/north_interface_BNorth.html";
      },
    },
    computed: {
      watchTabListCurrent: function () {
        return this.tabList.current;
      },
      disabledButtonStyle: function () {
        return !(this.currentFormData?.name && !this.disabledButton);
      },
      disabledUploadConfirmButtonStyle: function () {
        return !this.fileName;
      },
      interfaceListId: function () {
        return this.interfaceList.list;
      },
    },
    watch: {
      watchTabListCurrent: function (newVal, oldVal) {
        this.currentCustomRule = new Function(
          `return ${vm.tabList.list[vm.tabList.current].customRule}`
        )();
      },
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
    created: function created() {
      var _this = this;
      this.getConfigInfo(this).then(function (data) {
        vm.tabList.list = data;
        _this.currentCustomRule = new Function(
          `return ${_this.tabList.list[_this.tabList.current].customRule}`
        )();
        // getInterface()
        //   .then(function (data) {
        //     data = _this.formatJson(data);
        //     vm.interfaceList.list = data;
        //   })
        //   ["catch"](function (error) {
        //     getCatch(error);
        //   });
      });
    },
    mounted: function mounted() {
      this.$nextTick(function () {
        $(".north_main .tab-right").on("input", "input", function (e) {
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

  /**
   * 获得捕获异常的处理
   * @param error
   */
  function getCatch(error) {
    if (error.message == "timeout") {
      simpleDialog.showBox({
        boxType: "error",
        time: 2000,
        text: vars.timeout,
      });
    } else {
      simpleDialog.showBox({
        boxType: "error",
        time: 2000,
        text: vars.searchFail,
      });
    }
  }

  //根据method的值（1/2）得到连接,返回查询结果
  function getInterface() {
    return new Promise(function (resolve, reject) {
      $.ajax({
        url:
          GET_LIST_URL +
          "?northor=" +
          vm.tabList.list[vm.tabList.current].northName,
        type: "GET",
        contentType: "*/*;charset=UTF-8",
        async: true,
        processData: false,
        timeout: 10000,
        success: function success(data) {
          if (data) {
            resolve(data.configs);
          }
          if (data.configs.length >= 5) {
            vm.addInterfaceShow = false;
          }
        },
        error: function error(_error, textStatus) {
          if (textStatus == "timeout") {
            reject(new Error("timeout"));
          } else {
            reject(new Error("fail"));
          }
        },
      });
    });
  }

  function getInterfaceSnmp() {
    return new Promise(function (resolve, reject) {
      vm.interfacePayloadObj = {};
      vm.interfaceOptionObj = {};
      $.ajax({
        url:
          GET_LIST_URL +
          "?northor=" +
          vm.tabList.list[vm.tabList.current].northName,
        type: "GET",
        contentType: "*/*;charset=UTF-8",
        async: true,
        processData: false,
        timeout: 10000,
        success: function success(data) {
          if (data.configs[0] && data.error_code === "00") {
            var payload = data.configs[0].payload;
            var payloadObj = JSON.parse(payload);
            var optionObj = JSON.parse(payloadObj.option);
            vm.interfacePayloadObj = payloadObj;
            vm.interfaceOptionObj = optionObj;
            vm.interfaceList.list[0].id = data.configs[0].ID;
            vm.interfaceList.list[0].protocol = payloadObj.protocol;

            for (let dataKey in payloadObj) {
              Object.keys(
                vm.tabList.list[vm.tabList.current].schema.properties
              ).forEach((key) => {
                if (
                  vm.tabList.list[vm.tabList.current].schema.properties[key][
                    "properties"
                  ]
                ) {
                  if (
                    vm.tabList.list[vm.tabList.current].schema.properties[
                      key
                    ].hasOwnProperty(dataKey)
                  ) {
                    vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                  }
                } else {
                  if (
                    vm.tabList.list[
                      vm.tabList.current
                    ].schema.properties.hasOwnProperty(dataKey)
                  ) {
                    vm.currentFormData[dataKey] = payloadObj[dataKey];
                  }
                }
              });
            }
            for (let dataKey in optionObj) {
              Object.keys(
                vm.tabList.list[vm.tabList.current].schema.properties
              ).forEach((key) => {
                if (
                  vm.tabList.list[vm.tabList.current].schema.properties[key][
                    "properties"
                  ]
                ) {
                  if (
                    vm.tabList.list[vm.tabList.current].schema.properties[
                      key
                    ].hasOwnProperty(dataKey)
                  ) {
                    vm.currentFormData[key][dataKey] = optionObj[dataKey];
                  }
                } else {
                  if (
                    vm.tabList.list[
                      vm.tabList.current
                    ].schema.properties.hasOwnProperty(dataKey)
                  ) {
                    vm.currentFormData[dataKey] = optionObj[dataKey];
                  }
                }
              });
            }
            resolve(payloadObj);
          }
        },
        error: function error(_error, textStatus) {
          if (textStatus == "timeout") {
            reject(new Error("timeout"));
          } else {
            reject(new Error("fail"));
          }
        },
      });
    });
  }

  function getInterfaceInfo(id, vm) {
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
          for (let dataKey in payloadObj) {
            Object.keys(
              vm.tabList.list[vm.tabList.current].schema.properties
            ).forEach((key) => {
              if (
                vm.tabList.list[vm.tabList.current].schema.properties[key][
                  "properties"
                ]
              ) {
                if (
                  vm.tabList.list[vm.tabList.current].schema.properties[key][
                    "properties"
                  ].hasOwnProperty(dataKey)
                ) {
                  vm.currentFormData[key][dataKey] = getTypeValueFromSchema(
                    vm.tabList.list[vm.tabList.current].schema.properties[key][
                      "properties"
                    ][dataKey].type,
                    payloadObj[dataKey]
                  );
                  if (dataKey == "breakPoint" || dataKey === "timingPush") {
                    vm.currentFormData[key][dataKey] = Boolean(
                      vm.currentFormData[key][dataKey]
                    );
                  }
                }
              } else {
                if (
                  vm.tabList.list[
                    vm.tabList.current
                  ].schema.properties.hasOwnProperty(dataKey)
                ) {
                  vm.currentFormData[dataKey] = getTypeValueFromSchema(
                    vm.tabList.list[vm.tabList.current].schema.properties[
                      dataKey
                    ].type,
                    payloadObj[dataKey]
                  );
                  if (dataKey == "breakPoint" || dataKey === "timingPush") {
                    vm.currentFormData[dataKey] = Boolean(
                      vm.currentFormData[dataKey]
                    );
                  }
                }
              }
              vm.interfaceInfo[dataKey] = payloadObj[dataKey];
            });
          }
          for (let dataKey in optionObj) {
            Object.keys(
              vm.tabList.list[vm.tabList.current].schema.properties
            ).forEach((key) => {
              if (
                vm.tabList.list[vm.tabList.current].schema.properties[key][
                  "properties"
                ]
              ) {
                if (
                  vm.tabList.list[vm.tabList.current].schema.properties[
                    key
                  ].hasOwnProperty(dataKey)
                ) {
                  vm.currentFormData[key][dataKey] = optionObj[dataKey];
                }
              } else {
                if (
                  vm.tabList.list[
                    vm.tabList.current
                  ].schema.properties.hasOwnProperty(dataKey)
                ) {
                  vm.currentFormData[dataKey] = optionObj[dataKey];
                }
              }
            });
          }

          vm.disabledButton = true;
          vm.setGuidDisabled(true);
        }
      },
      error: function error(_error) {
        simpleDialog.showBox({
          boxType: "error",
          time: 2000,
          text: vars.getFail,
        });
      },
    });
  }

  //保存北向连接配置信息
  function saveInterfaceInfo(listId) {
    const updateProgress = vm.tabList.list[
      vm.tabList.current
    ]?.progressAction?.includes("update");
    const createProgress = vm.tabList.list[
      vm.tabList.current
    ]?.progressAction?.includes("create");
    vm.disabledButton = true;
    if (vm.tabList.list[vm.tabList.current]?.leftModel === "list") {
      if ((listId && !updateProgress) || (!listId && !createProgress)) {
        vm.loadingInstance.init();
      }
      //遍历已经存在的北向连接信息，如果ip地址和系统名称均相同的连接已经存在，则不能新建
      var interfaceLists = vm.interfaceList.list;
      for (var i = 0; i < interfaceLists.length; i++) {
        // 不输入端口号时，后端会默认一个端口号，所以只输入 ip 也要检测是否已存在
        if (
          i != vm.interfaceList.current &&
          ((interfaceLists[i].target == vm.currentFormData.target &&
            vm.currentFormData.target.indexOf(":") > -1) ||
            (vm.currentFormData.target.indexOf(":") === -1 &&
              interfaceLists[i].target.indexOf(vm.currentFormData.target) > -1))
        ) {
          vm.loadingInstance.stopLoading();
          simpleDialog.showBox({
            boxType: "error",
            time: 2000,
            text: vars.saveConfigFail,
          });
          return;
        }
      }
      var data = getParam();
      $.ajax({
        url: listId
          ? ITEM_URL + listId
          : ITEM_URL.slice(0, ITEM_URL.length - 1),
        type: listId ? "PATCH" : "POST",
        contentType: "*/*;charset=UTF-8",
        data: JSON.stringify(data),
        async: true,
        processData: false,
        success: function success(data) {
          if (data && data.error_code == "00") {
            if (listId) {
              simpleDialog.showBox({
                boxType: "ok",
                time: 3000,
                text: vars.saveSuccess,
              });
            } else {
              simpleDialog.success(vars.addSuccess);
            }
            const progressUrl =
              vm.tabList.list[vm.tabList.current].progressURI +
              "?protocol=" +
              vm.currentFormData.protocol +
              "&option=" +
              (listId ? "update" : "create");
            if ((updateProgress && listId) || (createProgress && !listId)) {
              vm.getStatus(progressUrl).then((ok) => {
                if (ok) {
                  // getInterfaceInfo(data.ID, vm);
                  const { error_code, error_msg, ...realData } = data;
                  vm.info = realData;
                  vm.interfaceInfo.id = data.ID;
                  // let config = JSON.parse(data.payload);
                  let payloadObj = JSON.parse(data.payload);
                  let optionObj = JSON.parse(payloadObj.option || "{}");

                  for (let dataKey in payloadObj) {
                    Object.keys(
                      vm.tabList.list[vm.tabList.current].schema.properties
                    ).forEach((key) => {
                      if (
                        vm.tabList.list[vm.tabList.current].schema.properties[
                          key
                        ]["properties"]
                      ) {
                        if (
                          vm.tabList.list[vm.tabList.current].schema.properties[
                            key
                          ].hasOwnProperty(dataKey)
                        ) {
                          vm.currentFormData[key][dataKey] =
                            payloadObj[dataKey];
                        }
                      } else {
                        if (
                          vm.tabList.list[
                            vm.tabList.current
                          ].schema.properties.hasOwnProperty(dataKey)
                        ) {
                          vm.currentFormData[dataKey] = payloadObj[dataKey];
                        }
                      }
                      vm.interfaceInfo[dataKey] = payloadObj[dataKey];
                    });
                  }
                  for (let dataKey in optionObj) {
                    Object.keys(
                      vm.tabList.list[vm.tabList.current].schema.properties
                    ).forEach((key) => {
                      if (
                        vm.tabList.list[vm.tabList.current].schema.properties[
                          key
                        ]["properties"]
                      ) {
                        if (
                          vm.tabList.list[vm.tabList.current].schema.properties[
                            key
                          ].hasOwnProperty(dataKey)
                        ) {
                          vm.currentFormData[key][dataKey] = optionObj[dataKey];
                        }
                      } else {
                        if (
                          vm.tabList.list[
                            vm.tabList.current
                          ].schema.properties.hasOwnProperty(dataKey)
                        ) {
                          vm.currentFormData[dataKey] = optionObj[dataKey];
                        }
                      }
                    });
                  }
                  if (listId) {
                    vm.interfaceList.list.splice(
                      vm.interfaceList.current,
                      1,
                      JSON.parse(JSON.stringify(vm.interfaceInfo))
                    );
                  } else {
                    vm.interfaceList.list.push(
                      JSON.parse(JSON.stringify(vm.interfaceInfo))
                    );
                    vm.interfaceList.current = vm.interfaceList.list.length - 1;
                  }
                  if (vm.interfaceList.list.length >= 5) {
                    vm.addInterfaceShow = false;
                  } else {
                    vm.addInterfaceShow = true;
                  }
                  vm.disabledButton = true;
                  vm.setGuidDisabled(true);
                }
              });
            } else {
              // getInterfaceInfo(data.ID, vm);
              const { error_code, error_msg, ...realData } = data;
              vm.info = realData;
              vm.interfaceInfo.id = data.ID;
              // let config = JSON.parse(data.payload);
              let payloadObj = JSON.parse(data.payload);
              let optionObj = JSON.parse(payloadObj.option || "{}");

              for (let dataKey in payloadObj) {
                Object.keys(
                  vm.tabList.list[vm.tabList.current].schema.properties
                ).forEach((key) => {
                  if (
                    vm.tabList.list[vm.tabList.current].schema.properties[key][
                      "properties"
                    ]
                  ) {
                    if (
                      vm.tabList.list[vm.tabList.current].schema.properties[
                        key
                      ].hasOwnProperty(dataKey)
                    ) {
                      vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                    }
                  } else {
                    if (
                      vm.tabList.list[
                        vm.tabList.current
                      ].schema.properties.hasOwnProperty(dataKey)
                    ) {
                      vm.currentFormData[dataKey] = payloadObj[dataKey];
                    }
                  }
                  vm.interfaceInfo[dataKey] = payloadObj[dataKey];
                });
              }
              for (let dataKey in optionObj) {
                Object.keys(
                  vm.tabList.list[vm.tabList.current].schema.properties
                ).forEach((key) => {
                  if (
                    vm.tabList.list[vm.tabList.current].schema.properties[key][
                      "properties"
                    ]
                  ) {
                    if (
                      vm.tabList.list[vm.tabList.current].schema.properties[
                        key
                      ].hasOwnProperty(dataKey)
                    ) {
                      vm.currentFormData[key][dataKey] = optionObj[dataKey];
                    }
                  } else {
                    if (
                      vm.tabList.list[
                        vm.tabList.current
                      ].schema.properties.hasOwnProperty(dataKey)
                    ) {
                      vm.currentFormData[dataKey] = optionObj[dataKey];
                    }
                  }
                });
              }
              if (listId) {
                vm.interfaceList.list.splice(
                  vm.interfaceList.current,
                  1,
                  JSON.parse(JSON.stringify(vm.interfaceInfo))
                );
              } else {
                vm.interfaceList.list.push(
                  JSON.parse(JSON.stringify(vm.interfaceInfo))
                );
                vm.interfaceList.current = vm.interfaceList.list.length - 1;
              }
              if (vm.interfaceList.list.length >= 5) {
                vm.addInterfaceShow = false;
              } else {
                vm.addInterfaceShow = true;
              }
              vm.disabledButton = true;
              vm.setGuidDisabled(true);
            }
          } else {
            vm.renderDetailInfo({
              main: vars.addFail + "  " + vars.reason + ": " + data.error_msg,
              more: data.error,
            });
            vm.setGuidDisabled(false);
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
            text: listId ? vars.saveFail : vars.addFail,
          });
        },
      });
    } else {
      try {
        if (
          (vm.interfaceList.list[0]?.id && !updateProgress) ||
          (!vm.interfaceList.list[0]?.id && !createProgress)
        ) {
          vm.loadingInstance.init();
        }
        var data = getParam();
        $.ajax({
          url: NEW_URL,
          type: "POST",
          contentType: "*/*;charset=UTF-8",
          data: JSON.stringify(data),
          async: true,
          processData: false,
          success: function success(data) {
            if (data && data.error_code == "00") {
              //   const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
              //  + "?protocol=" + vm.currentFormData.protocol
              //  + "&option=" + (vm.interfaceList.list[0]?.id ? 'update' : 'create');
              //   if (updateProgress && vm.interfaceList.list[0]?.id || createProgress && !vm.interfaceList.list[0]?.id) {
              //     vm.getStatus(progressUrl).then(ok => {
              //       if(ok) {
              //         var payload = data.payload;
              //         var payloadObj = JSON.parse(payload);
              //         var optionObj = JSON.parse(payloadObj.option);
              //         // vm.interfaceList.list[0].id = data.ID;
              //         var firstObj = vm.interfaceList.list[0];
              //         firstObj.id = data.ID;
              //         firstObj.protocol = payloadObj.protocol;
              //         vm.$set(vm.interfaceList.list, 0, firstObj);
              //         // vm.currentFormData.name = payloadObj.name;
              //         // vm.currentFormData.protocol = payloadObj.protocol;
              //         // vm.currentFormData.port = optionObj.port + "";
              //         // vm.currentFormData.readCommunityKey = optionObj.readCommunityKey;
              //         // vm.currentFormData.writeCommunityKey = optionObj.writeCommunityKey;
              //         // vm.currentFormData.oidRule = optionObj.oidRule;
              //         for(let dataKey in payloadObj) {
              //           Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              //             if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
              //               if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
              //                 vm.currentFormData[key][dataKey] = payloadObj[dataKey];
              //               }
              //             } else {
              //               if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
              //                 vm.currentFormData[dataKey] = payloadObj[dataKey];
              //               }
              //             }
              //           })
              //         }
              //         for(let dataKey in optionObj) {
              //           Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              //             if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
              //               if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
              //                 vm.currentFormData[key][dataKey] = optionObj[dataKey];
              //               }
              //             } else {
              //               if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
              //                 vm.currentFormData[dataKey] = optionObj[dataKey];
              //               }
              //             }
              //           })
              //         }
              //         simpleDialog.success("保存成功");
              //         $('.interface-param button').attr('style', '');
              //         vm.disabledButton = true;
              //         vm.changeFileFlag = false;
              //       } else {
              //         simpleDialog.showBox({
              //           boxType: "error",
              //           time: 2000,
              //           text: "保存失败：" + data.error_msg,
              //         });
              //         vm.disabledButton = false;
              //       }
              //     })
              //   } else {
              //     var payload = data.payload;
              //     var payloadObj = JSON.parse(payload);
              //     var optionObj = JSON.parse(payloadObj.option);
              //     // vm.interfaceList.list[0].id = data.ID;
              //     // vm.interfaceList.list[0].protocol = payloadObj.protocol;
              //     var firstObj = vm.interfaceList.list[0];
              //     firstObj.id = data.ID;
              //     firstObj.protocol = payloadObj.protocol;
              //     vm.$set(vm.interfaceList.list, 0, firstObj);
              //     for(let dataKey in payloadObj) {
              //       Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              //         if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
              //           if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
              //             vm.currentFormData[key][dataKey] = payloadObj[dataKey];
              //           }
              //         } else {
              //           if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
              //             vm.currentFormData[dataKey] = payloadObj[dataKey];
              //           }
              //         }
              //       })
              //     }
              //     for(let dataKey in optionObj) {
              //       Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              //         if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
              //           if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
              //             vm.currentFormData[key][dataKey] = optionObj[dataKey];
              //           }
              //         } else {
              //           if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
              //             vm.currentFormData[dataKey] = optionObj[dataKey];
              //           }
              //         }
              //       })
              //     }
              //     simpleDialog.success("保存成功");
              //     $('.interface-param button').attr('style', '');
              //     vm.disabledButton = true;
              //     vm.changeFileFlag = false;
              //   }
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
      } catch (error) {
        console.log(error);
        vm.loadingInstance.stopLoading();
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
      Object.keys(
        vm.tabList.list[vm.tabList.current].schema.properties
      ).forEach((key) => {
        if (
          vm.tabList.list[vm.tabList.current].schema.properties[key][
            "properties"
          ]
        ) {
          if (
            vm.tabList.list[vm.tabList.current].schema.properties[key][
              "properties"
            ].hasOwnProperty(dataKey)
          ) {
            param[dataKey] = getTypeValueFromSchema(
              typeof payloadObj[dataKey],
              param[dataKey]
            );
            if (dataKey == "breakPoint" || dataKey === "timingPush") {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        } else {
          if (
            vm.tabList.list[
              vm.tabList.current
            ].schema.properties.hasOwnProperty(dataKey)
          ) {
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
      Object.keys(
        vm.tabList.list[vm.tabList.current].schema.properties
      ).forEach((key) => {
        if (
          vm.tabList.list[vm.tabList.current].schema.properties[key][
            "properties"
          ]
        ) {
          if (
            vm.tabList.list[vm.tabList.current].schema.properties[
              key
            ].hasOwnProperty(dataKey)
          ) {
            param[key][dataKey] = getTypeValueFromSchema(
              typeof optionObj[dataKey],
              param[key][dataKey]
            );
          }
        } else {
          if (
            vm.tabList.list[
              vm.tabList.current
            ].schema.properties.hasOwnProperty(dataKey)
          ) {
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
      id:
        vm.tabList.list[vm.tabList.current].leftModel === "list"
          ? vm.interfaceInfo.id
          : vm.interfaceList.list[0]?.id,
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
    if (vm.tabList.list[vm.tabList.current].leftModel === "toggle") {
      snmpObj.enable = true;
    }
    vm.info.payload = JSON.stringify(snmpObj);
    return vm.info || {};
  }
  /**
   * 获取从schema中配置的类型转换后的值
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

  window.showAlertDialog = function showAlertDialog(option) {
    AlertDialog.boardBox(option);
  };
  window.vm = vm;
});
