require([
  "ajax_service",
  "jquery",
  "input_select_box",
  "simple_dialog",
  "i18n!page/link_basic_AU/nls/vars",
  "alert_dialog",
  "underscore",
  './components/xv-link-tree.js',
], function (
  ajaxService,
  $,
  inputSelectBox,
  simpleDialog,
  i18n,
  alert_dialog,
  _,
  LinkTree,
) {
  var GET_DEVICE_INFO_URL = "/api/v3/project/device/info?resource_id="; // 获取设备信息
  var UPDATE_DEVICE_URL = "/api/v3/project/device/update"; // 修改设备信息
  var GET_INFO_URL = "/api/v3/driver/info?device_type="; // 获取驱动模板信息
  var TEST_URL = "/api/v3/project/device/test?resource_id="; // 测试连接
  var APPLY_DEVICE_URL = "/api/v3/project/device/apply"; // 批量应用到其他连接

  Vue.use(ELEMENT);
  var vm = new Vue({
    el: "#app",
    data: function data() {
      return {
        i18n: i18n,
        resourceId: "", // 当前设备的resource_id
        currentInfo: {},
        showProtocol: true, // 是否展示协议参数列表
        connectMethod: {
          current: "",
          list: [],
        }, // 连接方式
        driverTemplateInfo: {}, // 模板数据
        isCollect: false, // 是否是采集状态
        saveDisabled: true, // 用于标记保存按钮是否禁用
        testDisabled: true, // 用于标记测试连接按钮是否禁用
        ruleTitle: "", // 是否展示通信状态逻辑
        rule: {
          current: "",
          list: [],
        }, // 判断依据下拉列表数据,
        formData: {}, // 获取的数据
        schemaArr: [], // schema数据
        formProps: {
          // form的样式初始化配置
          labelPosition: "right",
          labelWidth: "148px",
        },
        protocolObj: {}, // 获取到的协议参数
        transferObj: {}, // 获取到的通信参数,
        statusRuleObj: {}, // 获取到的通信中断逻辑,
        initProtocol: false, //协议类型是否已初始化绑定
        maskFlag: false, // 应用到其他连接弹框显示
        sameType: false, // 过滤相同类型设备
        sameTransfer: false, // 过滤相同通信方式设备
        timer: null, // 防抖timer
      };
    },
    mounted: function mounted() {
      this.resourceId = this.getQueryString(
        decodeURIComponent(window.location.href),
        "resource_id"
      );
      // this.initValidation();
      this.getDeviceInfo();

      var _this = this;
      $(document).on("input", "#linkInfo", function () {
        _this.saveDisabled = false;
      });
      window.customFilter = this.customFilter;
    },
    computed: {
      watchProtocol: function() {
        if(this.initProtocol) {
          return this.schemaArr[0].formData.protocol
        }
      },
      customFilter: function() {
        let _self = this;
        const commonFilter = function(node) { // 过滤掉自身
          return _self.currentInfo.resource_id === node.resource_id
        }
        if (this.sameType && !this.sameTransfer) {
          return function(node) {
            return node.device_type !== _self.currentInfo.device_type || commonFilter(node);
          }
        } else if(this.sameTransfer && !this.sameType) {
          return function(node) {
            const nodeTransferMapper = formatData(node.transfer.split(';'));
            const currentTransferMapper = formatData(_self.currentInfo.transfer.split(';'));
            return nodeTransferMapper.transfer !== currentTransferMapper.transfer || commonFilter(node)
          }
        } else if (this.sameType && this.sameTransfer) {
          return function(node) {
            const nodeTransferMapper = formatData(node.transfer.split(';'));
            const currentTransferMapper = formatData(_self.currentInfo.transfer.split(';'));
            return (node.device_type !== _self.currentInfo.device_type || nodeTransferMapper.transfer !== currentTransferMapper.transfer) || commonFilter(node)
          }
        } else {
           return function(node) {
            return commonFilter(node)
           }
        }
      },
    },
    watch: {
      watchProtocol: function(newVal,oldVal) {
        window.parent.togglePrivateDevice(newVal && newVal === "virtual");
      },
      maskFlag: function() {
        if (!this.maskFlag) {
          this.sameType = false;
          this.sameTransfer = false;
          this.filterConditionChange();
        }
      }
    },
    methods: {
      // changeFun: function changeFun(val) {
        // debugger
        // window.parent.togglePrivateDevice(
        //   val.newValue.protocol && val.newValue.protocol === "virtual"
        // );
      // },
      formMountedFun: function formMountedFun(formRef, data) {
        if (data.formData.protocol) {
          this.initProtocol = true;
        }
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              vm.saveDisabled = false;
              $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
            });
          });
        $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
      },
      // 解析url获取对应的参数
      getQueryString: function getQueryString(url, key) {
        var reValue = "";
        var ind = url.indexOf("?");
        if (ind > 0) {
          var tmp = url.substr(ind + 1).split("&");
          //遍历分解后的键值对
          for (var i = 0; i < tmp.length; i++) {
            //分解一个键值对
            var param = tmp[i].split("=");
            if (param[0] == key && param[1] != "") {
              //找到匹配的的键,且值不为空
              reValue = param[1];
              break;
            }
          }
        }
        return reValue;
      },
      // 获取当前设备的信息
      getDeviceInfo: function getDeviceInfo() {
        var _this = this;

        ajaxService
          .get(GET_DEVICE_INFO_URL + this.resourceId)
          .then(function (json) {
            if (json.error_code === "00") {
              if (json && json.data) {
                const res = json.data;
                // schema中ui:hidden但是是必填的也会校验的，特殊补上
                if (!/abnormal_value=/.test(res.status_rule)) {
                  res.status_rule += ';abnormal_value=-99998';
                }
                if (!/spot_count=/.test(res.status_rule)) {
                  res.status_rule += ';spot_count=1';
                }
                _this.currentInfo = JSON.parse(JSON.stringify(res));
                // var x;
                // for (x = 0; x <= 30; x++) {
                //   if (
                //     _this.currentInfo.transfer.indexOf("/dev/ttyS" + x) > -1
                //   ) {
                //     let str = "/dev/ttyS" + x;
                //     let com = "COM" + x;
                //     _this.currentInfo.transfer = _this.currentInfo.transfer.replace(
                //       str,
                //       com
                //     );
                //     break;
                //   }
                // }

                _this.getTemplateInfo();
              }
            } else {
              simpleDialog.error(json.error_msg);
            }
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.getDataFailed);
          });
      },
      // 获取对应的驱动模板信息
      getTemplateInfo: function getTemplateInfo() {
        var _this6 = this;

        ajaxService
          .get(GET_INFO_URL + this.currentInfo.device_type)
          .then(function (json) {
            if (json.error_code === "00") {
              if (json && json.data) {
                _this6.initDetailInfo();
                _this6.driverTemplateInfo = json.data;
                _this6.driverTemplateInfo.limit_interval = parseInt(_this6.currentInfo.limit_interval);
                _this6.schemaArr = json.data.schema;
                const transferSchema = _this6.schemaArr.find(
                  (item) => item?.schema?.properties?.transfer_items
                );
                if (transferSchema) {
                  let temp;
                  // 交换schema第一个和想要回显的transfer
                  const beFirstTransferIndex = transferSchema.schema.properties.transfer_items.anyOf.findIndex(
                    (item) =>
                      item.properties.transfer.const ===
                      _this6.transferObj.transfer
                  );
                  if (beFirstTransferIndex > -1) {
                    for (let key in transferSchema.schema.properties
                      .transfer_items.anyOf[beFirstTransferIndex].properties) {
                      transferSchema.schema.properties.transfer_items.anyOf[
                        beFirstTransferIndex
                      ].properties[key].default = _this6.transferObj[key];
                    }
                    temp =
                      transferSchema.schema.properties.transfer_items.anyOf[0];
                    transferSchema.schema.properties.transfer_items.anyOf[0] =
                      transferSchema.schema.properties.transfer_items.anyOf[
                        beFirstTransferIndex
                      ];
                    transferSchema.schema.properties.transfer_items.anyOf[
                      beFirstTransferIndex
                    ] = temp;
                  }
                }

                const ruleSchema = _this6.schemaArr.find(
                  (item) => item?.schema?.properties?.rule_items
                );
                if (ruleSchema) {
                  let temp;
                  let selection = ruleSchema.schema.properties.rule_items.oneOf??ruleSchema.schema.properties.rule_items.anyOf;
                  // 交换schema第一个和想要回显的status_rule
                  const beFirstRuleIndex = selection.findIndex((item) =>
                      item.properties.status_rule.const === _this6.statusRuleObj.status_rule
                  );
                  if (beFirstRuleIndex > -1) {
                    for (let key in selection[beFirstRuleIndex].properties) {
                      selection[beFirstRuleIndex].properties[key].default = _this6.statusRuleObj[key];
                    }
                    temp = selection[0];
                    selection[0] = selection[beFirstRuleIndex];
                    selection[beFirstRuleIndex] = temp;
                  }
                }

                _this6.schemaArr.forEach(function (item) {
                  item.formData = {};
                });
                // 处理回显
                for(let key in vm.protocolObj) {
                  for (let i = 0;i< _this6.schemaArr.length;i++) {
                    let findFlag = findSchemaKeyToAssign(_this6.schemaArr[i].schema.properties, key, _this6.schemaArr[i].formData, vm.protocolObj[key]);
                    if (findFlag || foundSet.has(key)) {
                      break;
                    };
                  }
                }
                for(let key in vm.driverTemplateInfo) {
                  for (let i = 0;i< _this6.schemaArr.length;i++) {
                    let findFlag = findSchemaKeyToAssign(_this6.schemaArr[i].schema.properties, key, _this6.schemaArr[i].formData, vm.driverTemplateInfo[key]);
                    if (findFlag || foundSet.has(key)) {
                      break;
                    };
                  }
                }
                for(let key in vm.transferObj) {
                  for (let i = 0;i< _this6.schemaArr.length;i++) {
                    let findFlag = findSchemaKeyToAssign(_this6.schemaArr[i].schema.properties, key, _this6.schemaArr[i].formData, vm.transferObj[key]);
                    if (findFlag || foundSet.has(key)) {
                      break;
                    };
                  }
                }
                for(let key in vm.statusRuleObj) {
                  for (let i = 0;i< _this6.schemaArr.length;i++) {
                    let findFlag = findSchemaKeyToAssign(_this6.schemaArr[i].schema.properties, key, _this6.schemaArr[i].formData, vm.statusRuleObj[key]);
                    if (findFlag || foundSet.has(key)) {
                      break;
                    };
                  }
                }
              }
            } else {
              simpleDialog.error(json.error_msg);
            }
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.getDataFailed);
          });
      },
      // 默认初始化第一个
      initDetailInfo: function initDetailInfo() {
        var _this = this;
        _this.connectMethod.list = [];
        // 渲染数据
        var protocolArr = this.currentInfo.protocol.split(";");
        _this.protocolObj  = formatData(protocolArr);
        var transferArr = this.currentInfo.transfer.split(";");
        _this.transferObj = formatData(transferArr);
        var statusRuleArr = this.currentInfo.status_rule.split(";");
        _this.statusRuleObj = formatData(statusRuleArr);
      },
      validateForms: async function validateForms() {
        var validateArr = [];
        for (let i = 0; i < this.schemaArr.length; i++) {
          validateArr.push(this.$refs["form" + i][0].$$uiFormRef.validate());
        }
        try {
          await Promise.all(validateArr);
          return true;
        } catch (err) {
          return false;
        }
      },
      buildCurrentDeviceInfo: function buildCurrentDeviceInfo() {
        var obj = {};
        var protocolObj = cloneData(this.protocolObj);
        var deviceInfo = cloneData(this.currentInfo);
        this.schemaArr.forEach(function (item) {
          Object.assign(obj, item.formData);
        });
        for (let key in protocolObj) {
          if (obj.hasOwnProperty(key)) {
            protocolObj[key] = obj[key];
          }
        }
        const protocolFormData = this.schemaArr.find(function(item) {
          return item?.schema?.title === '协议参数' || item?.schema?.title === i18n.protoParam;
        })?.formData;
        if (protocolFormData) {
          for (let key in protocolFormData) {
            protocolObj[key] = protocolFormData[key];
          }
        }
        deviceInfo.protocol = this.getStringFromObj(protocolObj);
        deviceInfo.name = obj.name;
        deviceInfo.device_id = obj.device_id.trim();
        deviceInfo.limit_interval = parseInt(obj.limit_interval);
        deviceInfo.transfer = this.getStringFromObj(obj.transfer_items);
        deviceInfo.status_rule = this.getStringFromObj(obj.rule_items);
        return {
          deviceInfo: deviceInfo,
          protocolObj: protocolObj,
        };
      },
      // 保存
      completeEvent: async function completeEvent() {
        if (!(await this.validateForms())) {
          return;
        }
        var _this8 = this;
        var currentDeviceData = this.buildCurrentDeviceInfo();
        var devices = [currentDeviceData.deviceInfo];
        var param = {
          devices: devices,
        };
        parent && parent.parent && parent.parent.loading.init();
        ajaxService
          .post(UPDATE_DEVICE_URL, param)
          .then(function (json) {
            if (json.error_code === "00") {
              simpleDialog.success(i18n.saveSuccess);
              _this8.saveDisabled = true;
              _this8.currentInfo = currentDeviceData.deviceInfo;
              _this8.currentInfo.ci_type = 2;
              _this8.protocolObj = currentDeviceData.protocolObj;
              _this8.transferObj = formatData(_this8.currentInfo.transfer.split(";"));
              _this8.statusRuleObj = formatData(_this8.currentInfo.status_rule.split(";"));
              if (parent && parent.parent) {
                parent.parent.disabledOpenWindow = true;
                parent.parent.vm.linktree.refreshLinkTree();
                parent.parent.vm.updateLinkTreeNode(_this8.currentInfo, true);
              }
              $(
                window.parent.parent.document.querySelector(
                  ".c-alertBox__option-remove"
                )
              ).trigger("click");
            } else {
              simpleDialog.error(json.error_msg);
            }
            parent && parent.parent && parent.parent.loading.stopLoading();
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.saveFailed);
            parent && parent.parent && parent.parent.loading.stopLoading();
          });
      },
      // 测试连接
      testEvent: function testEvent() {
        ajaxService
          .get(TEST_URL + this.resourceId)
          .then(function (json) {
            if (json.error_code == "00") {
              //0:表示成功；1：表示失败
              var issuccess = 0;
              var test = "";
              var widthAlertDialog =
                document.body.offsetWidth * 0.9 > 600
                  ? 600
                  : document.body.offsetWidth * 0.9;
              var heightAlertDialog =
                document.body.offsetHeight * 0.4 > 200
                  ? 200
                  : document.body.offsetHeight * 0.4;
              var size = [widthAlertDialog, heightAlertDialog];
              if (json && json.data) {
                for (var i = 0; i < json.data.length; i++) {
                  if (json.data[i].err_code == "0") {
                    bg = "color:green";
                  } else {
                    bg = "color:red";
                    issuccess = 1;
                  }
                  test +=
                    "<div style='height:20px;text-align: left;padding-left:" +
                    parseInt(widthAlertDialog / 4) +
                    "px'" +
                    "><span>" +
                    json.data[i].operate +
                    "</span>\
                            <span>...........................</span>\
                            <span style=" +
                    bg +
                    ">" +
                    json.data[i].err_msg +
                    "</span></div>";
                }
                if (issuccess == "1") {
                  test +=
                    "<div style='height:20px;text-align: left;padding-left:" +
                    parseInt(widthAlertDialog / 4) +
                    "px'" +
                    "><span style='color:red'>" +
                    i18n.ljcssb +
                    "</span></div>";
                } else {
                  test +=
                    "<div style='height:20px;text-align: left;padding-left:" +
                    parseInt(widthAlertDialog / 4) +
                    "px'" +
                    "><span style='color:green'>" +
                    i18n.ljcscg +
                    "</span></div>";
                }
              }
              alert_dialog.confirmBox({
                title: i18n.ljcs,
                detail: test,
                confirm: i18n.qr,
                size: size,
              });
            } else {
              simpleDialog.warning(json.error_msg);
            }
          })
          .catch(function (err) {
            simpleDialog.error(i18n.ljcssb);
          });
      },
      getStringFromObj: function getStringFromObj(obj) {
        let res = "";
        if (typeof obj === "object") {
          for (let key in obj) {
            if (typeof obj[key] === "object") {
              res += vm.getStringFromObj(obj[key]) + ";";
            } else {
              res += key + "=" + obj[key] + ";";
            }
          }
          res = res.substring(0, res.length - 1);
        }
        return res;
      },
      // 应用到其他连接
      applyToOtherDevice: function applyToOtherDevice() {
        this.maskFlag = true;
        this.$nextTick(() => {
          this.$refs.linktree.refreshLinkTree(); // 保证重新打开时上次的筛选条件正常
        })
      },
      // 取消应用
      cancelApply: function cancelApply() {
        this.maskFlag = false;
      },
      // 防抖
      debounce(fn, wait) {
        if (this.timer !== null) {
            clearTimeout(this.timer)
        }
        this.timer = setTimeout(fn, wait)
      },
      // 防抖筛选条件
      selectFilterChange() {
        this.debounce(this.filterConditionChange.bind(this), 500);
      },
      // 筛选条件改变【同类型设备，同通信方式】
      filterConditionChange() {
        window.customFilter = this.customFilter;
        this.$refs.linktree.refreshLinkTree();
      },
      // 确认应用到其他
      async confirmApply() {
        const checkedNodes = this.$refs.linktree.treeObj.getCheckedNodes();
        if (checkedNodes.length === 0) {
          simpleDialog.showBox({
            boxType: 'error',
            time: 2000,
            text: i18n.applyTip
          })
          return
        }
        if (!$("input[name='selectItem']").is(':checked')) {
          simpleDialog.showBox({
            boxType: 'error',
            time: 2000,
            text: i18n.applyItemTip
          })
          return
        }
        if (!(await this.validateForms())) {
          return
        }
        let _self = this;
        const selectLimitInterval = $("#s_limit_interval").is(':checked');
        const selectTimeout = $("#s_timeout").is(':checked');
        const selectStatusRule = $("#s_status_rule").is(':checked');
        const selectConcurrency = $("#s_concurrency").is(':checked');
        const selectRetryTimes = $("#s_retry_times").is(':checked');
        const resultIds = checkedNodes.filter(v => String(v.ci_type) === '2').map(v => v.resource_id);
        if (resultIds.length === 0) {
          simpleDialog.showBox({
            boxType: 'error',
            time: 2000,
            text: i18n.applyTip
          })
          return
        }
        const currentDeviceInfo = this.buildCurrentDeviceInfo().deviceInfo;
        const currentTransfer = formatData(currentDeviceInfo.transfer.split(';'));
        const currentProtocol = formatData(currentDeviceInfo.protocol.split(';'));
        if (selectConcurrency && !currentProtocol.hasOwnProperty('concurrency')) {
          simpleDialog.warning(i18n.concurrencyUnavailable);
          return
        }
        let concurrencySkippedCount = 0;
        // 选择的设备
        let devices = window.linkTreeData.filter(v => resultIds.includes(v.resource_id));
        devices = devices.map(function(item) {
          item = cloneData(item);
          if (selectLimitInterval) {
            item.limit_interval = currentDeviceInfo.limit_interval;
          }
          if (selectTimeout || selectRetryTimes) {
            let formatTransfer = formatData(item.transfer.split(';'));
            if (selectTimeout && formatTransfer.hasOwnProperty('timeout') && currentTransfer.hasOwnProperty('timeout')) {
              formatTransfer.timeout = currentTransfer.timeout;
            }
            if (selectRetryTimes && formatTransfer.hasOwnProperty('retry_times') && currentTransfer.hasOwnProperty('retry_times')) {
              formatTransfer.retry_times = currentTransfer.retry_times;
            }
            item.transfer = _self.getStringFromObj(formatTransfer);
          }
          if (selectConcurrency) {
            let formatProtocol = formatData(item.protocol.split(';'));
            if (formatProtocol.protocol === currentProtocol.protocol) {
              formatProtocol.concurrency = currentProtocol.concurrency;
              item.protocol = _self.getStringFromObj(formatProtocol);
            } else {
              concurrencySkippedCount++;
            }
          }
          if (selectStatusRule) {
            item.status_rule = currentDeviceInfo.status_rule;
          }
          delete item.ci_type //与更新接口的请求参数格式一致
          return item;
        });
        const param = {
          devices
        }
        parent && parent.parent && parent.parent.loading.init();
        ajaxService
          .post(APPLY_DEVICE_URL, param)
          .then(function (json) {
            if (json.error_code === "00") {
              const applyResult = json.data || {};
              const hasApplyResult = typeof applyResult.updated_count === "number";
              if (!hasApplyResult) {
                simpleDialog.success(i18n.applySuccess);
                _self.maskFlag = false;
              } else {
                const updatedCount = applyResult.updated_count;
                const skippedCount = applyResult.skipped_count || 0;
                const resultMessages = [];
                if (updatedCount > 0) {
                  resultMessages.push(i18n.applySuccessCount + updatedCount);
                } else {
                  resultMessages.push(i18n.applyNoChange);
                }
                if (concurrencySkippedCount > 0) {
                  resultMessages.push(i18n.concurrencySkipped + concurrencySkippedCount);
                } else if (skippedCount > 0) {
                  resultMessages.push(i18n.applySkipped + skippedCount);
                }
                if (updatedCount > 0 && concurrencySkippedCount === 0 && skippedCount === 0) {
                  simpleDialog.success(resultMessages.join("；"));
                } else {
                  simpleDialog.warning(resultMessages.join("；"));
                }
                if (updatedCount > 0) {
                  _self.maskFlag = false;
                }
              }
              if (parent && parent.parent && parent.parent.vm) {
                parent.parent.vm.linktree.refreshLinkTree();
              }
            } else {
              simpleDialog.error(json.error_msg);
            }
            parent && parent.parent && parent.parent.loading.stopLoading();
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.applyFail);
            parent && parent.parent && parent.parent.loading.stopLoading();
          });
      } 
    },
  });
  function formatData(arr) {
    var resultList = {};
    arr.forEach(function (j) {
      var separatorIndex = j.indexOf("=");
      if (separatorIndex < 1) {
        return;
      }
      var key = j.substring(0, separatorIndex);
      var value = j.substring(separatorIndex + 1);
      resultList[key] = value;
    });
    return resultList;
  }
  function cloneData(data) {
    return JSON.parse(JSON.stringify(data));
  }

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
  window.checkLeaveSafety = window.parent.parent.checkLeaveSafety;
  window.vm = vm;
});
