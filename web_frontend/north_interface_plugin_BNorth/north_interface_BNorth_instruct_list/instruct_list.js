"use strict";

require([
  "jquery",
  "simple_dialog",
  "alert_dialog",
  "ajax_service",
  "loading",
  "renderTable.js",
], function ($, simpleDialog, alertDialog, ajax, loading, renderTable) {
  Vue.use(ELEMENT);
  let oTable = null;
  let vm = new Vue({
    el: "#app",
    data: {
      keywords: "",
      showDialog: false,
      currentFormData: {},
      schema: {
        "properties": {
          "su_order": {
            "title": "su告警序号",
            "type": "string",
            "default": ""
          },
          "su_id": {
            "title": "SUID",
            "type": "string",
            "default": ""
          },
          "device_id": {
            "title": "设备编码",
            "type": "string",
            "default": ""
          },
          monitor_point_id: {
            "title": "监控点ID",
            "type": "string",
            "default": ""
          },
          alarm_start_time: {
            "title": "告警开始时间",
            "type": "string",
            "default": "",
            "ui:widget": "DateTimePickerWidget",
            "ui:options": {
              "style": {
                "width": "100%"
              }
            }
          },
          "alarm_end_time": {
            "title": "告警结束时间",
            "type": "string",
            "default": "",
            "ui:widget": "DateTimePickerWidget",
            "ui:options": {
              "style": {
                'width': "100%"
              }
            }
          },
          "alarm_trigger_value": {
            "title": "告警触发值",
            "type": "string",
            "default": "420"
          },
          "alarm_level": {
            "title": "告警级别",
            "type": "string",
            "enum": ["0", "1", "2", "3", "4"],
            "enumNames": ["0", "1", "2", "3", "4"],
            "default": "1"
          },
          "alarm_flag": {
            "title": "告警标志",
            "type": "string",
            "enum": ["0", "1"],
            "enumNames": ["0", "1"],
            "default": "0"
          },
          "alarm_time_text": {
            "title": "告警时间标准文本",
            "type": "string",
            "default": "线电压Uab过高（420V）"
          }
        }
      },
      formProps: {
        labelPosition: "right",
        labelWidth: "148px",
        labelSuffix: "",
      }, // 表单的初始化样式属性
    },
    computed: {
      disabledConfirmButtonStyle: function () {
        return;
      },
    },
    methods: {
      formMountedFun() {},
      editInstruct() {
        this.showDialog = true;
      },
      closeDialog() {
        this.showDialog = false;
      },
      confirmEdit() {
        this.closeDialog();
      },
    },
    created() {},
    mounted() {
      oTable = renderTable(this.$refs.table);
    },
  });
  window.vm = vm;
});
