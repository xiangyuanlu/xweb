"use strict";

require([
  "i18n!page/north_interface/nls/vars",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading"
], function (vars, $, simpleDialog, AlertDialog, ajax, loading) {
  function getProductInfo() {
    var x_product = "";
    $.ajax({
      url: ctx + "/api/v2/system/info/env.js",
      type: "GET",
      async: false,
      timeout: 3000,
      contentType: "*/*;charset=UTF-8",
      success: function success(info) {
        x_product = info.match(/PRODUCT:'(.+)',/);
        if (x_product && x_product.length > 1) {
          x_product = x_product[1];
        } else {
          x_product = "gu";
        }
      },
      error: function error(json, textStatus) {
        x_product = "gu";
      },
    });
    return x_product;
  }
  var Product = getProductInfo();
  var NEW_URL = "/api/v2/configs/xbroker/xnorth"; //新建或者修改北向的url
  var EXPORT_URL = "/api/v3/xboard/export?app=xnorth&protocol="; // 导出点表
  var UPLOAD_URL = "/api/v3/xboard/import?app=xnorth&protocol="; // 上传点表
  Vue.use(ELEMENT);
  Vue.use(Vuex);
  var GET_LIST_URL = "/api/v2/configs/xbroker/xnorth:list"; // 获取北向平台实例出来子系统模块的配置list
  var ITEM_URL = "/api/v2/configs/xbroker/xnorth/"; // 单项配置的url
  let schemaButton = {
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
      acceptFileSuffix: function() {
        return this.props.importAction.fileSuffix.join(',') || ""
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
        if (!this.isUpload && this.props.exportAction?.availableBeforeCreate || this.isUpload && this.props.importAction?.availableBeforeCreate) {
          return this.buttonStyle
        } else {
          return store.state.interfaceListId
            ? this.buttonStyle
            : "cursor: not-allowed;" + this.buttonStyle;
        }
      },
      // 上传按钮旁边的下载文件功能
      exportDisabled: function exportDisabled() {
        if (this.props.exportAction?.availableBeforeCreate) {
          return false
        } else {
          if (!store.state.interfaceListId || this.props.exportAction.primaryName === this.value || (!store.state.disabledButtonStyle && store.state.changeFileFlag)) {
            return true
          } else {
            return false
          }
        }
      },
      buttonStyle: function buttonStyle() {
        let s = [];
        for(let i in this.props.buttonStyle) {
          s.push(i + ':' + this.props.buttonStyle[i])
        }
        return s.join(';');
      },
      textStyle: function textStyle() {
        let s = [];
        for(let i in this.props.textStyle) {
          s.push(i + ':' + this.props.textStyle[i])
        }
        return s.join(';');
      }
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
          return
        }
        if (this.props.exportAction.availableBeforeCreate || vm.interfaceList.list[0].id) {
          let _this = this;
          let schemaUrlParams = '?';
          if(_this.props.exportAction.param_const) {
            Object.keys(_this.props.exportAction.param_const).forEach(key => {
              const keyVal = key + '=' + _this.props.exportAction.param_const[key] + '&';
              schemaUrlParams += keyVal;
            })
          }
          if (_this.props.exportAction.param_variable) {
            Object.keys(_this.props.exportAction.param_variable).forEach(key => {
              const keyVal = key + '=' + vm.currentFormData[_this.props.exportAction.param_variable[key]] + '&';
              schemaUrlParams += keyVal;
            })
          }
          if ( typeof(this.props.exportAction.withProcess) === 'boolean' && this.props.exportAction.withProcess) {
            vm.getStatus(
              _this.props.exportAction.url + ":progress" + schemaUrlParams.slice(0,-1)
            ).then(function (data) {
              if (data) {
                //下载点表文件
                vm.progressError = false;
                var url = _this.props.exportAction.url + schemaUrlParams.slice(0,-1);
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
              var url = _this.props.exportAction.url + schemaUrlParams.slice(0,-1);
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
        if (this.props.importAction.availableBeforeCreate || vm.interfaceList.list[0].id) {
          this.$refs.upload_file.click();
          this.$refs.upload_file.value = null;
        }
      },
      fileChange: function fileChange(e) {
        const fileName = e.target.files[0].name;
        let reg = new RegExp('('+this.props.importAction.fileSuffix.join('|') + ')' + '$', 'i');
        if (!reg.test(fileName)) {
          simpleDialog.error('文件类型错误');
          return
        }
        let _this = this;
        let schemaUrlParams = '?';
        if(_this.props.importAction.param_const) {
          Object.keys(_this.props.importAction.param_const).forEach(key => {
            const keyVal = key + '=' + _this.props.importAction.param_const[key] + '&';
            schemaUrlParams += keyVal;
          })
        }
        if (_this.props.importAction.param_variable) {
          Object.keys(_this.props.importAction.param_variable).forEach(key => {
            const keyVal = key + '=' + vm.currentFormData[_this.props.importAction.param_variable[key]] + '&';
            schemaUrlParams += keyVal;
          })
        }
        vm.loadingInstance.init();
        var reader = new FileReader();
        reader.readAsArrayBuffer(e.target.files[0]);
        reader.onloadend = function (e) {
          $.ajax({
            url: _this.props.importAction.url + schemaUrlParams.slice(0,-1),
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
                _this.$emit("input", fileName + '\u200d');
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
      interfaceListId: '',
      disabledButtonStyle: false,
      changeFileFlag: false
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
      }
    },
    getters: {
      interfaceListId: state => state.interfaceListId
    }
  });
  var vm = new Vue({
    el: ".north_main",
    components: {
      schemaButton,
    },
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
      extraInfo: '', // 进度框里的额外信息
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
      //切换tab事件
      toTab: function toTab(index) {
        // console.log(index);
        let _this = this;
        this.currentFormData = {};
        this.currentCustomRule = null;
        this.disabledButton = true;
        this.tabList.current = index;
        this.addInterfaceShow = this.tabList.list[this.tabList.current]?.leftModel === 'list';
        this.snmpToggle = false;
        this.interfaceList.list = [];
        this.interfaceList.current = 0;
        this.interfaceInfo.id = ""
        this.info = {
          ID: "",
          payload: "",
          name: "-",
          template_uri: "xbroker/xnorth/xnorth_xbt",
        };
        if (this.tabList.list[this.tabList.current].leftModel === "list") {
          getInterface()
            .then(function (data) {
              data = _this.formatJson(data);
              vm.interfaceList.list = data;
              vm.interfaceList.list.forEach(function (i, index) {
                vm.updateItemStatus(i.id, index);
              });
              if (
                _this.interfaceList.list[0]?.id
              ) {
                getInterfaceInfo(_this.interfaceList.list[0]?.id, _this);
                _this.disabledButton = true;
              }
            })
            ["catch"](function (error) {
              getCatch(error);
              setFrameSrc([], index);
            });
        } else if (
          this.tabList.list[this.tabList.current].leftModel === "toggle"
        ) {
          this.interfaceList.list.push({});
          // tab进入snmp
          getInterfaceSnmp()
            .then(function (data) {
              vm.snmpToggle = data.enable;
              vm.showGu = false;
              // setFrameSrc(data, index);
            })
            ["catch"](function (error) {
              getCatch(error);
              setFrameSrc([], index);
            });
        } else {
          setFrameSrc([], index);
        }
      },
      checkInterface: function checkInterface(index) {
        this.info = {
          ID: "",
          payload: "",
          name: "-",
          template_uri: "xbroker/xnorth/xnorth_xbt",
        };
        this.interfaceList.current = index;
        if (
          this.interfaceList.list[index]?.id &&
          this.tabList.list[this.tabList.current].leftModel === "list"
        ) {
          getInterfaceInfo(this.interfaceList.list[index]?.id, this);
          this.disabledButton = true;
        }
      },
      checkInterfaceSnmp: function checkInterfaceSnmp(index) {
        this.interfaceListToggle.current = index;
      },
      enableSnmp: function enableSnmp(snmpToggle) {
        if (vm.interfaceList.list[0]?.id) {
          var enable = !snmpToggle;
          var payload = JSON.stringify({
            id: vm.interfaceList.list[0].id,
            protocol: vm.interfaceList.list[0].protocol,
          });
          var data = {
            enable,
            payload,
          };
          // schema是否配置了开启和关闭的进度动作
          const startProgress = vm.tabList.list[vm.tabList.current]?.progressAction?.includes('start');
          const closeProgress = vm.tabList.list[vm.tabList.current]?.progressAction?.includes('close');
          if (!startProgress && enable || !closeProgress && snmpToggle) {
            vm.loadingInstance.init();
          }
          vm.progressError = false;
          if (enable) {
            // 开启snmp先业务再进度条
            $.ajax({
              url: "/api/v2/configs/xbroker/xnorth/status",
              type: "post",
              contentType: "*/*;charset=UTF-8",
              async: true,
              processData: false,
              data: JSON.stringify(data),
              success: function success(json) {
                if (json.error_code === "00") {
                  const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
                  + "?protocol=" + vm.currentFormData.protocol
                  + "&option=start";
                  if (startProgress) {
                    vm.getStatus(progressUrl).then(ok => {
                      vm.loadingInstance.stopLoading();
                    }).catch(function(err) {
                      vm.loadingInstance.stopLoading();
                    })
                  } else {
                    setTimeout(function () {
                      simpleDialog.success(vars.enableSuccess);
                      vm.loadingInstance.stopLoading();
                    }, 1000);
                  }
                } else {
                  simpleDialog.error(json.error_msg);
                  vm.loadingInstance.stopLoading();
                }
                // vm.disabledButton = true;
              },
              error: function error(error) {
                vm.progressError = true;
                vm.snmpToggle = false;
                simpleDialog.error(vars.enableFail);
                // vm.disabledButton = true;
                vm.loadingInstance.stopLoading();
              },
            });
          } else {
            $.ajax({
              url: "/api/v2/configs/xbroker/xnorth/status",
              type: "post",
              contentType: "*/*;charset=UTF-8",
              async: true,
              processData: false,
              data: JSON.stringify(data),
              success: function success(json) {
                if (json.error_code === "00") {
                  const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
                  + "?protocol=" + vm.currentFormData.protocol
                  + "&option=close";
                  if (closeProgress) {
                    vm.getStatus(progressUrl).then(ok => {
                      vm.loadingInstance.stopLoading();
                    }).catch(error => {
                      vm.loadingInstance.stopLoading();
                    })
                  } else {
                    setTimeout(function () {
                      simpleDialog.success(vars.closeEnable);
                      vm.loadingInstance.stopLoading();
                    }, 1000);
                  }
                } else {
                  simpleDialog.error(json.error_msg);
                  vm.loadingInstance.stopLoading();
                }
              },
              error: function error(error) {
                vm.snmpToggle = true;
                simpleDialog.error(vars.closeEnableFail);
                vm.loadingInstance.stopLoading();
              },
            });
          }
        }
      },
      deleteInterface: function deleteInterface(id, ip) {
        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: vars.sureToDeleteThisConfig, //显示的提示信息，可以传入html字符串
          confirm: vars.confirm, //确认按钮文本默认确定
          cancel: vars.cancel, //取消按钮文本默认不展示
          confirmFn: function confirmFn() {
            _deleteInterface(id, ip);
          },
        });
      },
      addNewInterface: function addNewInterface() {
        this.currentFormData = {};
        this.currentCustomRule = null;
        this.currentCustomRule = new Function(
          `return ${vm.tabList.list[vm.tabList.current].customRule}`
        )();
        this.disabledButton = true;
        this.setGuidDisabled(false);
        this.interfaceList.current = 99999999999;
        this.interfaceInfo.id = '';
        vm.info = {
          ID: "",
          payload: "",
          name: "-",
          template_uri: "xbroker/xnorth/xnorth_xbt",
        };
        // this.interfaceListToggle.current = 99999999999;
      },
      relink: function relink(data) {
        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: vars.sureRelink, //显示的提示信息，可以传入html字符串
          confirm: vars.confirm, //确认按钮文本默认确定
          cancel: vars.cancel, //取消按钮文本默认不展示
          confirmFn: function confirmFn() {
            var param = data.param;
            var id = data.id;
            let url = "/api/v2/configs/xbroker/xnorth/" + id + ":refresh";
            ajax
              .post(url, {
                id: data.guid,
              })
              .then(function (res) {
                if (res.error_code == "00") {
                  simpleDialog.success(vars.relinkS);
                }
              })
              ["catch"](function (err) {
                simpleDialog.error(vars.relinkF);
              });
          },
        });
      },
      updateStatus: function updateStatus() {
        // var type = this.showGu ? '2' : '3';
        getInterface().then(function (data) {
          vm.interfaceList.list = vm.formatJson(data);
          vm.interfaceList.list.forEach(function (i, index) {
            vm.updateItemStatus(i.id, index);
          });
        });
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
      updateItemStatus: function updateItemStatus(id, index) {
        var _this = this;
        ajax
          .get(ITEM_URL + id + ":check")
          .then(function (json) {
            if (!json.code || json.code == 0) {
              if (json.status) {
                var item = JSON.parse(
                  JSON.stringify(_this.interfaceList.list[index])
                );
                item.status = json.status.toLowerCase();
                _this.$set(_this.interfaceList.list, index, item);
                // _this.interfaceList.list.$set(index, item);
              }
            }
          })
          .catch(function (err) {});
      },
      setGuidDisabled: function setGuidDisabled(disable) {
        $('.fieldItem.__pathRoot_guid .el-input input').attr('readonly', disable);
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
              // for(let i = 0;i<4;i++) {
              //   json.norths.push({
              //     "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"target\",\n validator(value, rootFormData) {\n if (!/^((25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))\\.){3}(25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))(?:[]|\\:([0-9]|[1-9]\\d{1,3}|[1-5]\\d{4}|6[0-5]{2}[0-3][0-5]))?$/.test(value)) {\n return \"请输入有效ip\";\n }\n },\n },\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[~`!@$%\\^&*=+{}\\[\\]:;\"\"<>,\\?|\\/\\\\]+$/.test(value)) {\n return \"不能包含特殊字符\"\n }\n },\n },\n {\n rule: \"guid\",\n validator(value, rootFormData) {\n if (value.length > 64) {\n return \"字符长度不能超过64位\";\n }\n },\n }\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
              //     "title": "其它list北向" + i,
              //     "detail": true,
              //     "northName": "otherListNorth" + i,
              //     "heatbeat": true,
              //     "leftModel": "list",
              //     "protocolName": "otherListProtocol" + i,
              //     "version": "未知版本" + i,
              //     "schema": {
              //         "properties": {
              //             "protocol": {
              //                 "type": "string",
              //                 "default": "otherListProtocol" + i,
              //                 "ui:hidden": true
              //             },
              //             "continueTimeObj": {
              //                 "properties": {
              //                     "breakPoint": {
              //                         "default": false,
              //                         "type": "boolean",
              //                         "ui:options": {
              //                             "label": "开启",
              //                             "width": "15%"
              //                         },
              //                         "ui:widget": "el-checkbox"
              //                     },
              //                     "continueTime": {
              //                         "default": 3,
              //                         "enum": [0.500000, 1, 3, 5, 7],
              //                         "enumNames": ["12小时", "1天", "3天", "5天", "7天"],
              //                         "title": "续传时间",
              //                         "type": "number",
              //                         "ui:options": {
              //                             "width": "85%"
              //                         },
              //                         "ui:widget": "SelectWidget"
              //                     }
              //                 },
              //                 "title": "断点续传：",
              //                 "type": "object",
              //                 "ui:order": ["breakPoint", "continueTime"]
              //             },
              //             "guid": {
              //                 "title": "系统标识",
              //                 "type": "string",
              //                 "default": "",
              //                 "ui:options": {
              //                     "placeholder": "请输入系统标识，不填则自动生成"
              //                 }
              //             },
              //             "isStandard": {
              //                 "default": true,
              //                 "title": "标准协议",
              //                 "type": "boolean",
              //                 "ui:options": {
              //                     "label": "开启"
              //                 },
              //                 "ui:widget": "el-checkbox"
              //             },
              //             "name": {
              //                 "err:options": {
              //                     "required": "不能为空"
              //                 },
              //                 "title": "系统名称",
              //                 "type": "string",
              //                 "default": "",
              //                 "ui:options": {
              //                     "placeholder": "请输入系统名称"
              //                 }
              //             },
              //             "pushIntervalObj": {
              //                 "properties": {
              //                     "pushInterval": {
              //                         "default": 15,
              //                         "enum": [5, 10, 15, 20],
              //                         "enumNames": ["5分钟", "10分钟", "15分钟", "20分钟"],
              //                         "title": "推送间隔",
              //                         "type": "number",
              //                         "ui:options": {
              //                             "width": "85%"
              //                         },
              //                         "ui:widget": "SelectWidget"
              //                     },
              //                     "timingPush": {
              //                         "default": false,
              //                         "type": "boolean",
              //                         "ui:options": {
              //                             "label": "开启",
              //                             "width": "15%"
              //                         },
              //                         "ui:widget": "el-checkbox"
              //                     }
              //                 },
              //                 "title": "定时推送：",
              //                 "type": "object",
              //                 "ui:order": ["timingPush", "pushInterval"]
              //             },
              //             "target": {
              //                 "err:options": {
              //                     "required": "不能为空"
              //                 },
              //                 "title": "北向地址",
              //                 "type": "string",
              //                 "default": "",
              //                 "ui:options": {
              //                     "placeholder": "请输入上层地址（IP：端口），如：192.168.1.10:9001"
              //                 }
              //             }
              //         },
              //         "required": ["target", "name"],
              //         "type": "object",
              //         "ui:order": ["protocol", "target", "name", "guid", "continueTimeObj", "pushIntervalObj", "isStandard"]
              //     }
              //   });
              // }
              json.norths.forEach(item =>  {
                for (let key in item.schema.properties) {
                  if (item.schema.properties[key]["ui:widget"] === 'schemaButton') {
                    item.schema.properties[key]["ui:widget"] = schemaButton;
                  }
                  if (item.schema.properties[key].properties) {
                    for (let k in item.schema.properties[key].properties) {
                      if (item.schema.properties[key].properties[k]["ui:widget"] === 'schemaButton') {
                        item.schema.properties[key].properties[k]["ui:widget"] = schemaButton;
                      }
                    }
                  }
                }
              })
              // resolve(json.norths);
              var jsonStr = {
                "norths": [{
                    "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"target\",\n validator(value, rootFormData) {\n if (!/^((25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))\\.){3}(25[0-5]|2[0-4]\\d|((1\\d{2})|([1-9]?\\d)))(?:[]|\\:([1-9]|[1-9]\\d|[1-9]\\d{2}|[1-9]\\d{3}|[1-5]\\d{4}|6[0-4]\\d{2}|655[0-2]\\d|6553[0-5]))?$/.test(value)) {\n return \"请输入有效ip\";\n }\n },\n },\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[~`!@$%\\^&*=+{}\\[\\]:;\"\"<>,\\?|\\/\\\\]+$/.test(value)) {\n return \"不能包含特殊字符\"\n }\n },\n },\n {\n rule: \"guid\",\n validator(value, rootFormData) {\n if (value.length > 64) {\n return \"字符长度不能超过64位\";\n }\n },\n }\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
                    "title": "标准北向",
                    "detail": false,
                    "northName": "MqttNorth",
                    "heatbeat": true,
                    "leftModel": "list",
                    "protocolName": "mqttProtocol",
                    "schema": {
                        "properties": {
                            "protocol": {
                                "type": "string",
                                "default": "mqtt",
                                "ui:hidden": true
                            },
                            "continueTimeObj": {
                                "properties": {
                                    "breakPoint": {
                                        "default": false,
                                        "type": "boolean",
                                        "ui:options": {
                                            "label": "开启",
                                            "width": "15%"
                                        },
                                        "ui:widget": "el-checkbox"
                                    },
                                    "continueTime": {
                                        "default": 3,
                                        "enum": [0.500000, 1, 3, 5, 7],
                                        "enumNames": ["12小时", "1天", "3天", "5天", "7天"],
                                        "title": "续传时间",
                                        "type": "number",
                                        "ui:options": {
                                            "width": "85%"
                                        },
                                        "ui:widget": "SelectWidget"
                                    }
                                },
                                "title": "断点续传：",
                                "type": "object",
                                "ui:order": ["breakPoint", "continueTime"]
                            },
                            "guid": {
                                "title": "系统标识",
                                "type": "string",
                                "default": "",
                                "ui:options": {
                                    "placeholder": "请输入系统标识，不填则自动生成"
                                }
                            },
                            "isStandard": {
                                "default": true,
                                "title": "标准协议",
                                "type": "boolean",
                                "ui:options": {
                                    "label": "开启"
                                },
                                "ui:widget": "el-checkbox"
                            },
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
                            "pushIntervalObj": {
                                "properties": {
                                    "pushInterval": {
                                        "default": 15,
                                        "enum": [5, 10, 15, 20],
                                        "enumNames": ["5分钟", "10分钟", "15分钟", "20分钟"],
                                        "title": "推送间隔",
                                        "type": "number",
                                        "ui:options": {
                                            "width": "85%"
                                        },
                                        "ui:widget": "SelectWidget"
                                    },
                                    "timingPush": {
                                        "default": false,
                                        "type": "boolean",
                                        "ui:options": {
                                            "label": "开启",
                                            "width": "15%"
                                        },
                                        "ui:widget": "el-checkbox"
                                    }
                                },
                                "title": "定时推送：",
                                "type": "object",
                                "ui:order": ["timingPush", "pushInterval"]
                            },
                            "target": {
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "北向地址",
                                "type": "string",
                                "default": "",
                                "ui:options": {
                                    "placeholder": "请输入上层地址（IP：端口），如：192.168.1.10:9001"
                                }
                            }
                        },
                        "required": ["target", "name"],
                        "type": "object",
                        "ui:order": ["protocol", "target", "name", "guid", "continueTimeObj", "pushIntervalObj", "isStandard"]
                    }
                }, {
                    "customRule": "({ field, value, rootFormData, callback }) => {\n const rules = [\n {\n rule: \"name\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n } else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n }\n },\n },\n {\n rule: \"port\",\n validator(value, rootFormData) {\n if (\n Number(value) < 1 ||\n Number(value) > 65535 ||\n /\\D+/.test(value)\n ) {\n return \"请输入1~65535之间的有效端口\";\n }\n },\n },\n {\n rule: \"readCommunityKey\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n }else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return \"不能为中文\";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return \"字符中间不能有空格\";\n } else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:'\",<.>/?]).)+/.test(value)) {\n return \"不能包含特殊字符\";\n }\n },\n },\n {\n rule: \"writeCommunityKey\",\n validator(value, rootFormData) {\n if (/^[ ]+$/.test(value)) {\n return \"不能为空字符\";\n }else if (value.length > 32) {\n return \"字符长度不能超过32位\";\n } else if (/[\\u4e00-\\u9fa5]+/.test(value)) {\n return \"不能为中文\";\n } else if (/\\S[\\s]+\\S/g.test(value)) {\n return \"字符中间不能有空格\";\n }else if (/((?![\\s\\w、`~!@#$%\\^\\&\\*\\(\\)-_=+\\|\\[\\{\\}\\];:'\",<.>/?]).)+/.test(value)) {\n return \"不能包含特殊字符\";\n }\n },\n },\n ];\n for (const ruleItem of rules) {\n if (\n (String(ruleItem.rule) === ruleItem.rule &&\n ruleItem.rule === field) ||\n (Object.prototype.toString.call(ruleItem.rule) ===\n \"[object RegExp]\" &&\n ruleItem.rule.test(field))\n ) {\n const error = ruleItem.validator(value, rootFormData);\n if (error) return callback(error);\n }\n }\n return callback();\n }",
                    "leftModel": "toggle",
                    "progressURI": "/api/v2/configs/xbroker/xnorth:progress",
                    "progressAction": ["start"],
                    "protocolName": "snmpProtocol",
                    "schema": {
                        "properties": {
                            "name": {
                                "default": "",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "系统名称",
                                "type": "string",
                                "ui:options": {
                                    "placeholder": "请输入系统名称"
                                }
                            },
                            "oidRule": {
                                "default": 1,
                                "enum": [1, -1],
                                "enumNames": ["默认OID", "自定义OID"],
                                "title": "OID规则",
                                "type": "number",
                                "ui:widget": "RadioWidget"
                            },
                            "port": {
                                "default": 161,
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SNMP端口",
                                "type": "number",
                                "ui:options": {
                                    "placeholder": "（1~65535）"
                                }
                            },
                            "protocol": {
                                "default": "snmpV2",
                                "enum": ["snmpV1", "snmpV2"],
                                "enumNames": ["v1", "v2c"],
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "SNMP版本",
                                "type": "string"
                            },
                            "readCommunityKey": {
                                "default": "public",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "读团体名",
                                "type": "string"
                            },
                            "writeCommunityKey": {
                                "default": "private",
                                "err:options": {
                                    "required": "不能为空"
                                },
                                "title": "写团体名",
                                "type": "string"
                            },
                            "downloadButton": {
                                "title": "点表文件下载",
                                "type": "string",
                                "ui:widget": schemaButton,
                                "ui:props": {
                                    "type": "download",
                                    "text": "下载",
                                    "exportAction": {
                                      "fileName": "metric_map.xlsx",
                                      "url": "/api/v3/xboard/export",
                                      "method": "get",
                                      "param_const": {
                                          "app": "xnorth"
                                      },
                                      "param_variable": {
                                        "protocol": "protocol",
                                        "option": "oidRule"
                                      },
                                      "withProcess": true
                                    },
                                },
                                "ui:hidden": "{{rootFormData.oidRule === -1}}"
                            },
                            "uploadTable": {
                                "title": "点表文件上传",
                                "default": "请先上传点表",
                                "ui:widget": schemaButton,
                                "type": "string",
                                "ui:options": {
                                  "style": {
                                    "width": "100%"
                                  }
                                },
                                "ui:props": {
                                  "type": "upload",
                                  "text": "上传上传",
                                  "importAction": {
                                    "fileSuffix": [".xlsx",".xls"],
                                    "url": "/api/v3/xboard/import",
                                    "method": "post",
                                    "param_const": {
                                        "app": "xnorth",
                                    },
                                    "param_variable": {
                                      "protocol": "protocol",
                                    },
                                  },
                                  "exportAction": {
                                    "primaryUploadText": "请先上传点表",
                                    "url": "/api/v3/xboard/export",
                                    "param_const": {
                                      "app": "xnorth"
                                    },
                                    "param_variable": {
                                      "protocol": "protocol",
                                      "option": "oidRule"
                                    },
                                  },
                                  "textStyle": {
                                    "display": "inline-flex",
                                    "height": "100%",
                                    "align-items": "center",
                                    "justify-content": "center",
                                    "border-radius": "5px",
                                    "margin-left": "5px",
                                    "padding": "10px",
                                    "background": "#EFF5F9"
                                  },
                                },
                                "type": "string",
                                "ui:hidden": "{{rootFormData.oidRule === 1}}"
                            },
                            // "test": {
                            //   "default": "清锋侠快上传点表",
                            //   "ui:widget": schemaButton,
                            //   "type": "string",
                            //   "ui:props": {
                            //     "type": "upload",
                            //     "text": "上传test",
                            //     "fileSuffix": [".xlsx",".xls"],
                            //     "url": "/api/v3/xboard/import",
                            //     "method": "post",
                            //     "param_const": {
                            //         "app": "xnorth",
                            //         "protocol": "snmp"
                            //     },
                            //     "textStyle": {
                            //       "margin-left": "5px",
                            //       "background": "rgba(240,240,240,0.8)"
                            //     }
                            //   },
                            //   "title": "测试测试"
                            // }
                              // "properties": {
                              //   "uploadButton": {
                              //       "type": "string",
                              //       "ui:options": {
                              //         "fieldStyle": {
                              //           "width": "200px"
                              //         } 
                              //       },
                              //       "ui:widget": schemaButton,
                              //       "ui:props": {
                              //           "type": "upload",
                              //           "text": "上传上传上传上传",
                              //           "fileSuffix": [".xlsx",".xls"],
                              //           "url": "/api/v3/xboard/import",
                              //           "method": "post",
                              //           "param_const": {
                              //               "app": "xnorth",
                              //               "protocol": "snmp"
                              //           },
                              //           "buttonStyle": {
                              //             "width": "200px",
                              //             "color": "#ccc"
                              //           }
                              //       }
                              //   },
                              //   "uploadFileName": {
                              //     "default": "请先上传点表",
                              //     "type": "string",
                              //     "ui:options": {
                              //       "readonly": true,
                              //       "fieldStyle": {
                              //         "flex": "7"
                              //       },
                              //       "class": {
                              //         "noBorder": true
                              //       }
                              //     }
                              //   }
                              // },
                              
                              // "ui:order": ["uploadButton","uploadFileName"]
                        },
                        "required": ["name", "protocol", "port", "readCommunityKey", "writeCommunityKey"],
                        "type": "object",
                        "ui:order": ["name", "protocol", "port", "readCommunityKey", "writeCommunityKey", "oidRule", "downloadButton", "uploadTable", "test"]
                    },
                    "northName": "SnmpNorth",
                    "title": "SNMP北向",
                    "detail": true,
                    "version": "1.0.6"
                }, {
                  "customRule": "",
                  "leftModel": "other",
                  "title": "广东电信B接口",
                  "protocolName": "guangdongdianxinB",
                  "schema": {},
                  "northName": "BNorth",
                  "detail": false,
                  "version": "0.0.1",
                  "url": ""
                },  {
                  "customRule": "",
                  "leftModel": "other",
                  "title": "浙江电信B接口",
                  "protocolName": "guangdongdianxinB",
                  "schema": {},
                  "northName": "BNorth",
                  "detail": false,
                  "version": "0.0.1"
                }, {
                  "customRule": "",
                  "leftModel": "other",
                  "title": "国网电信B接口",
                  "protocolName": "guangdongdianxinB",
                  "schema": {},
                  "northName": "BNorth",
                  "detail": false,
                  "version": "0.0.1"
                }]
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
        document.querySelectorAll(".el-input-number span[role=button]").forEach(item => {
          item.addEventListener("click", function() {
            vm.disabledButton = false;
            vm.uploadFaildFlag = false;
          })
        });
      },
      downloadOID: function downloadOID() {
        if (vm.interfaceList.list[0].id) {
          vm.getStatus(
            "/api/v3/xboard/export:progress?app=xnorth&protocol=" +
              vm.interfaceList.list[0].protocol +
              "&table=" +
              (+vm.currentFormData.oidRule === 1 ? "default" : "diy")
          ).then(function (data) {
            if (data) {
              //下载点表文件
              // parent.vm.loadingInstance.init();
              vm.progressError = false;
              var url =
                EXPORT_URL +
                vm.interfaceList.list[0].protocol +
                "&table=" +
                (+vm.currentFormData.oidRule === 1 ? "default" : "diy");
              var xhr = new XMLHttpRequest();
              xhr.open("GET", url, true);
              // xhr.timeout = 10000;
              // xhr.ontimeout = function () {
              //     simpleDialog.error(vars.timeout);
              //     parent.vm.loadingInstance.stopLoading();
              // };
              xhr.responseType = "blob";
              xhr.onload = function () {
                if (this.readyState === 4) {
                  if (this.status === 200) {
                    var blob = this.response;
                    const blobUrl = window.URL.createObjectURL(blob);
                    var filename = "metric_map.xlsx";
                    const a = document.createElement("a");
                    a.href = blobUrl;
                    a.style.display = "none";
                    a.setAttribute("download", filename);
                    document.body.appendChild(a);
                    a.click();
                    a.remove();
                    // parent.vm.loadingInstance.stopLoading();
                  } else {
                    vm.progressError = true;
                    simpleDialog.error("下载失败" + this.status);
                    // parent.vm.loadingInstance.stopLoading();
                  }
                }
              };
              xhr.send();
            }
          });
        }
      },
      uploadOID: function uploadOID() {
        // console.log(this.$els.upload_oid);
        this.$refs.upload_oid.click();
        this.$refs.upload_oid.value = null;
      },
      fileChange: function fileChange(e) {
        vm.loadingInstance.init();
        this.interfaceInfo.uploadFile = e.target.files[0];
        var reader = new FileReader();
        reader.readAsArrayBuffer(e.target.files[0]);
        reader.onloadend = function (e) {
          $.ajax({
            url: UPLOAD_URL + vm.interfaceList.list[0].protocol,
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
      handleCommand: function handleCommand(index) {
        this.toTab(index);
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
          return
        }
        if (!$("#uploadFile").val().match(/.tar$/i)) {
          simpleDialog.warning('不支持的文件类型');
          return
        }
        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: '导入插件包需要重启采集模块，确认导入？', //显示的提示信息，可以传入html字符串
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
                    })
                    setTimeout(() => {
                      vm.loadingInstance.init();
                      $('.ui-loading .loading-cube-grid').append(`<div class="extraLoadingText">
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
                          },1000);
                        }
                      })
                    }
                    // let seconds = 10;
                    // let timer = null;
                    // vm.progressMsg = '导入插件包之后，采集需重启';
                    // vm.extraInfo = seconds + '秒后自动刷新页面';
                    // $("#showProcessDetail .extraInfo").show();
                    // $("#showProcessDetail .detail-bar").hide();
                    // $("#showProcessDetail").show();
                    // countDown();
                    // function countDown() {
                    //   timer && clearTimeout(timer);
                    //   timer = setTimeout(() => {
                    //     if(seconds < 2) {
                    //       location.replace(location.href);
                    //       clearTimeout(timer);
                    //     }
                    //     seconds--;
                    //     vm.extraInfo = seconds + '秒后自动刷新页面';
                    //     countDown();
                    //   }, 1000);
                    // }
                  } else {
                    vm.loadingInstance.stopLoading();
                    simpleDialog.error(res.error_msg);
                  }
                },
                error: function error(error) {
                  vm.loadingInstance.stopLoading();
                  simpleDialog.error("上传失败");
                  vm.uploadFaildFlag = true;
                }
              })
            }
            // $("#form1 ").ajaxSubmit({
            //   url: "/api/v2/plugin/north/import",
            //   type: "post",
            //   contentType: "multipart/form-data",
            //   data: $('#form1').formSerialize(),
            //   async: true,
            //   dataType: "json",
            //   processData: false,
            //   success: function success(res) {
            //     if (res.error_code === "00") {
            //       vm.closeUploadDialog();
            //       vm.loadingInstance.stopLoading();
            //       let seconds = 5;
            //       let timer = null;
            //       vm.progressMsg = '导入插件包之后，采集需重启';
            //       vm.extraInfo = seconds + '秒后自动刷新页面';
            //       $("#showProcessDetail .extraInfo").show();
            //       $("#showProcessDetail .detail-bar").hide();
            //       $("#showProcessDetail").show();
            //       countDown();
            //       function countDown() {
            //         timer && clearTimeout(timer);
            //         timer = setTimeout(() => {
            //           if(seconds < 2) {
            //             location.replace(location.href);
            //             clearTimeout(timer);
            //           }
            //           seconds--;
            //           vm.extraInfo = seconds + '秒后自动刷新页面';
            //           countDown();
            //         }, 1000);
            //       }
            //     } else {
            //       vm.loadingInstance.stopLoading();
            //       simpleDialog.error(res.error_msg);
            //     }
            //   },
            //   error: function error(error) {
            //     vm.loadingInstance.stopLoading();
            //     simpleDialog.error("上传失败");
            //     vm.uploadFaildFlag = true;
            //   },
            // })
          },
        });
      },
      closeUploadDialog: function closeUploadDialog() {
        $("#uploadFile").val("");
        this.fileName = "";
        this.isUpload = false;
      },
      deleteNorth: function deleteNorth(name) {
        let _this = this;
        AlertDialog.confirmBox({
          title: vars.notify, //配置title内容，默认值为：确认框
          detail: '删除插件将会重启采集模块，确认删除？', //显示的提示信息，可以传入html字符串
          confirm: vars.confirm, //确认按钮文本默认确定
          cancel: vars.cancel, //取消按钮文本默认不展示
          confirmFn: function confirmFn() {
            $.ajax({
              url: '/api/v2/plugin/north/delete?name=' + name,
              type: "DELETE",
              contentType: "application/x-www-form-urlencoded",
              async: true,
              dataType: 'json',
              processData: false,
              success: function success(res) {
                if (res.error_code === "00") {
                  simpleDialog.success("删除成功");
                  // _this.getConfigInfo(_this).then(function (data) {
                  //   _this.tabList.list = data;
                  //   _this.currentCustomRule = new Function(
                  //     `return ${_this.tabList.list[_this.tabList.current].customRule}`
                  //   )();
                  // })
                  vm.loadingInstance.stopLoading();
                  let seconds = 10;
                  let timer = null;
                  vm.progressMsg = '删除插件包之后，采集需重启';
                  vm.extraInfo = seconds + '秒后自动刷新页面';
                  $("#showProcessDetail .extraInfo").show();
                  $("#showProcessDetail .detail-bar").hide();
                  $("#showProcessDetail").show();
                  countDown();
                  function countDown() {
                    timer && clearTimeout(timer);
                    timer = setTimeout(() => {
                      if(seconds < 2) {
                        location.replace(location.href);
                        clearTimeout(timer);
                      }
                      seconds--;
                      vm.extraInfo = seconds + '秒后自动刷新页面';
                      countDown();
                    }, 1000);
                  }
                } else {
                  simpleDialog.error(res.error_msg);
                }
              },
              error: function error(error) {
                vm.loadingInstance.stopLoading();
                simpleDialog.error('删除失败' + error);
              }
            })
          },
        });
      },
      openNorthDetail: function openNorthDetail(north) {
        AlertDialog.confirmBox({
          title: '详情',
          detail: `<ul  style="width: fit-content;height: 100%;line-height: 100px;text-align: left;margin: 0 auto;display: flex;flex-direction: column;justify-content: center;">
                    <li style="height: 20px;line-height: 1;">北向名称：${north.title}</li>
                    <li style="height: 20px;line-height: 1;">协议：${north.protocolName}</li>
                    <li style="height: 20px;line-height: 1;">版本：${north.version}</li>
                  </ul>`,
          confirm: vars.confirm,
        })
      }
    },
    computed: {
      watchTabListCurrent: function () {
        return this.tabList.current;
      },
      disabledButtonStyle: function () {
        return !(this.currentFormData?.name && !this.disabledButton);
      },
      disabledUploadConfirmButtonStyle: function () {
        return !this.fileName
      },
      interfaceListId: function() {
        return this.interfaceList.list;
      },
      otherNorthInterfaceSrc: function() {
        return "../../north_interface_plugin_" + 
        this.tabList.list[this.tabList.current].northName + 
        "/north_interface_" + 
        this.tabList.list[this.tabList.current].northName + 
        "/north_interface_" +
        this.tabList.list[this.tabList.current].northName +
        ".html";
      }
    },
    watch: {
      watchTabListCurrent: function (newVal, oldVal) {
        this.currentCustomRule = new Function(
          `return ${vm.tabList.list[vm.tabList.current].customRule}`
        )();
      },
      interfaceListId: function (val) {
        store.dispatch('changeId', val);
      },
      disabledButtonStyle: function(val) {
        store.dispatch('changeDisabledButton', val);
      },
      changeFileFlag: function(val) {
        store.dispatch('changeFileFlag', val);
      }
    },
    created: function created() {
      var _this = this;
      this.getConfigInfo(this).then(function (data) {
        vm.tabList.list = data;
        _this.currentCustomRule = new Function(
          `return ${_this.tabList.list[_this.tabList.current].customRule}`
        )();
        getInterface()
          .then(function (data) {
            data = _this.formatJson(data);
            vm.interfaceList.list = data;
            vm.interfaceList.list.forEach(function (i, index) {
              vm.updateItemStatus(i.id, index);
            });
            if (
              _this.interfaceList.list[0]?.id &&
              _this.tabList.list[_this.tabList.current].leftModel === "list"
            ) {
              getInterfaceInfo(_this.interfaceList.list[0]?.id, _this);
              _this.disabledButton = true;
            }
          })
          ["catch"](function (error) {
            getCatch(error);
          });
      });
      function fn() {
        setTimeout(function () {
          if (_this.interfaceList.list[0]?.id && _this.tabList.list[_this.tabList.current].leftModel === "list" && _this.tabList.list[_this.tabList.current].heatbeat) {
            _this.interfaceList.list.forEach(function (i, index) {
              _this.updateItemStatus(i.id, index);
            });
          }
          fn();
        }, 10 * 1000);
      }
      fn();
    },
    mounted: function mounted() {
      this.$nextTick(function() {
        $('.north_main .tab-right').on("input", "input", function (e) {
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
        document.querySelectorAll(".el-input-number span[role=button]").forEach(item => {
          item.addEventListener("click", function() {
            vm.disabledButton = false;
            vm.uploadFaildFlag = false;
          })
        });
      });
    },
  });

  /**
   * 设置frame的目标地址
   * @param data
   */
  function setFrameSrc(data, index) {
    vm.$nextTick(() => {
      $('.north_main iframe')[0].src = $('.north_main iframe')[0].src;
    })
  }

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
        url: GET_LIST_URL + "?northor=" + vm.tabList.list[vm.tabList.current].northName,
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

            for(let dataKey in payloadObj) {
              Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                  if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                    vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                  }
                } else {
                  if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                    vm.currentFormData[dataKey] = payloadObj[dataKey];
                  }
                }
              })
            }
            for(let dataKey in optionObj) {
              Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                  if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                    vm.currentFormData[key][dataKey] = optionObj[dataKey];
                  }
                } else {
                  if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                    vm.currentFormData[dataKey] = optionObj[dataKey];
                  }
                }
              })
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
          const { error_code , error_msg,...realData} = data;
          vm.info = realData;
          vm.info.template_uri = "xbroker/xnorth/xnorth_xbt";

          vm.interfaceInfo = JSON.parse(data.payload);
          vm.interfaceInfo.id = data.ID;
          data = JSON.parse(data.payload);
          var payloadObj = data;
          var optionObj = JSON.parse(payloadObj.option || "{}");
          vm.interfacePayloadObj = data;
          vm.interfaceOptionObj = optionObj;
          for(let dataKey in payloadObj) {
            Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                if (vm.tabList.list[vm.tabList.current].schema.properties[key]['properties'].hasOwnProperty(dataKey)) {
                  vm.currentFormData[key][dataKey] = getTypeValueFromSchema(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties'][dataKey].type, payloadObj[dataKey]);
                  if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
                    vm.currentFormData[key][dataKey] = Boolean(vm.currentFormData[key][dataKey]);
                  }
                }
              } else {
                if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                  vm.currentFormData[dataKey] = getTypeValueFromSchema(vm.tabList.list[vm.tabList.current].schema.properties[dataKey].type, payloadObj[dataKey]);
                  if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
                    vm.currentFormData[dataKey] = Boolean(vm.currentFormData[dataKey]);
                  }
                }
              }
              vm.interfaceInfo[dataKey] = payloadObj[dataKey];
            })
          }
          for(let dataKey in optionObj) {
            Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
              if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                  vm.currentFormData[key][dataKey] = optionObj[dataKey];
                }
              } else {
                if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                  vm.currentFormData[dataKey] = optionObj[dataKey];
                }
              }
            })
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
    const updateProgress = vm.tabList.list[vm.tabList.current]?.progressAction?.includes('update');
    const createProgress = vm.tabList.list[vm.tabList.current]?.progressAction?.includes('create');
    vm.disabledButton = true;
    if (vm.tabList.list[vm.tabList.current]?.leftModel === 'list') {
      if (listId && !updateProgress || !listId && !createProgress) {
        vm.loadingInstance.init();
      } 
      //遍历已经存在的北向连接信息，如果ip地址和系统名称均相同的连接已经存在，则不能新建
      var interfaceLists = vm.interfaceList.list;
      for (var i = 0; i < interfaceLists.length; i++) {
        // 不输入端口号时，后端会默认一个端口号，所以只输入 ip 也要检测是否已存在
        if (
          i != vm.interfaceList.current && (
          (interfaceLists[i].target == vm.currentFormData.target &&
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
            const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
             + "?protocol=" + vm.currentFormData.protocol
             + "&option=" + (listId ? 'update' : 'create');
            if (updateProgress && listId || createProgress && !listId) {
              vm.getStatus(progressUrl).then(ok => {
                if (ok) {
                  // getInterfaceInfo(data.ID, vm);
                  const { error_code , error_msg,...realData} = data;
                  vm.info = realData;
                  vm.interfaceInfo.id = data.ID;
                  // let config = JSON.parse(data.payload);
                  let payloadObj = JSON.parse(data.payload);
                  let optionObj = JSON.parse(payloadObj.option || "{}");

                  for(let dataKey in payloadObj) {
                    Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                      if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                        if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                          vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                        }
                      } else {
                        if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                          vm.currentFormData[dataKey] = payloadObj[dataKey];
                        }
                      }
                      vm.interfaceInfo[dataKey] = payloadObj[dataKey];
                    })
                  }
                  for(let dataKey in optionObj) {
                    Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                      if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                        if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                          vm.currentFormData[key][dataKey] = optionObj[dataKey];
                        }
                      } else {
                        if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                          vm.currentFormData[dataKey] = optionObj[dataKey];
                        }
                      }
                    })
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
              })
            } else {
              // getInterfaceInfo(data.ID, vm);
              const { error_code , error_msg,...realData} = data;
              vm.info = realData;
              vm.interfaceInfo.id = data.ID;
              // let config = JSON.parse(data.payload);
              let payloadObj = JSON.parse(data.payload);
              let optionObj = JSON.parse(payloadObj.option || "{}");

              for(let dataKey in payloadObj) {
                Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                  if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                    if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                      vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                    }
                  } else {
                    if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                      vm.currentFormData[dataKey] = payloadObj[dataKey];
                    }
                  }
                  vm.interfaceInfo[dataKey] = payloadObj[dataKey];
                })
              }
              for(let dataKey in optionObj) {
                Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                  if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                    if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                      vm.currentFormData[key][dataKey] = optionObj[dataKey];
                    }
                  } else {
                    if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                      vm.currentFormData[dataKey] = optionObj[dataKey];
                    }
                  }
                })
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
              main:
                vars.addFail +
                "  " +
                vars.reason +
                ": " +
                data.error_msg,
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
            text: listId ? vars.saveFail : vars.addFail ,
          });
        },
      });
    } else {
      try {
        if (vm.interfaceList.list[0]?.id && !updateProgress || !vm.interfaceList.list[0]?.id && !createProgress) {
          vm.loadingInstance.init();
        }
        var data = getParam();
        $.ajax({
          url: NEW_URL,
          type: vm.interfaceList.list[0]?.id ? "PATCH" : "POST",
          contentType: "*/*;charset=UTF-8",
          data: JSON.stringify(data),
          async: true,
          processData: false,
          success: function success(data) {
            if (data && data.error_code == "00") {
              const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
             + "?protocol=" + vm.currentFormData.protocol
             + "&option=" + (vm.interfaceList.list[0]?.id ? 'update' : 'create');
              if (updateProgress && vm.interfaceList.list[0]?.id || createProgress && !vm.interfaceList.list[0]?.id) {
                vm.getStatus(progressUrl).then(ok => {
                  if(ok) {
                    var payload = data.payload;
                    var payloadObj = JSON.parse(payload);
                    var optionObj = JSON.parse(payloadObj.option);
                    // vm.interfaceList.list[0].id = data.ID;
                    var firstObj = vm.interfaceList.list[0];
                    firstObj.id = data.ID;
                    firstObj.protocol = payloadObj.protocol;
                    vm.$set(vm.interfaceList.list, 0, firstObj);
                    // vm.currentFormData.name = payloadObj.name;
                    // vm.currentFormData.protocol = payloadObj.protocol;
                    // vm.currentFormData.port = optionObj.port + "";
                    // vm.currentFormData.readCommunityKey = optionObj.readCommunityKey;
                    // vm.currentFormData.writeCommunityKey = optionObj.writeCommunityKey;
                    // vm.currentFormData.oidRule = optionObj.oidRule;
                    for(let dataKey in payloadObj) {
                      Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                        if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                          if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                            vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                          }
                        } else {
                          if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                            vm.currentFormData[dataKey] = payloadObj[dataKey];
                          }
                        }
                      })
                    }
                    for(let dataKey in optionObj) {
                      Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                        if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                          if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                            vm.currentFormData[key][dataKey] = optionObj[dataKey];
                          }
                        } else {
                          if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                            vm.currentFormData[dataKey] = optionObj[dataKey];
                          }
                        }
                      })
                    }
                    simpleDialog.success("保存成功");
                    $('.interface-param button').attr('style', '');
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
                })
              } else {
                var payload = data.payload;
                var payloadObj = JSON.parse(payload);
                var optionObj = JSON.parse(payloadObj.option);
                // vm.interfaceList.list[0].id = data.ID;
                // vm.interfaceList.list[0].protocol = payloadObj.protocol;
                var firstObj = vm.interfaceList.list[0];
                firstObj.id = data.ID;
                firstObj.protocol = payloadObj.protocol;
                vm.$set(vm.interfaceList.list, 0, firstObj);
    
                // vm.currentFormData.name = payloadObj.name;
                // vm.currentFormData.protocol = payloadObj.protocol;
                // vm.currentFormData.port = optionObj.port + "";
                // vm.currentFormData.readCommunityKey = optionObj.readCommunityKey;
                // vm.currentFormData.writeCommunityKey = optionObj.writeCommunityKey;
                // vm.currentFormData.oidRule = optionObj.oidRule;
                for(let dataKey in payloadObj) {
                  Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                    if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                      if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                        vm.currentFormData[key][dataKey] = payloadObj[dataKey];
                      }
                    } else {
                      if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                        vm.currentFormData[dataKey] = payloadObj[dataKey];
                      }
                    }
                  })
                }
                for(let dataKey in optionObj) {
                  Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
                    if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
                      if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
                        vm.currentFormData[key][dataKey] = optionObj[dataKey];
                      }
                    } else {
                      if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
                        vm.currentFormData[dataKey] = optionObj[dataKey];
                      }
                    }
                  })
                }
                simpleDialog.success("保存成功");
                $('.interface-param button').attr('style', '');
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
      } catch (error) {
        console.log(error);
        vm.loadingInstance.stopLoading();
      }
    }
  }
  // 获取参数
  function getMqttParam() {
    var param = JSON.parse(JSON.stringify(vm.currentFormData));
    param.id = vm.interfaceInfo.id;
    var payloadObj = vm.interfacePayloadObj;
    for(let dataKey in payloadObj) {
      Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
        if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
          if (vm.tabList.list[vm.tabList.current].schema.properties[key]['properties'].hasOwnProperty(dataKey)) {
            param[key][dataKey] = getTypeValueFromSchema(typeof(payloadObj[dataKey]), param[key][dataKey]);
            if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
              param[key][dataKey] = Number(param[key][dataKey]);
            }
          }
        } else {
          if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(typeof(payloadObj[dataKey]), param[dataKey]);
            if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        }
      })
    }
    let payloadTemp = transferObj(param);
    if (payloadTemp.hasOwnProperty('breakPoint')) {
      payloadTemp['breakPoint'] = Number(payloadTemp['breakPoint'])
    }
    if (payloadTemp.hasOwnProperty('timingPush')) {
      payloadTemp['timingPush'] = Number(payloadTemp['timingPush'])
    }
    vm.info.payload = JSON.stringify(payloadTemp);
    return vm.info || {};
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
    if (param.hasOwnProperty('breakPoint')) {
        param['breakPoint'] = Number(param['breakPoint'])
    }
    if (param.hasOwnProperty('timingPush')) {
        param['timingPush'] = Number(param['timingPush'])
    }
    const {target,id,protocol,enable,name,guid,breakPoint,continueTime,timingPush,pushInterval,isStandard,...optionObjTemp} = param;
    var payloadObj = vm.interfacePayloadObj;
    var optionObj = Object.keys(vm.interfaceOptionObj).length === 0 ? optionObjTemp : vm.interfaceOptionObj;
    for(let dataKey in payloadObj) {
      Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
        if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
          if (vm.tabList.list[vm.tabList.current].schema.properties[key]['properties'].hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(typeof(payloadObj[dataKey]), param[dataKey]);
            if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        } else {
          if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(typeof(payloadObj[dataKey]), param[dataKey]);
            if (dataKey == 'breakPoint' || dataKey === 'timingPush') {
              param[dataKey] = Number(param[dataKey]);
            }
          }
        }
      })
    }
    
    // 保存时根据获取参数的接口的optionObj的字段的值的类型重新做类型转换
    for(let dataKey in optionObj) {
      Object.keys(vm.tabList.list[vm.tabList.current].schema.properties).forEach(key => {
        if(vm.tabList.list[vm.tabList.current].schema.properties[key]['properties']) {
          if (vm.tabList.list[vm.tabList.current].schema.properties[key].hasOwnProperty(dataKey)) {
            param[key][dataKey] = getTypeValueFromSchema(typeof(optionObj[dataKey]), param[key][dataKey]);
          }
        } else {
          if (vm.tabList.list[vm.tabList.current].schema.properties.hasOwnProperty(dataKey)) {
            param[dataKey] = getTypeValueFromSchema(typeof(optionObj[dataKey]), param[dataKey]);
          }
        }
      })
    }
    var paramOptionObj  = {};
    Object.keys(optionObj).forEach(key => {
      paramOptionObj[key] = typeof(param[key]) === 'string' ? param[key].trim() : param[key];
      if(key == 'breakPoint' || key === 'timingPush') {
        paramOptionObj[key] = Number(paramOptionObj[key]);
      } 
    });
    var snmpObj = {
      target: param?.target || "", // 无关参数，后端设计
      id: vm.tabList.list[vm.tabList.current].leftModel === 'list' ? vm.interfaceInfo.id : vm.interfaceList.list[0]?.id,
      protocol: param.protocol,
      name: param.name.trim(),
      guid: param?.guid || "", // 无关参数
      breakPoint: param?.breakPoint || 0, // 无关参数
      continueTime: param?.continueTime || 3, // 无关参数
      timingPush: param?.timingPush || 0, // 无关参数
      pushInterval: param?.pushInterval || 15, // 无关参数
      isStandard: param?.isStandard || false, // 无关参数
      option: JSON.stringify(paramOptionObj)
    };
    if (vm.tabList.list[vm.tabList.current].leftModel === 'toggle') {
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
      case 'string':
        return String(val);
      case 'number':
        return Number(val);
      case 'boolean':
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

  function _deleteInterface(id) {
    const deleteProgress = vm.tabList.list[vm.tabList.current]?.progressAction?.includes('delete');
    if (!deleteProgress) {
      vm.loadingInstance.init();
    } 
    $.ajax({
      url: ITEM_URL + encodeURIComponent(id),
      type: "DELETE",
      contentType: "*/*;charset=UTF-8",
      async: true,
      processData: false,
      success: function success(data) {
        if (data && data.error_code == "00") {
          const progressUrl = vm.tabList.list[vm.tabList.current].progressURI
             + "?protocol=" + vm.currentFormData.protocol
             + "&option=delete";
          if (deleteProgress) {
            vm.getStatus(progressUrl).then(ok => {
              if (ok) {
                simpleDialog.showBox({
                  boxType: "ok",
                  time: 3000,
                  text: vars.deleteSuccess,
                });
                removeAlertDialog();
                vm.interfaceList.list.splice(vm.interfaceList.current, 1);
                if (vm.interfaceList.list.length > 0) {
                  vm.interfaceList.current = 0;
                  getInterfaceInfo(
                    vm.interfaceList.list[vm.interfaceList.current].id,
                    vm
                  );
                } else {
                  vm.setGuidDisabled(false);
                  vm.toTab(0);
                }
                if (vm.interfaceList.list.length >= 5) {
                  vm.addInterfaceShow = false;
                } else {
                  vm.addInterfaceShow = true;
                }
              }
            })
          } else {
            simpleDialog.showBox({
              boxType: "ok",
              time: 3000,
              text: vars.deleteSuccess,
            });
            removeAlertDialog();
            vm.interfaceList.list.splice(vm.interfaceList.current, 1);
            if (vm.interfaceList.list.length > 0) {
              vm.interfaceList.current = 0;
              getInterfaceInfo(
                vm.interfaceList.list[vm.interfaceList.current].id,
                vm
              );
            } else {
              vm.setGuidDisabled(false);
              vm.toTab(0);
            }
            if (vm.interfaceList.list.length >= 5) {
              vm.addInterfaceShow = false;
            } else {
              vm.addInterfaceShow = true;
            }
          }
        }
        if (vm.interfaceList.list.length >= 5) {
          vm.addInterfaceShow = false;
        } else {
          vm.addInterfaceShow = true;
        }
        vm.loadingInstance.stopLoading();
      },
      error: function error(error) {
        vm.loadingInstance.stopLoading();
        simpleDialog.showBox({
          boxType: "error",
          time: 2000,
          text: "删除失败",
        });
      }
    });
  }

  window.showAlertDialog = function showAlertDialog(option) {
    AlertDialog.boardBox(option);
  };
  window.vm = vm;
});

//# sourceMappingURL=north_interface.js.map
