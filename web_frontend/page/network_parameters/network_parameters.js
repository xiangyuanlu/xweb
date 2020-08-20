require(['jquery',
    'vue2',
    'i18n!page/network_parameters/nls/vars',
    'simple_dialog',
    'ajax_service',
    'alert_dialog'
], function ($, Vue, i18n, simpleDialog, ajax, alertDialog) {
    var GET_INFO = "/api/v2/system/network_addr";

    /**
     * 定义一个网络参数类
     * @param obj 传值对象
     * @returns {*} 最后输出的对象
     * @constructor
     */
    var Interface = function(obj){
      if(!obj || typeof obj != 'object'){
          return {
              hardname:"",
              mac: "",
              dhcp:"",
              ip: "",
              mask: "",
              gateway: "",
              dns1: "",
              dns2: ""
          };
      }
       return {
           hardname: obj.hardname?obj.hardname: "" ,
           mac: obj.mac?obj.mac: "",
           dhcp:obj.dhcp?obj.dhcp: "",
           ip: obj.ip?obj.ip: "",
           mask: obj.mask?obj.mask: "",
           gateway: obj.gateway?obj.gateway: "",
           dns1: obj.dns1?obj.dns1: "",
           dns2: obj.dns2?obj.dns2: ""
       };
    };

    // 网络配置弹窗组件
    Vue.component('v-table', {
        template:  '<div :class="{wrapmask : true}" v-cloak>' +
                        '<div class="mask">' +
                            '<div class="title">' +
                                '<h3 >{{i18n.settingserver}} | {{interface.hardname}}</h3>' +
                                '<span @click="close()">X</span>' +
                            '</div>' +
                        '<div class="tree table" style="position:relative;border:none;">' +
                            '<div class="row">' +
                                '<div class="cell">{{i18n.dhcp}}</div>' +
                                    '<div class="cell">' +
                                    '<select v-model="paramMethod.current" class="select-method" disabled>' +
                                        '<option v-for="item in paramMethod.list" :value="item.value">{{ item.label }}</option>' +
                                    '</select>' +
                                '</div>' +
                            '</div>' +
                            '<div v-show="manualData">' +
                                    '<div class="row">' +
                                        '<div class="cell">{{i18n.ip}}</div>' +
                                        '<div class="cell">' +
                                            '<div class="inputStyle">' +
                                                '<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="ip0"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput" v-model="ip1"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="ip2"/>.<input type="number" maxlength="3"   v-model="ip3"/>' +
                                            '</div>' +
                                        '</div>' +
                                    '</div>' +
                                    '<div class="row">' +
                                        '<div class="cell" >{{i18n.mask}}</div>' +
                                        '<div class="cell">' +
                                            '<div class="inputStyle">' + '<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="mask0"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput" v-model="mask1"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="mask2"/>.<input type="number" maxlength="3"    v-model="mask3"/>' +
                                            '</div>' +
                                        '</div>' +
                                    '</div>' +
                                    '<div class="row">' +
                                        '<div class="cell" >{{i18n.gateway}}</div>' +
                                        '<div class="cell">' +
                                            '<div class="inputStyle">' +
                                            '<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="gateway0"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="gateway1"/>.<input type="number" maxlength="3" @keyup="changeToNextInput"  v-model="gateway2"/>.<input type="number" maxlength="3"    v-model="gateway3"/>' +
                                            '</div>' +
                                        '</div>' +
                                    '</div>' +
                                    '<div class="row">' +
                                        '<div class="cell" >{{i18n.dns1}}</div>' +
                                        '<div class="cell">' +
                                            '<div class="inputStyle">' +
                                            '<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns1_0"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns1_1"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns1_2"/>.<input type="number" maxlength="3"  v-model="dns1_3"/>' +
                                            '</div>' +
                                        '</div>' +
                                    '</div>' +
                                    '<div class="row">' +
                                        '<div class="cell" >{{i18n.dns2}}</div>' +
                                        '<div class="cell">' +
                                            '<div class="inputStyle">' +
                                                '<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns2_0"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns2_1"/>.<input type="number" maxlength="3"  @keyup="changeToNextInput"  v-model="dns2_2"/>.<input type="number" maxlength="3"   v-model="dns2_3"/>' +
                                            '</div>' +
                                        '</div>' +
                                    '</div>' +
                            '</div>' +
                            '<span class="newLogin">{{i18n.newIpLogin}}</span>' +
                            '<div class="button">' +
                                '<button class="btn btn-cancel" type="button" @click="close()" >{{i18n.cancel}}</button>' +
                                '<button class="btn" type="button" @click="confirm()" :disabled="editDisabled">{{i18n.confirm}}</button>' +
                            '</div>' +
                        '</div>' +
                    '</div>',
        props: {
            'interface': {
                'default': function _default() {
                    return {
                        interface_id: '',
                        mac_addr: '',
                        dhcp: '0',
                        ip: '',
                        mask: '',
                        gateway: '',
                        dns1: '',
                        dns2: ''
                    };
                }
            }
        },
        data: function data() {
            return {
                ip0: '',
                ip1: '',
                ip2: '',
                ip3: '',
                mask0: '',
                mask1: '',
                mask2: '',
                mask3: '',
                gateway0: '',
                gateway1: '',
                gateway2: '',
                gateway3: '',
                dns1_0: '',
                dns1_1: '',
                dns1_2: '',
                dns1_3: '',
                dns2_0: '',
                dns2_1: '',
                dns2_2: '',
                dns2_3: '',
                _ip0: '',
                _ip1: '',
                _ip2: '',
                _ip3: '',
                _mask0: '',
                _mask1: '',
                _mask2: '',
                _mask3: '',
                _gateway0: '',
                _gateway1: '',
                _gateway2: '',
                _gateway3: '',
                _dns1_0: '',
                _dns1_1: '',
                _dns1_2: '',
                _dns1_3: '',
                _dns2_0: '',
                _dns2_1: '',
                _dns2_2: '',
                _dns2_3: '',
                _dchp: '',
                _ip: '',
                _mask: '',
                _geteway: '',
                _dns1: '',
                _dns2: '',
                ipFlag: false,
                maskFlag: false,
                gatewayFlag: true,
                dns1Flag: true,
                dns2Flag: true,
                i18n: i18n,
                editDisabled: true, // 标识编辑按钮是否可编辑
                paramMethod:{
                    current: 0,
                    list:[{ value: 0, label: i18n.manual  },{ value: 1, label: i18n.auto}]
                },
                manualData: false, // 用于标识是否是手动配置
            };
        },
        mounted: function mounted() {
            var _this = this;

            this._dhcp = this['interface'].dhcp;
            this.paramMethod.current = this._dhcp;
            var ipArr = this['interface'].ip.split('.');
            if (ipArr.length == 4) {
                this.ip0 = ipArr[0];
                this.ip1 = ipArr[1];
                this.ip2 = ipArr[2];
                this.ip3 = ipArr[3];
                this._ip0 = ipArr[0];
                this._ip1 = ipArr[1];
                this._ip2 = ipArr[2];
                this._ip3 = ipArr[3];
            } else {
                this.ip0 = '';
                this.ip1 = '';
                this.ip2 = '';
                this.ip3 = '';
                this._ip0 = '';
                this._ip1 = '';
                this._ip2 = '';
                this._ip3 = '';
            }
            var maskArr = this['interface'].mask.split('.');
            if (maskArr.length == 4) {
                this.mask0 = maskArr[0];
                this.mask1 = maskArr[1];
                this.mask2 = maskArr[2];
                this.mask3 = maskArr[3];
                this._mask0 = maskArr[0];
                this._mask1 = maskArr[1];
                this._mask2 = maskArr[2];
                this._mask3 = maskArr[3];
            } else {
                this.mask0 = '';
                this.mask1 = '';
                this.mask2 = '';
                this.mask3 = '';
                this._mask0 = '';
                this._mask1 = '';
                this._mask2 = '';
                this._mask3 = '';
            }
            var gatewayArr = this['interface'].gateway.split('.');
            if (gatewayArr.length == 4) {
                this.gateway0 = gatewayArr[0];
                this.gateway1 = gatewayArr[1];
                this.gateway2 = gatewayArr[2];
                this.gateway3 = gatewayArr[3];
                this._gateway0 = gatewayArr[0];
                this._gateway1 = gatewayArr[1];
                this._gateway2 = gatewayArr[2];
                this._gateway3 = gatewayArr[3];
            } else {
                this.gateway0 = '';
                this.gateway1 = '';
                this.gateway2 = '';
                this.gateway3 = '';
                this._gateway0 = '';
                this._gateway1 = '';
                this._gateway2 = '';
                this._gateway3 = '';
            }
            var dns1Arr = this['interface'].dns1.split('.');
            if (dns1Arr.length == 4) {
                this.dns1_0 = dns1Arr[0];
                this.dns1_1 = dns1Arr[1];
                this.dns1_2 = dns1Arr[2];
                this.dns1_3 = dns1Arr[3];
                this._dns1_0 = dns1Arr[0];
                this._dns1_1 = dns1Arr[1];
                this._dns1_2 = dns1Arr[2];
                this._dns1_3 = dns1Arr[3];
            } else {
                this.dns1_0 = '';
                this.dns1_1 = '';
                this.dns1_2 = '';
                this.dns1_3 = '';
                this._dns1_0 = '';
                this._dns1_1 = '';
                this._dns1_2 = '';
                this._dns1_3 = '';
            }
            var dns2Arr = this['interface'].dns2.split('.');
            if (dns2Arr.length == 4) {
                this.dns2_0 = dns2Arr[0];
                this.dns2_1 = dns2Arr[1];
                this.dns2_2 = dns2Arr[2];
                this.dns2_3 = dns2Arr[3];
                this._dns2_0 = dns2Arr[0];
                this._dns2_1 = dns2Arr[1];
                this._dns2_2 = dns2Arr[2];
                this._dns2_3 = dns2Arr[3];
            } else {
                this.dns2_0 = '';
                this.dns2_1 = '';
                this.dns2_2 = '';
                this.dns2_3 = '';
                this._dns2_0 = '';
                this._dns2_1 = '';
                this._dns2_2 = '';
                this._dns2_3 = '';
            }
            $(document).on('keydown', "input[type='number']", function () {
                _this.editDisabled = false;
            });
            this.$nextTick(function(){
                _this.editDisabled = true;
            });
        },
        watch: {
            'paramMethod.current':function paramMethodCurrent(val){
                this.manualData = val == 0;
                this.editDisabled = false;
            },
            mask0: function mask0() {
                if (parseInt(this.mask0) > 255) {
                    this.mask0 = '255';
                } else if (parseInt(this.mask0) < 1) {
                    this.mask0 = '1';
                }
                if (this.mask0.length > 0) {
                    if (this.mask1.length > 0 && this.mask2.length > 0 && this.mask3.length > 0) {
                        this.maskFlag = true;
                    } else {
                        this.maskFlag = false;
                    }
                } else {
                    this.maskFlag = false;
                }
            },
            mask1: function mask1() {
                if (parseInt(this.mask1) > 255) {
                    this.mask1 = '255';
                } else if (parseInt(this.mask1) < 0) {
                    this.mask1 = '0';
                }
                if (this.mask1.length > 0) {
                    if (this.mask0.length > 0 && this.mask2.length > 0 && this.mask3.length > 0) {
                        this.maskFlag = true;
                    } else {
                        this.maskFlag = false;
                    }
                } else {
                    this.maskFlag = false;
                }
            },
            mask2: function mask2() {
                if (parseInt(this.mask2) > 255) {
                    this.mask2 = '255';
                } else if (parseInt(this.mask2) < 0) {
                    this.mask2 = '0';
                }
                if (this.mask2.length > 0) {
                    if (this.mask0.length > 0 && this.mask1.length > 0 && this.mask3.length > 0) {
                        this.maskFlag = true;
                    } else {
                        this.maskFlag = false;
                    }
                } else {
                    this.maskFlag = false;
                }
            },
            mask3: function mask3() {
                if (parseInt(this.mask3) > 255) {
                    this.mask3 = '255';
                } else if (parseInt(this.mask3) < 0) {
                    this.mask3 = '0';
                }
                if (this.mask3.length > 0) {
                    if (this.mask0.length > 0 && this.mask2.length > 0 && this.mask1.length > 0) {
                        this.maskFlag = true;
                    } else {
                        this.maskFlag = false;
                    }
                } else {
                    this.maskFlag = false;
                }
            },
            gateway0: function gateway0() {
                if (parseInt(this.gateway0) > 255) {
                    this.gateway0 = '255';
                } else if (parseInt(this.gateway0) < 1) {
                    this.gateway0 = '1';
                }
                if (this.gateway0.length > 0) {
                    if (this.gateway1.length > 0 && this.gateway2.length > 0 && this.gateway3.length > 0) {
                        this.gatewayFlag = true;
                    } else {
                        this.gatewayFlag = false;
                    }
                } else if (this.gateway3.length == 0 && this.gateway0.length == 0 && this.gateway1.length == 0 && this.gateway2.length == 0) {
                    this.gatewayFlag = true;
                } else {
                    this.gatewayFlag = false;
                }
            },
            gateway1: function gateway1() {
                if (parseInt(this.gateway1) > 255) {
                    this.gateway1 = '255';
                } else if (parseInt(this.gateway1) < 0) {
                    this.gateway1 = '0';
                }
                if (this.gateway1.length > 0) {
                    if (this.gateway0.length > 0 && this.gateway2.length > 0 && this.gateway3.length > 0) {
                        this.gatewayFlag = true;
                    } else {
                        this.gatewayFlag = false;
                    }
                } else if (this.gateway3.length == 0 && this.gateway0.length == 0 && this.gateway1.length == 0 && this.gateway2.length == 0) {
                    this.gatewayFlag = true;
                } else {
                    this.gatewayFlag = false;
                }
            },
            gateway2: function gateway2() {
                if (parseInt(this.gateway2) > 255) {
                    this.gateway2 = '255';
                } else if (parseInt(this.gateway2) < 0) {
                    this.gateway2 = '0';
                }
                if (this.gateway2.length > 0) {
                    if (this.gateway1.length > 0 && this.gateway0.length > 0 && this.gateway3.length > 0) {
                        this.gatewayFlag = true;
                    } else {
                        this.gatewayFlag = false;
                    }
                } else if (this.gateway3.length == 0 && this.gateway0.length == 0 && this.gateway1.length == 0 && this.gateway2.length == 0) {
                    this.gatewayFlag = true;
                } else {
                    this.gatewayFlag = false;
                }
            },
            gateway3: function gateway3() {
                if (parseInt(this.gateway3) > 255) {
                    this.gateway3 = '255';
                } else if (parseInt(this.gateway3) < 0) {
                    this.gateway3 = '0';
                }
                if (this.gateway3.length > 0) {
                    if (this.gateway1.length > 0 && this.gateway2.length > 0 && this.gateway1.length > 0) {
                        this.gatewayFlag = true;
                    } else {
                        this.gatewayFlag = false;
                    }
                } else if (this.gateway3.length == 0 && this.gateway0.length == 0 && this.gateway1.length == 0 && this.gateway2.length == 0) {
                    this.gatewayFlag = true;
                } else {
                    this.gatewayFlag = false;
                }
            },
            dns1_0: function dns1_0() {
                if (parseInt(this.dns1_0) > 255) {
                    this.dns1_0 = '255';
                } else if (parseInt(this.dns1_0) < 1) {
                    this.dns1_0 = '1';
                }
                if (this.dns1_0.length > 0) {
                    if (this.dns1_1.length > 0 && this.dns1_2.length > 0 && this.dns1_3.length > 0) {
                        this.dns1Flag = true;
                    } else {
                        this.dns1Flag = false;
                    }
                } else if (this.dns1_3.length == 0 && this.dns1_1.length == 0 && this.dns1_2.length == 0 && this.dns1_0.length == 0) {
                    this.dns1Flag = true;
                } else {
                    this.dns1Flag = false;
                }
            },
            dns1_1: function dns1_1() {
                if (parseInt(this.dns1_1) > 255) {
                    this.dns1_1 = '255';
                } else if (parseInt(this.dns1_1) < 0) {
                    this.dns1_1 = '0';
                }
                if (this.dns1_1.length > 0) {
                    if (this.dns1_0.length > 0 && this.dns1_2.length > 0 && this.dns1_3.length > 0) {
                        this.dns1Flag = true;
                    } else {
                        this.dns1Flag = false;
                    }
                } else if (this.dns1_3.length == 0 && this.dns1_1.length == 0 && this.dns1_2.length == 0 && this.dns1_0.length == 0) {
                    this.dns1Flag = true;
                } else {
                    this.dns1Flag = false;
                }
            },
            dns1_2: function dns1_2() {
                if (parseInt(this.dns1_2) > 255) {
                    this.dns1_2 = '255';
                } else if (parseInt(this.dns1_2) < 0) {
                    this.dns1_2 = '0';
                }
                if (this.dns1_2.length > 0) {
                    if (this.dns1_1.length > 0 && this.dns1_0.length > 0 && this.dns1_3.length > 0) {
                        this.dns1Flag = true;
                    } else {
                        this.dns1Flag = false;
                    }
                } else if (this.dns1_3.length == 0 && this.dns1_1.length == 0 && this.dns1_2.length == 0 && this.dns1_0.length == 0) {
                    this.dns1Flag = true;
                } else {
                    this.dns1Flag = false;
                }
            },
            dns1_3: function dns1_3() {
                if (parseInt(this.dns1_3) > 255) {
                    this.dns1_3 = '255';
                } else if (parseInt(this.dns1_3) < 0) {
                    this.dns1_3 = '0';
                }
                if (this.dns1_3.length > 0) {
                    if (this.dns1_1.length > 0 && this.dns1_2.length > 0 && this.dns1_0.length > 0) {
                        this.dns1Flag = true;
                    } else {
                        this.dns1Flag = false;
                    }
                } else if (this.dns1_3.length == 0 && this.dns1_1.length == 0 && this.dns1_2.length == 0 && this.dns1_0.length == 0) {
                    this.dns1Flag = true;
                } else {
                    this.dns1Flag = false;
                }
            },
            dns2_0: function dns2_0() {
                if (parseInt(this.dns2_0) > 255) {
                    this.dns2_0 = '255';
                } else if (parseInt(this.dns2_0) < 1) {
                    this.dns2_0 = '1';
                }
                if (this.dns2_0.length > 0) {
                    if (this.dns2_1.length > 0 && this.dns2_2.length > 0 && this.dns2_3.length > 0) {
                        this.dns2Flag = true;
                    } else {
                        this.dns2Flag = false;
                    }
                } else if (this.dns2_3.length == 0 && this.dns2_1.length == 0 && this.dns2_2.length == 0 && this.dns2_0.length == 0) {
                    this.dns2Flag = true;
                } else {
                    this.dns2Flag = false;
                }
            },
            dns2_1: function dns2_1() {
                if (parseInt(this.dns2_1) > 255) {
                    this.dns2_1 = '255';
                } else if (parseInt(this.dns2_1) < 0) {
                    this.dns2_1 = '0';
                }
                if (this.dns2_1.length > 0) {
                    if (this.dns2_0.length > 0 && this.dns2_2.length > 0 && this.dns2_3.length > 0) {
                        this.dns2Flag = true;
                    } else {
                        this.dns2Flag = false;
                    }
                } else if (this.dns2_3.length == 0 && this.dns2_1.length == 0 && this.dns2_2.length == 0 && this.dns2_0.length == 0) {
                    this.dns2Flag = true;
                } else {
                    this.dns2Flag = false;
                }
            },
            dns2_2: function dns2_2() {
                if (parseInt(this.dns2_2) > 255) {
                    this.dns2_2 = '255';
                } else if (parseInt(this.dns2_2) < 0) {
                    this.dns2_2 = '0';
                }
                if (this.dns2_2.length > 0) {
                    if (this.dns2_1.length > 0 && this.dns2_0.length > 0 && this.dns2_3.length > 0) {
                        this.dns2Flag = true;
                    } else {
                        this.dns2Flag = false;
                    }
                } else if (this.dns2_3.length == 0 && this.dns2_1.length == 0 && this.dns2_2.length == 0 && this.dns2_0.length == 0) {
                    this.dns2Flag = true;
                } else {
                    this.dns2Flag = false;
                }
            },
            dns2_3: function dns2_3() {
                if (parseInt(this.dns2_3) > 255) {
                    this.dns2_3 = '255';
                } else if (parseInt(this.dns2_3) < 0) {
                    this.dns2_3 = '0';
                }
                if (this.dns2_3.length > 0) {
                    if (this.dns2_1.length > 0 && this.dns2_2.length > 0 && this.dns2_0.length > 0) {
                        this.dns2Flag = true;
                    } else {
                        this.dns2Flag = false;
                    }
                } else if (this.dns2_3.length == 0 && this.dns2_1.length == 0 && this.dns2_2.length == 0 && this.dns2_0.length == 0) {
                    this.dns2Flag = true;
                } else {
                    this.dns2Flag = false;
                }
            },
        },
        methods: {
            changeToNextInput: function changeToNextInput(e) {
                if (/[^\d]/.test(e.srcElement.value)) {
                    var tmpValue = e.srcElement.value.replace(/[^\d]/, '');
                    e.srcElement.value = tmpValue;
                }
                if (e.srcElement.value.length >= '3') {
                    e.srcElement.nextElementSibling.focus();
                }
            },
            updateRadio: function updateRadio() {
                this['interface'].dhcp = this.paramMethod.current;
                this.$emit('update-info');
            },
            close: function close() {
               this.$emit('close-box');
            },
            confirm: function confirm() {
                var self = this;
                var reg = /^(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])$/;
                if (this.paramMethod.current == "0") {
                    self._ip = self.ip0 + "." + self.ip1 + "." + self.ip2 + "." + self.ip3;
                    self._mask = self.mask0 + "." + self.mask1 + "." + self.mask2 + "." + self.mask3;
                    self._geteway = self.gateway0 + "." + self.gateway1 + "." + self.gateway2 + "." + self.gateway3;
                    self._dns1 = self.dns1_0 + "." + self.dns1_1 + "." + self.dns1_2 + "." + self.dns1_3;
                    self._dns2 = self.dns2_0 + "." + self.dns2_1 + "." + self.dns2_2 + "." + self.dns2_3;
                    var _gatewayFlag = self._geteway.length == 3 ? true : false;
                    var _dns1Flag = self._dns1.length == 3 ? true : false;
                    var _dns2Flag = self._dns2.length == 3 ? true : false;
                    var __gatewayFlag = false;
                    var __dns1Flag = false;
                    var __dns2Flag = false;
                    if (self.maskFlag) {
                        var maskStr = self.toBinary(self.mask0) + self.toBinary(self.mask1) + self.toBinary(self.mask2) + self.toBinary(self.mask3);
                        if (maskStr.indexOf("0") == -1) {
                            self.maskFlag = false;
                        } else {
                            var index = maskStr.indexOf("0");
                            if (index == 0) {
                                self.maskFlag = false;
                            } else {
                                if (maskStr.indexOf("1", index) == -1) {
                                    self.maskFlag = true;
                                } else {
                                    self.maskFlag = false;
                                }
                            }
                        }
                    }
                    if (self.maskFlag && self.gatewayFlag && self.dns1Flag && self.dns2Flag) {
                        if (_gatewayFlag) {
                            __gatewayFlag = true;
                        } else {
                            __gatewayFlag = reg.test(self._geteway);
                        }
                        if (_dns1Flag) {
                            __dns1Flag = true;
                        } else {
                            __dns1Flag = reg.test(self._dns1);
                        }
                        if (_dns2Flag) {
                            __dns2Flag = true;
                        } else {
                            __dns2Flag = reg.test(self._dns2);
                        }
                        if (__dns2Flag && __dns1Flag && __gatewayFlag) {
                            // 不能以127开头(用于回路测试)，不能是D类IP(224.0.0.0 - 239.255.255.255),不能为0.0.0.0/255.255.255.255
                            if (!reg.test(self._ip) || parseInt(self.ip0) == 127 || self._ip == '0.0.0.0' || self._ip == '255.255.255.255' || parseInt(self.ip0) >= 224 && parseInt(self.ip0) <= 239) {
                                simpleDialog.warning(i18n.ipWarn);
                                return;
                            }
                            $.ajax({
                                url: ctx + "/api/v2/system/network_addr",
                                type: "POST",
                                contentType: "*/*;charset=UTF-8",
                                data: JSON.stringify({
                                    "interfaces": [{
                                        "interface_id": self['interface'].interface_id,
                                        "dhcp": "0",
                                        "ip": self._ip,
                                        "mask": self._mask,
                                        "gateway": self._geteway,
                                        "dns1": self._dns1,
                                        "dns2": self._dns2
                                    }]
                                }),
                                async: false,
                                processData: false,
                                success: function success(data) {
                                    if (data.error_code == "00") {
                                        self.updateRadio();
                                        self.close();
                                        simpleDialog.success( i18n.dkszcg);
                                    } else {
                                        self['interface'].dhcp = self._dhcp;
                                        self.ip0 = self._ip0;
                                        self.ip1 = self._ip1;
                                        self.ip2 = self._ip2;
                                        self.ip3 = self._ip3;
                                        self.mask0 = self._mask0;
                                        self.mask1 = self._mask1;
                                        self.mask2 = self._mask2;
                                        self.mask3 = self._mask3;
                                        self.gateway0 = self._gateway0;
                                        self.gateway1 = self._gateway1;
                                        self.gateway2 = self._gateway2;
                                        self.gateway3 = self._gateway3;
                                        self.dns1_0 = self._dns1_0;
                                        self.dns1_1 = self._dns1_1;
                                        self.dns1_2 = self._dns1_2;
                                        self.dns1_3 = self._dns1_3;
                                        self.dns2_0 = self._dns2_0;
                                        self.dns2_1 = self._dns2_1;
                                        self.dns2_2 = self._dns2_2;
                                        self.dns2_3 = self._dns2_3;
                                        simpleDialog.error( i18n.dkszsb);
                                    }
                                }
                            });
                        } else {
                            simpleDialog.error( i18n.qsrzqsj);
                        }
                    } else {
                        simpleDialog.error(i18n.qsrzqsj);
                    }
                } else if (this.paramMethod.current == "1") {
                    $.ajax({
                        url: ctx + "/api/v2/system/network_addr",
                        type: "POST",
                        contentType: "*/*;charset=UTF-8",
                        data: JSON.stringify({
                            "interfaces": [{
                                "interface_id": self['interface'].interface_id,
                                "dhcp": "1",
                                "ip": "",
                                "mask": "",
                                "gateway": "",
                                "dns1": "",
                                "dns2": ""
                            }]
                        }),
                        async: false,
                        processData: false,
                        success: function success(data) {
                            if (data.error_code == "00") {
                                self.close();
                                simpleDialog.success(i18n.dkszcg);
                                $.ajax({
                                    url: ctx + "/api/v2/system/network_addr",
                                    type: "GET",
                                    contentType: "*/*;charset=UTF-8",
                                    async: false,
                                    success: function success(data) {
                                        if (data.error_code == "00") {
                                            self.updateRadio();
                                            netParams.interfaces = [];
                                            for (var i = 0; i < data.data.interfaces.length; i++) {
                                                netParams.interfaces.push(data.data.interfaces[i]);
                                            }
                                        }
                                    }
                                });
                            } else {
                                simpleDialog.error( i18n.dkszsb);
                            }
                        },
                        error: function error() {
                            simpleDialog.error(i18n.dkszsb);
                        }
                    });
                }
            },
            toBinary: function toBinary(item) {
                var result = parseInt(item).toString(2);
                while (result.length < 8) {
                    result = '0' + result;
                }
                return result;
            }
        }
    });

    var vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                interfaces:[], // 存放网络数据
                showEditBox: false,
                currentInterface: {},
                method: {
                    0: i18n.manual,
                    1: i18n.auto
                }
            }
        },
        mounted: function mounted() {
            this.getInfo();
        },
        methods: {
            getInfo: function getInfo(){
                var self = this;
                this.interfaces = [];
                ajax.get(GET_INFO).then(function(json){
                    if (json.error_code == "00") {
                        for (var i = 0; i < json.data.interfaces.length; i++) {
                            self.interfaces.push(json.data.interfaces[i]);
                            
                        }
                    }
                }).catch(function(err){
                    simpleDialog.error(i18n.getDataFail);
                });
            },
            editItem: function editItem(index){
                this.showEditBox = true;
                this.currentInterface = this.interfaces[index];
            },
            cancelEditEvent: function cancelEditEvent(){
                this.showEditBox = false;
            },
            getShowItem: function getShowItem(value, key){
                if(key != 'dhcp'){
                    return value && value.length > 0? value :'-';
                }
                return  this.method[value];
            }
        },
        computed:{
            // 为了获取正确展示的数据
            interfaceList: function interfaceList(){
                var arr = [];
                for(var i=0; i < this.interfaces.length ; i++){
                    arr.push(Interface(this.interfaces[i]));
                }
                return arr;
            }
        }
    });
});