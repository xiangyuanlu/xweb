/**
 * Created by xieyanmei on 2016/7/12.
 */
function createItems(param) {
    $(".p-param-content").html('');
    var param_html = '';
    var items = '';
    var label ='';
    var value_arr = [];
    for(var n = 0 ;n<params.length; n++){
        items = '';
        label = '';
        var _validate = validation(params[n].key,params[n].validate,params[n].validate_info,params[n].mandatory);
        /*label*/
        if(params[n].key != 'transfer'){
            if(params[n].mandatory){//为true为必填
                label = '<span class="p-basic-item_label">\
                                <i class="not-null">*</i>\
                                <label >'+params[n].title+'</label>\
                                <label class="colon">:</label>\
                            </span>';
            }
            else{
                label = '<span class="p-basic-item_label">\
                                <label >'+params[n].title+'</label>\
                                <label class="colon">:</label>\
                            </span>';
            }
        }
        /*内容框*/
        if(params[n].value_type == 'const'){
            if(params[n].key != 'transfer'){
                items = '<span data-key="'+params[n].key+'" class="p-paream-item_span" data-item="items">'+params[n].value+'</span>'
            }
        }else if(params[n].value_type == 'edit'){
            items = '<input class="p-paream-item_input '+_validate+'" type="text" placeholder="'+params[n].tip+'" data-key="'+params[n].key+'" data-item="items">'
        }else if(params[n].value_type == 'map'){
            if(params[n].value.indexOf("callback=")>=0){
                var fileName = params[n].value.split("/");
                var options = '';
                $.ajax({
                    url: ctx + "/device_template/"+fileName[fileName.length-1],
                    type:'GET',
                    async: false,
                    contentType: "*/*;charset=UTF-8",
                    processData: false,
                    success:function(data){
                        for(var k in data){
                            options += '<li data-val="'+data[k]+'" class="select-li">'+data[k]+'</li>'
                        }
                        items = '<span  class="p-ul-box ">\
                                            <span data-key="'+params[n].key+'" data-item="items" class="p-ul-result '+_validate+'" data-file="'+fileName[fileName.length-1]+'"></span>\
                                            <i class="select-tri-icon"></i>\
                                            <ul class="select-ul" >'+options+'</ul>\
                                        </span>';
                    }
                });
            }else{
                var values = params[n].value.split(",");
                var options1 = '';
                var target_value ;
                $.each(values,function (q,value) {
                    target_value = value.split(":");
                    options1 += '<li data-val="'+target_value[0]+'" class="select-li">'+target_value[1]+'</li>'
                });
                items = '<span  class="p-ul-box ">\
                                        <span data-key="'+params[n].key+'" data-item="items" class="p-ul-result '+_validate+'"></span>\
                                        <i class="select-tri-icon"></i>\
                                        <ul  class="select-ul" >'+options1+'</ul>\
                                 </span>';
            }
        }else if(params[n].value_type == 'list'){
            var list_value = params[n].value.split(",");
            var list_options = '';
            $.each(list_value,function (q,value) {
                list_options += '<li  class="select-li" data-val="'+value+'">'+value+'</li>'
            });
            items = '<span class="p-ul-box "">\
                                    <span data-key="'+params[n].key+'" data-item="items" class="p-ul-result '+_validate+'"></span>\
                                    <i class="select-tri-icon"></i>\
                                    <ul  class="select-ul" >'+list_options+'</ul>\
                              </span>';
        }else if(params[n].value_type == 'map,edit'){
            if(params[n].value.indexOf("callback=")>=0){
                var map_fileName = params[n].value.split("/");
                var inputSelect_map = [];
                $.ajax({
                    url: ctx + "/device_template/"+map_fileName[map_fileName.length-1],
                    type:'GET',
                    async: false,
                    contentType: "*/*;charset=UTF-8",
                    processData: false,
                    cache:false,
                    success:function(data){
                        for(var x in data){
                            inputSelect_map.push({optionsName : data[x],optionsId : x})
                        }
                        var parentClass = "inputSelect"+n;
                        var items1 = '<span class="inputSelect '+parentClass+'"  data-item="items" data-key="'+params[n].key+'" data-file="'+map_fileName[map_fileName.length-1]+'"></span>';
                        var param_html1 = '<div class="p-paream-item">'+label +items1+'</div>';
                        label = '';
                        $('.p-param-content').append(param_html1);
                        var option_map_json = {
                            optionObjs:inputSelect_map,
                            parentsDiv:"."+parentClass
                        };
                        new inputSelectBox(option_map_json);
                        $("."+parentClass).find(".inputClass").addClass(_validate);
                    }
                });
            }else{
                var map_values= params[n].value.split(",");
                var list_obj = [];
                $.each(map_values,function (q,value) {
                    target_value = value.split(":");
                    list_obj.push({optionsName : target_value[1],optionsId :target_value[0]})
                });
                var parentClass = "inputSelect"+n;
                var items1 = '<span class="inputSelect '+parentClass+' "  data-item="items" data-key="'+params[n].key+'"></span>';
                var param_html1 = '<div class="p-paream-item">'+label +items1+'</div>';
                label = '';
                $('.p-param-content').append(param_html1);
                var option_map= {
                    optionObjs:list_obj,
                    parentsDiv:"."+parentClass
                };
                new inputSelectBox(option_map);
                $("."+parentClass).find(".inputClass").addClass(_validate);
            }

        }else if(params[n].value_type == 'list,edit'){
            var list_value1 = params[n].value.split(",");
            var list_options1 = [];
            $.each(list_value1,function (q,value) {
                list_options1.push({optionsName : value,optionsId :value})
            });
            var parentClass_list = "inputSelect"+n;
            var items_list = '<span class="inputSelect '+parentClass_list+' "  data-item="items" data-key="'+params[n].key+'"></span>';
            var param_html_list= '<div class="p-paream-item">'+label +items_list+'</div>';
            label = '';
            $('.p-param-content').append(param_html_list);
            var option_list = {
                optionObjs:list_options1,
                parentsDiv:"."+parentClass_list
            };
            new inputSelectBox(option_list);
            $("."+parentClass_list).find(".inputClass").addClass(_validate);
        }
        if(label !='' && items !="" && label !='undefined'&& items !='undefined'){
            param_html += '<div class="p-paream-item">'+label +items+'</div>';
        }
    }
    $('.p-param-content').append(param_html);
    $("#linkInfo").validationEngine('attach',{
        scroll:true,
        promptPosition:"topRight: -20, 5",
        autoPositionUpdate:true,
        fadeDuration:0.2,
        focusFirstField:true

    });
}
/**
 * Created by yan on 2016/7/7.
 */
define(['vue'],function(Vue){
    var link_param = Vue.component("link-param",{
        props:{
            paramData:{
                type:Object,
                required:true
            }
        },
        template:'<div class="p-paream-item">\
                        <span class="p-basic-item_label">\
                                <i class="not-null" v-if="isRequired">*</i>\
                                <label >'+params[n].title+'</label>\
                                <label class="colon">:</label>\
                        </span>\
                        <span v-if="isConst"\
                               :data-key="paramData.key" \
                               class="p-paream-item_span" \
                               data-item="items">{{paramData.value}}\
                       </span>\
                    </div>',
        methods:{
           
        },
        computed: {

        },
        data:function(){
            return{
                flags:{
                    isConst:false,
                    isEidt:false,
                    isMap:false,
                    isMapEidt:false,
                    isList:false,
                    isListEdit:false
                }
            };
        }
    });
    return link_param;
});