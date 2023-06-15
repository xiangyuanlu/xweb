require([
  "jquery",
  "tab",
  "i18n!north_interface_plugin_BNorth/north_interface_BNorth_link_edit/nls/vars",
  "vue",
  "alert_dialog",
  "simple_dialog",
], function ($, tab, vars, Vue, alertDialog, simpleDialog) {
  /*解析url获取对应的参数*/
  function getUrlParams() {
    const url = new URL(window.location.href);
    const searchParams = url.searchParams;
    let tempObj = {};
    for (const [key, value] of searchParams) {
      tempObj[key] = value;
    }
    return tempObj;
  }
  window.urlParams = getUrlParams();
  $("#northName").text(window.urlParams.name);
  window.parent.$('.tab-left-list').css("display", "none");
  window.parent.$('.iframe_wrapper').css('height','100%');
  window.addEventListener('beforeunload', function() {
    window.parent.$('.tab-left-list').css("display", "");
    window.parent.$('.iframe_wrapper').css('height', 'calc(100% - 51px)')
  });
  $(".backBtn").text(vars.return)
  //创建tab
  var param = {
    tabNames: [
      vars.linkInfo,
      vars.debugLink,
      // "实时值",
      // "数据抓包",
      // "存储配置",
      // "告警记录",
      // "接口统计",
      vars.instructList,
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
  $(".c-tab__title .tabName").css("width", "auto");
  $(".contShowClass").css("height", "calc(100% - 50px)");

  $(".tabName").click(function () {});
  $(".backBtn").click(function () {
    window.location.href = "../north_interface_BNorth/north_interface_BNorth.html";
  });
});
