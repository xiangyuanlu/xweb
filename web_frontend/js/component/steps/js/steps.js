/**
 * Created by yan on 2016/4/22.
 */
define(["jquery",'css!js/component/steps/css/step'], function($) {
        defaults = {
        };
        function Step (options) {
            this.init (options);
        }
        //定义Beautifier的方法
        Step.prototype = {
            init : function (settings){
                var steps,
                    _this = this;
                /*步骤设置要大于1*/
                if(settings.length > 1){
                    steps =_this.createStep(settings);
                    return steps;
                }else{
                    alert("步骤条必须大于2！")
                }

            },
            createStep : function (arr) {
                var stepItem = '';
                var stepHead = '<div class="c-step-item c-step-item-chosed" data-order="0">' +
                                        '<span class="c-step-title">'+arr[0].title+'</span>' +
                                        '<span class="c-step-after c-step-after-chosed"></span> ' +
                                '</div>';
                var stepEnd = '<div class="c-step-item " data-order='+(arr.length-1)+'>' +
                                    '<span class="c-step-title">'+arr[arr.length-1].title+'</span> ' +
                                    '<span class="c-step-before "></span> ' +
                              '</div>';
                if(arr.length > 2){
                    for(var i = 1; i < arr.length - 1;i++){
                        stepItem +='<div class="c-step-item "  data-order='+i+'>' +
                                        '<span class="c-step-title">'+arr[i].title+'</span>' +
                                        '<span class="c-step-before"></span> ' +
                                        '<span class="c-step-after"></span> ' +
                                    '</div>'
                    }
                }
                var stepBox = '<div class="c-step-bar">'+stepHead+''+stepItem+''+stepEnd+'</div>';
                return stepBox;
            },
            /*设置状态*/
            setState : function (obj,state){
                var $obj = $(obj);
                if(!$obj.hasClass('c-step-item-'+state)){
                    $obj.addClass('c-step-item-'+state);
                    $obj.find('.c-step-after').addClass(' c-step-after-'+state);
                }
            },
            /*取消状态*/
            cancelState : function (obj,state){
                var $obj = $(obj);
                if($obj.hasClass('c-step-item-'+state)){
                    $obj.removeClass('c-step-item-'+state);
                    $obj.find('.c-step-after').removeClass(' c-step-after-'+state);
                }
            },
            /*设置每个stepbar 的宽度*/
            setWidth : function(obj,num){
                var $obj = $(obj);
                var margins = ( num - 1) * 18;
                // var _width = Math.floor(( $obj.width()-margins)/num);
                var _width = (( $obj.width()-margins)/num).toFixed(2);
                $obj.find(".c-step-item").css('width',_width+'px');
            }

        };
        //在插件中使用Step对象
        $.fn.steps = function (options) {
            var current,
                totalLength = options.length,
                stepObj = new Step(options);
            /*下一步*/
            this.nextStep = function (hasFinished){
                var barObjs = this.find('.c-step-item');
                if(hasFinished){
                    current = this.searchActiveStep()-1;
                    var currentObj = barObjs[current];
                    var nextObj = barObjs[current+1];
                    /*当前对象完成，设置为完成状态 并且设置可点击 把下一对象设置为选中状态*/
                    stepObj.cancelState(currentObj,"chosed");
                    stepObj.setState(currentObj,"finished");
                    $(currentObj).attr('state',"finished");
                    if(current<totalLength-1){
                        stepObj.setState(nextObj,"chosed");
                    }
                    if(current == totalLength-1){
                        stepObj.setState(currentObj,"chosed");
                    }
                }
            };
            /*上一步*/
            this.forwardStep = function (){
                var barObjs = this.find('.c-step-item');
                current = this.searchActiveStep()-1;
                if(current>0){
                    var currentObj = barObjs[current];
                    var forwardObj = barObjs[current-1];
                    stepObj.cancelState(currentObj,"chosed");
                    stepObj.setState(forwardObj,"chosed");
                }
            };
            /*获取当前的步骤的位置*/
            this.searchActiveStep = function (){
               return this.find('.c-step-item').index(this.find(".c-step-item-chosed"))+1;
            };
            /*点击stepbar*/
            this.handleClick = function (obj) {
               var state = $(obj).attr('state');
                if( state == 'finished'){
                    var barObjs = $(obj).parent().find('.c-step-item');
                    stepObj.cancelState(barObjs,"chosed");
                    stepObj.setState(obj,"chosed");
                }
            };
            /*初始化*/
            $(this).html(stepObj.init(options));
            /*设置元素宽度*/
            stepObj.setWidth(this,options.length );
            window.onresize = (function(){
                stepObj.setWidth(this,options.length);
            }).bind(this);
            return this;
        };
        return $.fn.steps;
    }
);