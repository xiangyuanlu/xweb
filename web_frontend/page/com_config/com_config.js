/**
 * Created by zhangliang on 2016/6/22.
 */

require([
  "vue",
  "table",
  "renderTable.js",
  "i18n!page/com_config/nls/vars",
  "alert_dialog",
  "jquery",
  "validationEngine",
  "validationEngineLang",
  "simple_dialog",
], function (
  Vue,
  Table,
  renderTable,
  i18n,
  AlertDialog,
  $,
  validationEngine,
  validationEngineLang,
  SimpleDialog
) {
  var oTable = null;
  var ioListTable = null;
  var vm = new Vue({
    el: "#app",
    data: {
      i18n: i18n,
      ioData: {
        port: "",
        client_count: 0,
        connected_ips: [],
        data: [],
        enabled: 0,
      },
    },
    ready: function ready() {
      this.mounted = true;
      const { renderSerialTable, renderIOListTable } = renderTable;
      oTable = renderSerialTable(this.$els.table);
      ioListTable = renderIOListTable(this.$els.table2);
      this.updateIOListTable();
      $("body").validationEngine({
        validationEventTrigger: "keyup blur",
      });
    },
    computed: {
      enableStatus: function () {
        return this.ioData.enabled === 1;
      },
      connectIp: function () {
        return this.ioData.connected_ips.join("; ");
      },
    },
    methods: {
      toggleIOList: function () {
        if (this.enableStatus) {
          this.closeIOList();
          return;
        }
        this.enableIOList();
      },
      onEnableIOFail: function (resource_ids = []) {
        AlertDialog.confirmBox({
          title: this.i18n.tip,
          detail: `
            <div class="enable-io-fail-detail">
              <p>透传开启失败，IO口正在被以下${
                resource_ids.length
              }个设备占用：</p>
              <p>[ ${resource_ids.join("、")} ]</p>
              <p class="enable-io-fail-detail__desc">
                请前往 [<a href="/page/main/main.html?_k=xbTool" target="_blank">设备管理</a>] 停止上述设备的采集任务后，再重新开启透传。
              </p>
            </div>
          `,
          size: [500, 250],
          confirm: this.i18n.close,
        });
      },
      confirmEnableOrDisableIOList: function (port, enabled) {
        const that = this;
        const data = {
          port: port ?? that.ioData.port,
          enabled: enabled ?? that.ioData.enabled,
        };
        $.ajax({
          url: "/api/v2/system/penetrate/io",
          method: "POST",
          contentType: "application/json",
          data: JSON.stringify(data),
          success: function (res) {
            if (res.error_code === "-80") {
              that.onEnableIOFail(JSON.parse(res.error_msg || "[]"));
              return;
            } else if (res.error_code !== "00") {
              SimpleDialog.error(res.error_msg);
              return;
            }
            SimpleDialog.success(
              enabled ? that.i18n.enableSuccess : that.i18n.disableSuccess
            );
            that.updateIOListTable();
          },
          error: function (err) {
            console.error(err);
            SimpleDialog.error(
              enabled ? that.i18n.enableFail : that.i18n.disableFail
            );
          },
        });
      },
      enableIOList: function () {
        const that = this;
        AlertDialog.confirmBox({
          title: this.i18n.qyIOtc,
          detail: `<div class="io-list-dialog">
                    <form class="io-list-dialog__form">
                        <div class="io-list-dialog__label">
                            <i class="not-null">*</i>
                            <label>${this.i18n.tcpPort}：</label>
                        </div>
                        <div class="io-list-dialog__value">
                            <input value="21101" type="text" id="tcpPort" class="io-list-dialog__value-input validate[required, custom[integer],min[1],max[65535]]" data-prompt-position="topLeft" />
                        </div>
                    </form>
                  </div>`,
          confirm: this.i18n.confirm,
          cancel: this.i18n.qx,
          confirmFn: function () {
            // window.top.vm.toggleMenu("xbTool");
            if (!$(".io-list-dialog__form").validationEngine("validate")) {
              return false;
            }
            const tcpPort = +$("#tcpPort").val();
            console.log(tcpPort);
            that.confirmEnableOrDisableIOList(tcpPort, true);
            return true;
          },
        });
        $(".io-list-dialog__form").validationEngine({
          validationEventTrigger: "keyup blur",
        });
      },
      closeIOList: function () {
        const that = this;
        AlertDialog.confirmBox({
          title: this.i18n.gbIOtc,
          detail: this.i18n.gbIOtcDetail,
          confirm: this.i18n.confirm,
          cancel: this.i18n.qx,
          confirmFn: function () {
            that.confirmEnableOrDisableIOList(that.ioData.port, false);
            return true;
          },
        });
      },
      updateIOListTable: function () {
        const that = this;
        $.ajax({
          url: "/api/v2/system/penetrate/io",
          method: "GET",
          success: function (res) {
            if (res.error_code === "00") {
              ioListTable.update({
                dataSource: res.data,
              });
              const { port, client_count, connected_ips, data, enabled } = res;
              that.ioData.port = port;
              that.ioData.client_count = client_count;
              that.ioData.connected_ips = connected_ips || [];
              that.ioData.data = data;
              that.ioData.enabled = enabled;
            } else {
              console.error(res.error_msg);
            }
          },
          error: function (err) {
            console.error(err);
            //   const mockData = {
            //     error_code: "00",
            //     error_msg: "succeed",
            //     port: 22001,
            //     client_count: 5,
            //     connected_ips: [
            //       "198.168.1.100",
            //       "198.168.1.101",
            //       "198.168.1.102",
            //       "198.168.1.103",
            //       "198.168.1.104",
            //       "198.168.1.105",
            //     ],
            //     enabled: 1,
            //     data: [
            //       {
            //         name: "DI1",
            //         modbus_address: 1,
            //       },
            //     ],
            //   };
            //   ioListTable.update({
            //     dataSource: mockData.data,
            //   });
          },
        });
      },
    },
  });
});
