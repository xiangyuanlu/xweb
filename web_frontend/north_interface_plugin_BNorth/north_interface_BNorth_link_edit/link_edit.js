require([
  "jquery",
  "tab",
  "i18n!page/link_edit_AU/nls/vars",
  "vue",
  "alert_dialog",
  "simple_dialog",
], function ($, tab, vars, Vue, alertDialog, simpleDialog) {
  var url = decodeURIComponent(window.location.href); //父窗口地址
  var resource_id = getQueryString(url, "resource_id");
  /*解析url获取对应的参数*/
  function getQueryString(url, key) {
    var reValue = "";
    var ind = url.indexOf("?");
    if (ind > -1) {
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
  }
  
  //创建tab
  var param = {
    tabNames: [
      "连接信息",
      "调试连接",
      // "实时值",
      // "数据抓包",
      // "存储配置",
      // "告警记录",
      // "接口统计",
      "指令列表",
    ],
    tabContent: [
      {
        contentType: "url",
        content: "../north_interface_BNorth_link_basic/link_basic.html",
      },
      {
        contentType: "url",
        content: "../north_interface_BNorth_link_test/link_test.html",
      },
      // {
      //   contentType: "url",
      //   content: "../north_interface_BNorth_link_spot/link_spot.html",
      // },
      // {
      //   contentType: "url",
      //   content: "../north_interface_BNorth_link_data_capture/link_data_capture.html",
      // },
      // {
      //   contentType: "url",
      //   content: "../north_interface_BNorth_storage_setting/storage_setting.html",
      // },
      // {
      //   contentType: "url",
      //   content: "../north_interface_BNorth_alarm_record/alarm_record.html",
      // },
      // {
      //   contentType: "url",
      //   content: "../north_interface_BNorth_interface_statistics/interface_statistics.html",
      // },
      {
        contentType: "url",
        content: "../north_interface_BNorth_instruct_list/instruct_list.html",
      },
    ],
    parentsDiv: ".p-tab-box", //必填
    tabDirection: "cross", //标签方向，cross横向（默认），column纵
    //tabSkin: ,//皮肤
  };
  new tab(param);
  $(".c-tab__title").css("height", "50px");

  $(".tabName").click(function () {});
  $(".backBtn").click(function () {
    window.location.href = "../north_interface_BNorth/north_interface_BNorth.html";
  });
});
