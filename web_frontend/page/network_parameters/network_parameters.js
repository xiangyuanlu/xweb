require(['jquery',
    'vue2',
    'i18n!page/network_parameters/nls/vars',
    'simple_dialog',
    "alert_dialog",
    'ajax_service',
], function ($, Vue, i18n, simpleDialog, AlertDialog, ajax) {
    var GET_INFO = '/api/v2/system/network_addr';

    /**
     * 定义一个网络参数类
     * @param obj 传值对象
     * @returns {*} 最后输出的对象
     * @constructor
     */
    var Interface = function (obj) {
        if (!obj || typeof obj != 'object') {
            return {
                interface_id: '',
                hardname: '',
                mac: '',
                dhcp: '',
                ip: '',
                mask: '',
                gateway: ''
            };
        }
        return {
            interface_id: obj.interface_id || '',
            hardname: obj.hardname || '',
            mac: obj.mac || '',
            dhcp: obj.dhcp || '',
            ip: obj.ip || '',
            mask: obj.mask || '',
            gateway: obj.gateway || ''
        };
    };

    // 网络配置弹窗组件
    Vue.component('v-table', {
        template: '<div :class="{wrapmask : true}" v-cloak>' +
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
            '<div class="cell">{{i18n.mac}}</div>' +
            '<div class="cell">' +
            '<div style="letter-spacing: 3px"> {{interface.mac}}</div>' +
            '</div>' +
            '</div>' +
            '<div class="row">' +
            '<div class="cell">{{i18n.ip}}</div>' +
            '<div class="cell">' +
            '<div class="inputStyle">' +
            '<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="ip0"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="ip1"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="ip2"/>.<input type="number" maxlength="3" v-model="ip3"/>' +
            '</div>' +
            '</div>' +
            '</div>' +
            '<div class="row">' +
            '<div class="cell" >{{i18n.mask}}</div>' +
            '<div class="cell">' +
            '<div class="inputStyle">' + '<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="mask0"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="mask1"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="mask2"/>.<input type="number" maxlength="3" v-model="mask3"/>' +
            '</div>' +
            '</div>' +
            '</div>' +
            '<div class="row">' +
            '<div class="cell" >{{i18n.gateway}}</div>' +
            '<div class="cell">' +
            '<div class="inputStyle">' +
            '<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="gateway0"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="gateway1"/>.<input type="number" maxlength="3" @keyup="changeToNextInput" v-model="gateway2"/>.<input type="number" maxlength="3" v-model="gateway3"/>' +
            '</div>' +
            '</div>' +
            '</div>' +
            '</div>' +
            '<span class="newLogin">{{i18n.newIpLogin}}</span>' +
            '<div class="newLogin">* {{ i18n.ipbondingTip}}</div>' +
            '<div class="button">' +
            '<button class="btn btn-cancel" type="button" @click="close()" >{{i18n.cancel}}</button>' +
            '<button class="btn" type="button" @click="confirm()">{{i18n.confirm}}</button>' +
            '</div>' +
            '</div>' +
            '</div>',
        props: {
            'interface': {
                'default': function _default() {
                    return {
                        interface_id: '',
                        mac: '',
                        dhcp: '0',
                        ip: '',
                        mask: '',
                        gateway: ''
                    };
                }
            },
            status: 0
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
                _dchp: '',
                _ip: '',
                _mask: '',
                _geteway: '',
                ipFlag: false,
                maskFlag: false,
                gatewayFlag: true,
                i18n: i18n,
                editDisabled: true, // 标识编辑按钮是否可编辑
                paramMethod: {
                    current: 0,
                    list: [{ value: 0, label: i18n.manual }, { value: 1, label: i18n.auto }]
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

            $(document).on('keydown', "input[type='number']", function () {
                _this.editDisabled = false;
            });
            this.$nextTick(function () {
                _this.editDisabled = true;
            });
        },
        watch: {
            'paramMethod.current': function paramMethodCurrent(val) {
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
            }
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
                
                if (self.ip3 == '0' || self.ip3 == '255') {
                    simpleDialog.warning(i18n.ipWarn);
                    return;
                }
                if (this.paramMethod.current == "0") {
                    self._ip = [self.ip0, self.ip1, self.ip2, self.ip3].join('.');
                    self._mask = [self.mask0, self.mask1, self.mask2, self.mask3].join('.');
                    self._geteway = [self.gateway0, self.gateway1, self.gateway2, self.gateway3].join('.');
                    var _gatewayFlag = self._geteway.length == 3 ? true : false;
                    var __gatewayFlag = false;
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
                    if (self.maskFlag && self.gatewayFlag) {
                        if (_gatewayFlag) {
                            __gatewayFlag = true;
                        } else {
                            __gatewayFlag = reg.test(self._geteway);
                        }
                        if (__gatewayFlag) {
                            // 不能以127开头(用于回路测试)，不能是D类IP(224.0.0.0 - 239.255.255.255),不能为0.0.0.0/255.255.255.255
                            if (!reg.test(self._ip) || parseInt(self.ip0) == 127 || self._ip == '0.0.0.0' || self._ip == '255.255.255.255' || parseInt(self.ip0) >= 224 && parseInt(self.ip0) <= 239) {
                                simpleDialog.warning(i18n.ipWarn);
                                return;
                            }
                            if (!_gatewayFlag) { // 网关要么不填，填的话就必须同一个网段
                                if (!self.isEqualIPAddress(self._ip, self._geteway, self._mask)) {
                                    simpleDialog.error(i18n.isEqualIPAddress);
                                    return;
                                }
                            }
                            $.ajax({
                                url: ctx + "/api/v2/system/network_addr",
                                type: "POST",
                                contentType: "*/*;charset=UTF-8",
                                data: JSON.stringify({
                                    status: self.status,
                                    "interfaces": [{
                                        "interface_id": self['interface'].interface_id,
                                        "dhcp": "0",
                                        "ip": self._ip,
                                        "mask": self._mask,
                                        "gateway": self._geteway,
                                        "dns1": "",
                                        "dns2": ""
                                    }]
                                }),
                                success: function success(data) {
                                    if (data.error_code == "00") {
                                        self.updateRadio();
                                        self.close();
                                        simpleDialog.success(i18n.dkszcg);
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
                                        simpleDialog.error(i18n.dkszsb);
                                    }
                                },
                                error: function error() {
                                    simpleDialog.error(i18n.dkszsb);
                                }
                            });
                        } else {
                            simpleDialog.error(i18n.qsrzqsj);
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
                            status: self.status,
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
                        success: function success(data) {
                            if (data.error_code == "00") {
                                self.close();
                                simpleDialog.success(i18n.dkszcg);
                                $.ajax({
                                    url: ctx + "/api/v2/system/network_addr",
                                    type: "GET",
                                    contentType: "*/*;charset=UTF-8",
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
                                simpleDialog.error(data.error_msg);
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
            },
            /**
            * [isEqualIPAddress 判断两个IP地址是否在同一个网段]
            * @param {[String]} addr1 [地址一]
            * @param {[String]} addr2 [地址二]
            * @param {[String]} mask [子网掩码]
            * @return {Boolean} [true or false]
            */
            isEqualIPAddress (addr1,addr2,mask){
                if(!addr1 || !addr2 || !mask){
                    // 各参数不能为空
                    return false;
                }
                let res1 = [],
                    res2 = [];
                let _addr1 = addr1.split(".");
                let _addr2 = addr2.split(".");
                let _mask = mask.split(".");
                for(let i = 0; i < _addr1.length; i++){
                    res1.push(parseInt(_addr1[i]) & parseInt(_mask[i]));
                    res2.push(parseInt(_addr2[i]) & parseInt(_mask[i]));
                }
                if(res1.join(".") === res2.join(".")){
                    // 在同一个网段
                    return true;
                }else{
                    // 不在同一个网段
                    return false;
                }
            }
        }
    });

    var vm = new Vue({
        el: "#app",
        data: function data() {
            return {
                i18n: i18n,
                interfaces: [], // 存放网络数据
                showEditBox: false,
                currentInterface: {},
                method: {
                    0: i18n.manual,
                    1: i18n.auto
                },
                nextStatus: 0,
                isToggleIPBonding: false, // 是通过打开/关闭IPBonding打开的弹框
                showIpbonding: true
            }
        },
        computed: {
            specStatus() {
                return open => {
                    if (this.status === undefined) { // 初始加上未知状态，获取接口参数后再显示check状态
                        return false
                    } else {
                        return open ? !!this.status : !this.status
                    }
                }
            },
        },
        created () {
            this.getInfo();
            this.showIpbonding = !/AGO/gi.test(this.getHardware());
        },
        methods: {
            getInfo: function getInfo(status, isUpdate) {
                var _self = this;
                _self.interfaces = [];
                ajax.get(GET_INFO).then(function (json) {
                    if (json.error_code == "00") {
                        let interfaces = JSON.parse(JSON.stringify(json.data && json.data.interfaces || []));
                        // _self.$set(_self, 'interfaces', interfaces.map(item => Interface(item));
                        _self.interfaces = interfaces.map(item => Interface(item));
                        // 接口status更新延迟，导致保存成功后，页面打开关闭状态不切换，则前台做状态修改
                        if (isUpdate) {
                            _self.status = status;
                        } else {
                            _self.status = Number(json.data.status);
                        } 
                    }
                }).catch(function (err) {
                    simpleDialog.error(i18n.getDataFail);
                });
            },
            updata() {
                var status = 0;
                if (this.isToggleIPBonding) {
                    status = this.status === 1 ? 0 : 1;
                } else {
                    status = this.status;
                }
                this.getInfo(status, true);
            },
            changeIPBondingFn (e) {
                var _self = this;
                let status = Number(e.target.value);
                if (status === _self.status) return;
                if (status === 0) {
                    $("input[name='ipbonding'][value='"+ _self.status + "']").get(0).checked = true;
                    AlertDialog.confirmBox({
                        title: i18n.confirm,
                        detail: i18n.confirmDetailText,
                        confirm: i18n.confirm,
                        cancel: i18n.cancel,
                        confirmFn: function() {
                            startChange();
                        }
                    })
                } else {
                    startChange();
                }
                function startChange() {
                    let cInterface = JSON.parse(JSON.stringify(_self.interfaces[0]));
                    cInterface.interface_id = status ? 'bond0' : 'eth';
                    _self.currentInterface = cInterface;
                    _self.isToggleIPBonding = true;
                    _self.showEditBox = true;
                    _self.nextStatus = _self.status ? 0 : 1;
                }
            },
            editItem: function editItem(index) {
                this.showEditBox = true;
                this.currentInterface = this.interfaces[index];
                this.nextStatus = this.status ? 1 : 0;
            },
            cancelEditEvent: function cancelEditEvent() {
                this.showEditBox = false;
                if (this.isToggleIPBonding) {
                    this.isToggleIPBonding = false;
                } 
            },
            getShowItem: function getShowItem(value, key) {
                if (key != 'dhcp') {
                    return value && value.length > 0 ? value : '-';
                }
                return this.method[value];
            },
            getHardware() {
                var hardware = '';
                var url = "/api/v2/system/info/version";
                $.ajax({
                    type: 'GET',
                    url: url,
                    async: false,
                    success: function success(data) {
                        hardware = data.data.hardware || '';
                    },
                    error: function error() {}
                });
                return hardware;
            }
        }
    });
});
