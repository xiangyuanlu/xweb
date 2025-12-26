"use strict";

define([], function () {
  const schemaPasswordInput = {
    // 要解决改变输入框类型时输入框会被vue2清空内容的窘境
    data() {
      return {
        inputVal: "",
        inputType: "password",
      };
    },
    props: ["props", "value"],
    template: `<el-input ref="input1" v-model="inputVal" :type="inputType" v-bind="$attrs" v-on="$listeners">       
                <i slot="suffix" v-if="showIcon" style="cursor: pointer;" class="el-input__icon fa" :class="eyeIcon" @click="changeType"></i>
            </el-input>`,
    computed: {
      eyeIcon() {
        return this.inputType === "password" ? "fa-eye-slash" : "fa-eye";
      },
      showIcon() {
        return this.inputVal && this.inputVal.length > 0;
      },
    },
    methods: {
      changeType(e) {
        this.inputType = this.inputType === "password" ? "text" : "password";
        setTimeout(() =>{
          this.$refs.input1.focus();
        }, 0);
      },
    },
    mounted() {
        this.inputVal = this.value || "";
    },
    watch: {
      value(val) {
        this.inputVal = val || "";
      }
    }
  };
  return schemaPasswordInput;
});
