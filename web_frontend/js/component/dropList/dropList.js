/**
 * Created by yangchunlei on 2016/11/1.
 */
'use strict';

define(['vue', 'datePicker', 'jquery', 'css!js/component/dropList/dropList.css', 'i18n!js/component/dropList/nls/vars'], function (Vue, datePicker, $, css, vars) {
    Vue.component("xb-dropdown-timepicker", {
        props: ['options', 'customTime', 'startDate', 'endDate', 'clickTime', 'ownerClass'],
        template: '\n            <div id="myComponent">\n                <input type="text" class="myInput" :class="[ownerClass]" v-model="selectText" @click="focusInput" @blur="blurInput" readonly>\n                <div class="trangleClass" @click="trigger"></div>\n                <div v-show="showOption" class="select">\n                    <div @click= "optionSelect"><div v-for="option in options" :value="option.value" class="option">{{ option.text }}</div></div>\n                    <div v-show="customTime" class="userDefined"><label>{{i18n.custom}}</label>\n                        <div class="time"><label>{{i18n.from}}</label><slot name="startDate"></slot></div>\n                        <div class="time"><label>{{i18n.to}}</label><slot name="endDate"></slot></div>\n                        <div><button class="dropListButton" @click= "getTime">{{i18n.confirm}}</button></div>\n                    </div>\n                </div>\n            </div>',
        data: function data() {
            return {
                selectText: "",
                selectValue: "",
                showOption: false,
                initSelected: "",
                i18n: vars
            };
        },
        methods: {
            optionSelect: function optionSelect(event) {
                this.selectValue = event.target.attributes.value.nodeValue;
                this.selectText = event.target.innerText;
                this.showOption = false;
                var selectOption = {
                    selectValue: this.selectValue,
                    selectText: this.selectText
                };
                this.$parent.getValue(selectOption, this.ownerClass);
            },
            getTime: function getTime() {
                this.selectText = this.startDate + "~" + this.endDate;
                this.selectValue = this.startDate + "~" + this.endDate;
                this.showOption = false;
                var selectOption = {
                    selectValue: this.selectValue,
                    selectText: this.selectText
                };
                this.$parent.getValue(selectOption, this.ownerClass);
            },
            trigger: function trigger(event) {
                //this.showOption = !this.showOption;
                /*if(this.showOption){
                 document.querySelector("#myInput").focus();
                 }*/
            },
            focusInput: function focusInput() {
                this.showOption = !this.showOption;
            },
            blurInput: function blurInput() {
                setTimeout((function () {
                    if (!this.clickTime) {
                        this.showOption = false;
                    }
                }).bind(this), 200);
            }
        },
        ready: function ready() {
            for (var option in this.options) {
                if (this.options[option].initSelected) {
                    this.selectValue = this.options[option].value;
                    this.selectText = this.options[option].text;
                }
            }
        }
    });
});

//# sourceMappingURL=dropList.js.map