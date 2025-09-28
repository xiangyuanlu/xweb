"use strict";

require([
  "i18n!page/equip_add/nls/vars",
  "iview",
  "iview/locale",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "underscore",
  "validationEngineLang",
  "validationEngine",
  "input_select_box",
], function (
  i18n,
  iView,
  locale,
  $,
  simpleDialog,
  AlertDialog,
  ajaxService,
  _,
  validationEngineLang_cn,
  validationEngine,
  inputSelectBox
) {
  Vue.use(iView, { locale: locale["default"] });
  var GET_GROUP_URL = "/api/v3/driver/groups"; // 获取驱动分组信息
  var CONFIG_UI_URL = "/device_template/config_ui.json";
  var GET_INFO_URL = "/api/v3/driver/info?device_type="; // 获取驱动模板信息
  var NEW_DEVICE_URL = "/api/v3/project/device/new"; // 新增设备
  var GET_DEVICE_URL = "/api/v3/project/device/device_id?size="; //获取默认设备编码
  var comlist;
  var numList = [];
  for (var i = 1; i <= 100; i++) {
    numList.push({ value: i, label: i });
  }

  var DeviceItem = function DeviceItem(obj) {
    if (!obj) {
      return {
        device_type: "",
        name: "",
        protocol: "",
        transfer: "",
        limit_interval: 1000,
      };
    }
    var returnObj = {};
    for (var i in obj) {
      returnObj[i] = obj[i];
    }
    return returnObj;
  };

  var newProtocol = function (protocol) {
    return {
      default: "modbus",
      encrypt: "false",
      key: "protocol",
      mandatory: "true",
      public: "true",
      tip: "",
      title: vm.i18n.protocolType,
      validate: "",
      validate_info: "",
      value: protocol,
      value_type: "const",
    };
  };
  Vue.use(ELEMENT);
  var vm = new Vue({
    el: "#app",
    data: function data() {
      return {
        i18n: i18n,
        steps: {
          current: 1,
          list: [
            { value: 1, label: "1" + i18n.chooseEquip },
            { value: 2, label: "2" + i18n.baseInfo },
          ],
        }, // 步骤表数据
        groups: [], // 驱动分组信息
        chooseInfo: {
          device_type: "",
          desc: "",
        }, // 选择设备中选中的数据
        numberInfo: {
          select: 1,
          list: numList,
        }, // 设备数量
        keys: [
          { value: "1", label: i18n.cabinet },
          { value: "2", label: i18n.airConditioner },
          { value: "3", label: i18n.powerCabinet },
          { value: "4", label: i18n.temperatureHumidity },
          { value: "5", label: i18n.waterLeakage },
          { value: "6", label: "ups" },
        ], // 常用关键字数据
        searchWord: "", // 输入框的关键字
        showList: false,
        deviceInfo: {
          list: [{formData: {}}],
          current: 0,
        }, // 设备信息
        currentInfo: {},
        smartFillIndex: -1, // 智能填充索引
        configInfo: null, //config_ui.json的配置信息
        showProtocol: true, // 是否展示协议参数列表
        connectMethod: {
          current: "",
          list: [],
        },
        isSaving: false, // 是否正在保存
        showSelectInfo: true, // 是否展示表头的选择文字
        driverTemplateInfo: {},
        formData: {}, // 获取的数据
        schemaArrs: [], // schema数据
        formProps: {
          // form的样式初始化配置
          labelPosition: "right",
          labelWidth: "148px",
        },
        transferObj: {}, // 获取到的通信参数,
        statusRuleObj: {}, // 获取到的通信中断逻辑
        linkInfoKey: 0, // 强制DOM刷新
        tempAllDeviceInfo: {}, // 临时全量数据
        validateErrArr: []
      };
    },
    // 存放驱动模板信息
    mounted: function mounted() {
      parent.loading.init();
      this.getGroups();
      this.initEvent();
    },
    computed: {
      // 用于标识是否展示选择设备的页面
      showChoose: function showChoose() {
        return this.steps.current == 1;
      },
      // 是否显示关闭按钮
      showCloseIcon: function showCloseIcon() {
        return this.searchWord.trim().length > 0;
      },
      // 用于展示的可选择的设备列表
      showListData: function showListData() {
        var _this2 = this;

        if (this.searchWord.trim().length > 0) {
          return this.groups.filter(function (i) {
            return (
              i.desc
                .toLocaleLowerCase()
                .indexOf(_this2.searchWord.toLocaleLowerCase()) > -1
            );
          });
        }
        return this.groups;
      },
      // 是否展示智能填充
      showSmartButton: function showSmartButton() {
        return this.numberInfo.select > 1;
      },
      currentDeviceInfoFormData:  {
        get() {
          return this.deviceInfo.list[this.deviceInfo.current].formData;
        },
        set(val) {
          this.deviceInfo.list[this.deviceInfo.current].formData = JSON.parse(JSON.stringify(val));
        }
      }
    },
    watch: {
      "numberInfo.select": function numberInfoSelect(val) {
        this.deviceInfo.current = 0;
        this.deviceInfo.list = [{formData: {}}];
      },
      "linkInfoKey": async function () {
        const result = await this.validateCurrentForm();
        const index = this.validateErrArr.findIndex(item => item === this.tempAllDeviceInfo.preIndex);
        if (!result) {
          index === -1 && this.validateErrArr.push(this.tempAllDeviceInfo.preIndex);
        } else {
          index > -1 && this.validateErrArr.splice(index, 1);
        }
      }
    },
    methods: {
      formMountedFun: function formMountedFun(formRef, data) {
        let _this = this;
        // 过滤出设备编码，避免被覆盖
        const {device_id, ...obj} = data.formData;
        // if (linkInfoKey > 1) return
        this.deviceInfo.list.forEach((item, index, arr) => {
          if (Object.keys(_this.tempAllDeviceInfo).length > 0) {
            _this.$nextTick(() => {
              _this.$set(arr, index, _this.tempAllDeviceInfo.preDeviceInfoList[index]);
              this.validateCurrentForm();
            })
          } else {
            _this.$nextTick(() => {
              _this.$set(arr[index], 'formData', mergeDeep(item.formData, obj));
              this.validateCurrentForm();
            })
          }
        });
        // if (Object.keys(this.tempAllDeviceInfo).length > 0) {
        //   debugger
        // }
        // if (Object.keys(this.tempAllDeviceInfo).length > 0) {
        //   this.deviceInfo.list.splice(0, this.deviceInfo.list.length, this.tempAllDeviceInfo);
        // } else {
        //   this.deviceInfo.list.forEach((item, index) => {
        //     const tempObj = JSON.parse(JSON.stringify(obj));
        //     const tempFormData = JSON.parse(JSON.stringify(item.formData));
        //     const tempMergeObj = Object.assign(
        //       tempFormData,
        //       tempObj
        //     );
        //     Object.keys(tempMergeObj).forEach((key) => {
        //       if (typeof item.formData[key] === 'object') {
        //           vm.$set(vm.deviceInfo.list[index].formData, key, JSON.parse(JSON.stringify(tempMergeObj[key])))
        //       } else {
        //           item.formData[key] = tempMergeObj[key];
        //       }
        //     })
        //     // for(let key in item.formData) {
                
        //     //     if (typeof item.formData[key] === 'object') {
        //     //       item.formData[key] = JSON.parse(JSON.stringify(tempObj[key]))
        //     //     } else {
        //     //       item.formData[key] = tempObj[key];
        //     //     }
        //     // }
        //   });

        // }
        document
          .querySelectorAll(".el-select-dropdown__item")
          .forEach((item) => {
            item.addEventListener("click", function () {
              $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
              vm.validateCurrentForm();
            });
          });
        $('.genFromComponent .genFormIcon-qs').attr('tabindex','-1');
      },
      initEvent: function initEvent() {
        $(".ivu-icon-close").on("click", this.clearChoose);
      },
      // 获取驱动分组信息
      getGroups: function getGroups() {
        var _this3 = this;

        ajaxService
          .get(GET_GROUP_URL)
          .then(function (json) {
            if (json.error_code === "00") {
              if (json && json.data) {
                _this3.groups = json.data.groups;
              }
            } else {
              simpleDialog.error(json.error_msg);
            }
            parent.loading.stopLoading();
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.getDataFailed);
            parent.loading.stopLoading();
          });
      },
      // 常用关键字搜索的点击事件
      searchDevice: function searchDevice(key) {
        this.searchWord = key;
        this.showList = true;
      },
      // 下拉列表的单项点击事件
      chooseItem: function chooseItem(data) {
        this.searchWord = data.desc;
        this.showList = false;
        this.chooseInfo = data;
      },
      // 选择设备-清除已选按钮的点击事件
      clearChoose: function clearChoose() {
        this.searchWord = "";
        this.chooseInfo = {
          device_type: "",
          desc: "",
        };
        this.driverTemplateInfo = {};
        this.showList = false;
      },
      // 设置选择设备的设备列表展示的状态
      setListStatus: function setListStatus(status) {
        var _this4 = this;

        setTimeout(function () {
          _this4.showList = status ? Boolean(status) : false;
        }, 200);
      },
      // 获取对应的驱动模板信息
      getDeviceInfo: function getDeviceInfo(ids) {
        var _this6 = this;

        parent.loading.init();
        ajaxService
          .get(GET_INFO_URL + this.chooseInfo.device_type)
          .then(function (json) {
            if (json.error_code === "00") {
              if (json && json.data) {
                _this6.$set(_this6.$data, 'driverTemplateInfo', json.data);
                _this6.driverTemplateInfo.limit_interval = parseInt(_this6.driverTemplateInfo.limit_interval);
                // _this6.schemaArrs = json.data.schema;
                _this6.$set(_this6.$data, 'schemaArrs', json.data.schema);
                _this6.schemaArrs.forEach(function (item) {
                  _this6.deviceInfo.list.forEach((item) => {
                    item.formData = {};
                  });
                });

                var defaultObj = {};
                for (let key in _this6.driverTemplateInfo) {
                  if (key !== "schema") {
                    defaultObj[key] = _this6.driverTemplateInfo[key];
                  }
                }
                for (var i = 0; i < _this6.numberInfo.select; i++) {
                  _this6.$set(_this6.deviceInfo.list[i], 'formData', JSON.parse(JSON.stringify(defaultObj)));
                  _this6.deviceInfo.list[i].formData['device_id'] = ids[i];
                }
                // _this6.$nextTick(() => {
                //   _this6.changeDevice(0);
                // })
              }
            } else {
              simpleDialog.error(json.error_msg);
            }
            // _this6.rightFormKey++;
            parent.loading.stopLoading();
          })
          ["catch"](function (err) {
            simpleDialog.error(i18n.getDataFailed);
            parent.loading.stopLoading();
          });
      },
      // 获取默认设备编码
      getResourceId: function getResourceId() {
        var _this = this;
        return new Promise(function(resolve, reject) {
          ajaxService.get(GET_DEVICE_URL + _this.numberInfo.select).then(function(json) {
              if (json.error_code === "00") {
                  if(json && json.data) {
                      resolve(json.data.device_ids);
                  }
              } else {
                  simpleDialog.error(json.error_msg);
                  reject(false)
              }
          })['catch'](function (err) {
              simpleDialog.error(i18n.getDataFailed);
              reject(false);
          });
        })
      },
      // 上一步/下一步的点击事件
      changeStepsEvent: function changeStepsEvent() {
        var _this = this;
        if (this.steps.current == 1) {
          this.showSelectInfo = false;
          if (!this.chooseInfo || this.chooseInfo.device_type.length == 0) {
            simpleDialog.warning(i18n.wxzsb);
            return;
          }
          this.steps.current++;
          for(let i = 0;i < this.numberInfo.select; i++) {
            if (!this.deviceInfo.list[i]) {
              this.deviceInfo.list.push({formData: {}});
            } else {
              this.$set(this.deviceInfo.list[i], 'formData', {});
            }
          }
          this.validateErrArr = [];
          // this.linkInfoKey++;
          // this.rightFormKey++;
          // this.$nextTick(() => {
          // })
          //   for (var i = 0; i < this.numberInfo.select; i++) {
          //     this.deviceInfo.list.push(DeviceItem());
          //   }
          this.getResourceId().then(function(ids) {
            _this.getDeviceInfo(ids);
          })
        } else {
          this.steps.current--;
          this.showSelectInfo = true;
        }
      },
      // 完成按钮的点击事件
      completeEvent: async function completeEvent() {
        var _this8 = this;
        const validateResult = await this.validateCurrentForm('save');
        if (validateResult) { // 一种是没填，一种是填的错的，validateResult只能知道是否都填了和当前设备的校验是否通过
          const validateIndex = this.validateErrArr.findIndex(v => v === this.deviceInfo.current);
          if (validateIndex > -1) {
            this.validateErrArr.splice(validateIndex, 1);
          }
        }
        if (!validateResult || this.validateErrArr.length > 0) {
          simpleDialog.warning("校验失败");
          return;
        }
        if (this.isSaving) {
          return;
        }
        this.isSaving = true;
        const protocolPropsObj = this.schemaArrs.find(function (item) {
          return item?.schema?.title === "协议参数";
        })?.schema?.properties;
        const deviceInfoListTemp = JSON.parse(JSON.stringify(_this8.deviceInfo));
        deviceInfoListTemp.list = deviceInfoListTemp.list.map(function (item) {
          const protocolObj = { protocol: item.formData.protocol };
          if (protocolPropsObj) {
            Object.keys(protocolPropsObj).forEach(function (key) {
              protocolObj[key] = item.formData[key];
            });
          }
          item.formData.device_id = item.formData.device_id.trim();
          item.formData.protocol = _this8.getStringFromObj(protocolObj);
          item.formData.limit_interval = parseInt(item.formData.limit_interval);
          item.formData.transfer = _this8.getStringFromObj(
            item.formData.transfer_items
          );
          item.formData.status_rule = _this8.getStringFromObj(
            item.formData.rule_items
          );
          for (let key in protocolObj) {
            if (key !== "protocol") delete item.formData[key];
          }
          delete item.formData.transfer_items;
          delete item.formData.rule_items;
          return item.formData;
        });
        // 拼接参数
        var devices = deviceInfoListTemp.list;
        var param = {
          devices: devices,
        };
        parent.loading.init();
        ajaxService
          .post(NEW_DEVICE_URL, param, 20000)
          .then(function (json) {
            if (json.error_code === "00") {
              simpleDialog.success(i18n.cjcg);
              setTimeout(function () {
                _this8.cancelEvent();
                _this8.isSaving = false;
              }, 2000);
            } else {
              simpleDialog.error(json.error_msg);
              _this8.isSaving = false;
            }
            parent.loading.stopLoading();
          })
          ["catch"](function (err) {
            parent.loading.stopLoading();
            simpleDialog.error(i18n.cjsb);
            _this8.isSaving = false;
          });
      },
      // 取消按钮的点击事件
      cancelEvent: function cancelEvent() {
        parent.vm.refreshLinkTreeNodes();
        this.steps.current = 1;
        this.clearChoose();
      },
      /**
       * 步骤条的点击事件
       * @param e
       * @param step 选中的步骤的信息
       */
      stepClickEvent: function stepClickEvent(e, step) {
        if (
          step.value > this.steps.current &&
          !$(e.currentTarget).hasClass("p-step-visited")
        ) {
          return;
        }
        this.showSelectInfo = step.value == 1;
        this.steps.current = step.value;
      },
      // 左边列表的点击事件,先保存当前项现有数据
      changeDevice: function changeDevice(index) {
        // 保存当前的数据
        // this.updateCurrentDeviceInfo();
        // 渲染新数据
        this.$nextTick(() => {
          this.$set(this.$data, 'tempAllDeviceInfo', JSON.parse(JSON.stringify({preIndex: this.deviceInfo.current, preDeviceInfoList: this.deviceInfo.list})));
          this.linkInfoKey++;
          this.deviceInfo.current = index;
          this.validateCurrentForm();
        })
      },
      // 智能填充按钮的点击事件
      smartFillEvent: async function smartFillEvent() {
        var _this9 = this;
        const validateResult = await this.validateCurrentForm();
        if (!validateResult) {
          simpleDialog.warning("校验失败");
          return;
        }
        AlertDialog.confirmBox({
          title: i18n.prompt,
          detail: i18n.sureSmartFill,
          confirm: i18n.qr,
          cancel: i18n.cancel,
          confirmFn: function confirmFn(json) {
            _this9.smartFillIndex = _this9.deviceInfo.current;

            var _updateCurrentDeviceInfo2 =
              _this9.deviceInfo.list[_this9.deviceInfo.current].formData;
            const protocolPropsObj = _this9.schemaArrs.find(function (item) {
              return item.schema.title === "协议参数";
            })?.schema?.properties || {};
            const protocolObj = {
              protocol: _updateCurrentDeviceInfo2.protocol,
            };
            Object.keys(protocolPropsObj).forEach(function (key) {
              protocolObj[key] = _updateCurrentDeviceInfo2[key];
            });
            var protocolParam = _this9.getStringFromObj(protocolObj);
            var pArr = protocolParam.split(";");
            var protocolIndex = -1,
              protocolNumber = -1;
            pArr.forEach(function (i, index) {
              if (i.split("=")[0] == "addr") {
                protocolIndex = index;
                protocolNumber = i.split("=")[1];
              }
            });

            _this9.deviceInfo.list.map(function (i, index) {
              if (index > _this9.smartFillIndex) {
                for (let key in protocolObj) {
                  i.formData[key] = protocolObj[key];
                }
                i.formData.limit_interval = _updateCurrentDeviceInfo2.limit_interval;
                i.formData.protocol = _updateCurrentDeviceInfo2.protocol;
                i.formData.transfer_items =
                  _updateCurrentDeviceInfo2.transfer_items;
                if (protocolIndex > -1) {
                  i.formData.addr = changeAddr(protocolNumber, index);
                }
                i.formData.transfer_items =
                  _updateCurrentDeviceInfo2.transfer_items;
                i.formData.rule_items = _updateCurrentDeviceInfo2.rule_items;
                // 删除智能填写后的
                const validateIndex = _this9.validateErrArr.findIndex(v => v === index);
                if (validateIndex > -1) {
                  _this9.validateErrArr.splice(validateIndex, 1);
                }
              }
            });
            function changeAddr(num, index) {
              return parseInt(num) + index - _this9.smartFillIndex + "";
            }
          },
        });
      },
      //保存当前的数据
      //   updateCurrentDeviceInfo: function updateCurrentDeviceInfo() {
      //     // const baseItem  = this.schemaArrs[this.deviceInfo.current].find(item => item.schema.title === '基本信息').formData;
      //     // const transferItem = this.schemaArrs[this.deviceInfo.current].find(item => item.schema['properties']['transfer_items']).formData.transfer_items;
      //     // const ruleItem = this.schemaArrs[this.deviceInfo.current].find(item => item.schema['properties']['rule_items']).formData.rule_items;
      //     // this.deviceInfo.list[this.deviceInfo.current] = Object.assign({},baseItem);
      //     // this.deviceInfo.list[this.deviceInfo.current].transfer = this.getStringFromObj(transferItem);
      //     // this.deviceInfo.list[this.deviceInfo.current].rule = this.getStringFromObj(ruleItem);
      //     return { transferParam: transferItem, ruleParam: ruleItem };
      //   },
      getStringFromObj: function getStringFromObj(obj) {
        let res = "";
        if (typeof obj === "object") {
          const keys = Object.keys(obj).sort((a, b) => { return a.length - b.length });
          keys.forEach((key)=> {
            if (typeof obj[key] === "object") {
              res += vm.getStringFromObj(obj[key]) + ";";
            } else {
              res += key + "=" + obj[key] + ";";
            }
          });
          res = res.substring(0, res.length - 1);
        }
        return res;
      },
      validateCurrentForm: async function validateCurrentForm(type) {
        return new Promise(async function(res, rej) {
          // 校验schema的几个分段表单
          var validateArr = [];
          var validateResult;
          for (let j = 0; j < vm.schemaArrs.length; j++) {
            validateArr.push(vm.$refs["form" + j][0].$$uiFormRef.validate());
          }
          await Promise.all(validateArr)
            .then(function (value) {
              validateResult = true;
              if (type == 'save') {
                vm.deviceInfo.list.forEach(function (item) {
                  for (let key in item.formData) {
                    if (
                      typeof item.formData[key] === "string" &&
                      item.formData[key].trim().length === 0
                    ) {
                      validateResult = false;
                      break;
                    }
                    if (Object.prototype.toString.call(item.formData[key]) === '[object Object]') {
                      for (let key2 in item.formData[key]) {
                        if (
                          typeof item.formData[key][key2] === "string" &&
                          item.formData[key][key2].trim().length === 0
                        ) {
                          validateResult = false;
                          break;
                        }
                      }
                    }
                  }
                });
              }
            })
            .catch(function (err) {
              validateResult = false;
            });
          res(validateResult)
        })
      }
    },
  });
  /**
   * @description 合并两个对象的属性且为深拷贝
   */
  function mergeDeep(target, source) {
    target = JSON.parse(JSON.stringify(target));
    for (let key in source) {
      if (typeof source[key] === 'object' && source[key] !== null) {
        if (!target[key]) {
          Object.assign(target, {[key]: {}});
        }
        target[key] = mergeDeep(target[key], source[key]);
      } else {
        Object.assign(target, { [key]: source[key] });
      }
    }
    return target
  }
});

//# sourceMappingURL=equip_add_schema.js.map
