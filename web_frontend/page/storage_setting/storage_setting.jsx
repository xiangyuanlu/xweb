require([
    'jquery',
    'i18n!page/storage_setting/nls/vars',
    'vue2',
    'simple_dialog',
    'alert_dialog',
    'ajax_service'
], function($, i18n, Vue, simpleDialog, alertDialog, ajaxService) {
    var SETTING_SET = "/api/v2/storage/xtsdb/set";
    var SETTING_GET = "/api/v2/storage/xtsdb/get";


    let vm = new Vue({
        el: '#app',
        data() {
            return {
                i18n: i18n,
                storageWith:0,
                storageWithArr: [
                    {label: i18n.y, value: 1},
                    {label: i18n.n, value: 0}
                ],
                period: "1",
                storage_cycle:['1','5','10','15'],
                storage_time: ['1', '2', '3', '4', '5','6','7','8','9','10','11','12'],
                time_select: '1',
                tf_volume: '',
                use_volume: '',
                max_event: '10000',
                max_event_arr: ['1000','2000','3000','5000','8000','10000']
            }
        },
        mounted() {   
            this.init();
        },
        methods: {
            save() {
                let params = {
                    storage_switch: Number(this.storageWith),
                    period: Number(this.period),
                    storage_time: Number(this.time_select),
                    max_event: Number(this.max_event)
                };
                ajaxService.post(SETTING_SET, params).then( json => {
                    if (json.error_code == "00") {
                        simpleDialog.success( this.i18n.saveSuccess );
                        this.init()
                    }else{
                        simpleDialog.warning(json.error_msg);
                        this.storageWith = 0;
                    }
                }).catch(err => {
                    simpleDialog.error(this.i18n.saveFail);
                });
            },
            init() {
                ajaxService.get(SETTING_GET).then(json => {
                    if (json.error_code == "00") {
                        this.storageWith = Number(json.data.storage_switch);
                        this.period = json.data.period;
                        this.time_select = json.data.storage_time;
                        this.tf_volume = json.data.tf_volume===0 ? json.data.tf_volume : Number(json.data.tf_volume).toFixed(2);
                        this.use_volume = json.data.use_volume===0 ? json.data.use_volume : Number(json.data.use_volume).toFixed(2);
                        this.max_event = json.data.max_event;
                    }else{
                        simpleDialog.warning(json.error_msg);
                    }
                }).catch(err => {
                    simpleDialog.error(this.i18n.getFail);
                });
            },
            changeTime(){
                console.log(this.time_select)
            }
        }
    })

});