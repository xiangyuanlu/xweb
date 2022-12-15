"use strict";

require([
  "vue",
  "i18n!page/north_interface/nls/vars",
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
], function (Vue, vars, $, simpleDialog, AlertDialog, ajax, loading) {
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

  var GET_LIST_URL = "/api/v2/configs/xbroker/xnorth:list"; // 获取北向平台实例出来子系统模块的配置list
  var ITEM_URL = "/api/v2/configs/xbroker/xnorth/"; // 单项配置的url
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
      interfaceListSnmp: {
        current: 0,
        list: [{ id: "", status: "", protocol: "" }],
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
      timer: null,
      progressError: false, // 使用进度条的操作请求错误标记
    },
    // 加载效果实例
    methods: {
      //切换tab事件
      toTab: function toTab(index) {
        // console.log(index);
        this.tabList.current = index;
        this.addInterfaceShow = index === 0;
        if (this.tabList.list[index].method == 1) {
          getInterface()
            .then(function (data) {
              vm.showGu = true;
              setFrameSrc(data, index);
            })
            ["catch"](function (error) {
              getCatch(error);
              setFrameSrc([], index);
            });
        } else if (this.tabList.list[index].method == 2) {
          // tab进入snmp
          this.snmpToggle = false;
          getInterfaceSnmp()
            .then(function (data) {
              vm.snmpToggle = data.enable;
              vm.showGu = false;
              setFrameSrc(data, index);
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
        this.interfaceList.current = index;
        this.frameSrc =
          this.tabList.list[this.tabList.current].url +
          "?id=" +
          encodeURIComponent(
            this.interfaceList.list[this.interfaceList.current].id
          ) +
          "&ip=" +
          encodeURIComponent(
            this.interfaceList.list[this.interfaceList.current].target
          );
      },
      checkInterfaceSnmp: function checkInterfaceSnmp(index) {
        this.interfaceListSnmp.current = index;
        this.frameSrc = this.tabList.list[this.tabList.current].url;
      },
      enableSnmp: function enableSnmp(snmpToggle) {
        if (vm.interfaceListSnmp.list[0].id) {
          var enable = !snmpToggle;
          var payload = JSON.stringify({
            id: vm.interfaceListSnmp.list[0].id,
            protocol: vm.interfaceListSnmp.list[0].protocol,
          });
          var data = {
            enable,
            payload,
          };
          if (snmpToggle) {
            vm.loadingInstance.init();
          }
          vm.progressError = false;
          if (enable) {
            // 开启要进度条
            $.ajax({
              url: "/api/v2/configs/xbroker/xnorth/status",
              type: "post",
              contentType: "*/*;charset=UTF-8",
              async: true,
              processData: false,
              data: JSON.stringify(data),
              success: function success(json) {
                if (json.error_code === "00") {
                  vm.getStatus(
                    "/api/v2/configs/xbroker/xnorth:progress?protocol=" +
                      vm.interfaceListSnmp.list[0].protocol + "&option=load"
                  ).then(function(d) {
                      vm.loadingInstance.stopLoading();
                  }).catch(function(err) {
                    vm.loadingInstance.stopLoading();
                  })
                } else {
                  simpleDialog.error(json.error_msg);
                  vm.loadingInstance.stopLoading();
                }
              },
              error: function error(error) {
                vm.progressError = true;
                vm.snmpToggle = false;
                simpleDialog.error(vars.enableFail);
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
                  setTimeout(function () {
                    if (snmpToggle) {
                      simpleDialog.success(vars.closeEnable);
                    }
                    vm.loadingInstance.stopLoading();
                  }, 1000);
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
        this.frameSrc = this.tabList.list[this.tabList.current].url;
        this.interfaceList.current = 99999999999;
        this.interfaceListSnmp.current = 99999999999;
        $(".tab-right").find("iframe").contents()[0].location.reload();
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
          // vm.interfaceList.list.forEach(item => {
          //     item.breakPoint = item.breakPoint;
          //     item.continueTime = item.continueTime == 0.5 ? vm.i18n.halfDay : item.continueTime + vm.i18n.day;
          // });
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
                _this.interfaceList.list.$set(index, item);
              }
            }
          })
          .catch(function (err) {});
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
              resolve(json.norths);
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
        return new Promise(function(resolve,reject) {
          const valueObj = $(".progress-br-value");
          const brObj = $(".progress-br-bar");
          // clearInterval(getStatus.timer);
          $("#showProcessDetail").show();
          let isPending = false;
          let current = 0;
          let total = 1;
          let firstRequest = true;
          // 初始化
          valueObj.text("0%");
          brObj.css({ width: "0%" });
          vm.progressMsg = "加载中";
          setTimeout(function () {
            request();
          }, 1000);
          function request() {
            isPending = true;
            $.ajax({
              url: progressUrl,
              type: "GET",
              contentType: "*/*;chartset=UTF-8",
              success: function success(res) {
                isPending = false;
                firstRequest = false;
                current = res.current;
                total = res.total;
                clearInterval(vm.timer);
                if (res.error_code === "00") {
                  if(res.status !== 3) {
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
                    setTimeout(function () {
                      valueObj.text("0%");
                      brObj.css({ width: "0%" });
                      $("#showProcessDetail").hide();
                      vm.progressMsg = "加载中";
                    }, 1000);
                    resolve(res.status === 2);
                    return
                  }
                  request();
                } else {
                  simpleDialog.error(res.error_msg);
                  clearInterval(vm.timer);
                  vm.timer = null;
                  valueObj.text("0%");
                  brObj.css({ width: "0%" });
                  $("#showProcessDetail").hide();
                  vm.progressMsg = "加载中";
                  resolve(false);
                  return
                }
              },
              error: function error() {
                isPending = false;
                simpleDialog.error("请求失败！");
                clearInterval(vm.timer);
                vm.timer = null;
                valueObj.text("0%");
                brObj.css({ width: "0%" });
                $("#showProcessDetail").hide();
                vm.progressMsg = "加载中";
                reject(false);
              },
            });
            if (vm.progressError) {
              reject(false);
            }
            // if (isPending && !firstRequest) {
            //   vm.timer = setInterval(function () {
            //     let greenWidth = Math.min(
            //       (current + 1) * 100 / total,
            //       Math.ceil(+valueObj.text().match(/\d+/)[0] + Math.random() * 4)
            //     );
            //     valueObj.text(parseInt(greenWidth || 0) + "%");
            //     brObj.css({ width: (greenWidth || 0) + "%" });
            //   }, 1000);
            // } else {
            //   clearInterval(vm.timer);
            // }
          }
        })
      }
    },
    ready: function ready() {
      var _this = this;
      this.getConfigInfo(this).then(function (data) {
        vm.tabList.list = data;
        getInterface()
          .then(function (data) {
            data = _this.formatJson(data);
            vm.interfaceList.list = data;
            // vm.interfaceList.list.forEach(item => {
            //     item.breakPoint = item.breakPoint ? vm.i18n.open : vm.i18n.close;
            //     item.continueTime = item.continueTime == 0.5 ? vm.i18n.halfDay : item.continueTime + vm.i18n.day;
            // });
            vm.interfaceList.list.forEach(function (i, index) {
              vm.updateItemStatus(i.id, index);
            });
            if (data.length > 0) {
              vm.frameSrc =
                vm.tabList.list[0].url +
                "?id=" +
                data[0].id +
                "&ip=" +
                data[0].target;
            } else {
              vm.frameSrc = vm.tabList.list[0].url;
            }
          })
          ["catch"](function (error) {
            getCatch(error);
          });
      });
      function fn() {
        setTimeout(function () {
          _this.interfaceList.list.forEach(function (i, index) {
            _this.updateItemStatus(i.id, index);
          });
          fn();
        }, 10 * 1000);
      }
      fn();
    },
  });

  /**
   * 设置frame的目标地址
   * @param data
   */
  function setFrameSrc(data, index) {
    vm.interfaceList.list = vm.formatJson(data);
    vm.interfaceList.current = index;

    if (data.length > 0 && index === 0) {
      vm.frameSrc =
        vm.tabList.list[vm.tabList.current].url +
        "?id=" +
        vm.interfaceList.list[0].id +
        "&ip=" +
        vm.interfaceList.list[0].target;
    } else {
      vm.frameSrc = vm.tabList.list[vm.tabList.current].url;
    }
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
        url: GET_LIST_URL,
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
      $.ajax({
        url: GET_LIST_URL + "?protocol=snmp",
        type: "GET",
        contentType: "*/*;charset=UTF-8",
        async: true,
        processData: false,
        timeout: 10000,
        success: function success(data) {
          if (data.configs[0] && data.error_code === "00") {
            var payload = data.configs[0].payload;
            // var option = payload.substring(payload.indexOf('"option"'),payload.indexOf('}",')+3);
            // payload = payload.replace(option,"");
            var payloadObj = JSON.parse(payload);
            vm.interfaceListSnmp.list[0].id = data.configs[0].ID;
            vm.interfaceListSnmp.list[0].protocol = payloadObj.protocol;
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

  function _deleteInterface(id) {
    $.ajax({
      url: ITEM_URL + encodeURIComponent(id),
      type: "DELETE",
      contentType: "*/*;charset=UTF-8",
      async: true,
      processData: false,
      success: function success(data) {
        if (data && data.error_code == "00") {
          simpleDialog.showBox({
            boxType: "ok",
            time: 3000,
            text: vars.deleteSuccess,
          });
          removeAlertDialog();
          vm.interfaceList.list.splice(vm.interfaceList.current, 1);
          if (vm.interfaceList.list.length > 0) {
            vm.interfaceList.current = 0;
            vm.frameSrc =
              vm.tabList.list[vm.tabList.current].url +
              "?id=" +
              vm.interfaceList.list[vm.interfaceList.current].id +
              "&ip=" +
              vm.interfaceList.list[vm.interfaceList.current].target;
          } else {
            vm.frameSrc = vm.tabList.list[vm.tabList.current].url;
          }
          if (vm.interfaceList.list.length >= 5) {
            vm.addInterfaceShow = false;
          } else {
            vm.addInterfaceShow = true;
          }
        }
        if (vm.interfaceList.list.length >= 5) {
          vm.addInterfaceShow = false;
        } else {
          vm.addInterfaceShow = true;
        }
      },
    });
  }

  window.showAlertDialog = function showAlertDialog(option) {
    AlertDialog.boardBox(option);
  };
  window.vm = vm;
});

//# sourceMappingURL=north_interface.js.map
