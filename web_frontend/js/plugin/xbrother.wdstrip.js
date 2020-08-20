/**
 * Created by wanghao on 2015/8/29.
 * 温度条控件,
 * 使用方式 $("#id").wdstrip([1,2,3,4,5,29,44]);
 * 若要修改颜色,请在本控件最底层修改colorMapper
 */
!function(){
    "usc strict";

    /**
     * 温度条
     */
    $.fn.wdstrip = function(values){
        var _self = $(this);
        if(values){
        	_self.html("");
        	var len = values.length;
        	if(len>0){
        		var _sh = _self.height(); 
        		var _h = ((_sh/len)/_sh)*100;
        		
                for(var i= 0,len=values.length;i<len;i++){
                    if(i==0){
                        createNode(null,values[i],values[i+1],_self,_h);
                    }else if(i==len-1){
                        createNode(values[i-1],values[i],null,_self,_h);
                    }else{
                        createNode(values[i-1],values[i],values[i+1],_self,_h);
                    }
                }
        	}
        }
        return this;
    };

    function createNode(previous,current,next,obj,_h){
        var div = $(document.createElement("div"));
        var color = getBgColor(previous,current,next);
        div.attr("class","wstrup-node");
        div.css("background",color);
        div.css("width","100%");
        div.css("height",_h+"%");

        obj.append(div);
        /*添加tips*/
        var tips = $(document.createElement("div"));
        tips.append("<span class='wd-triangle'></span><label class='wdft'>"+current+"</label>");
        tips.attr("class","wdtips");
        tips.css("display","none");
        div.append(tips);

        div.bind("mouseenter",function(e){
            var pos = div.offset();
            tips.css("left",div.width()+16);
            tips.fadeIn("fast");
        });

        div.bind("mouseleave",function(e){
            tips.fadeOut("fast");
        });
    }

    function getMapperColor(value){
        var mpr = defaultOptions.colorMaper;
        for(var i in mpr){
            if(value==i){
                return mpr[i];
            }
        }
        if(value<0){
        	return mpr[0];
        }else if(value>53){
        	return mpr[53];
        }else{
        	return undefined;
        }
    }

    /**
     * 根据颜色值获取当前温度点样式
     * @param previous
     * @param current
     * @param next
     */
    function getBgColor(previous,current,next){
        var bgcolor = "-webkit-gradient(linear, 0% 0%, 0% 100%,";
        var pv,nv;  //实际计算出来要渐变的值
        if(previous!=null&&previous!=undefined){
            if(previous!=current){
                pv = parseInt(previous-((previous-current)/2));
            }else{
                pv = previous;
            }
        }
        if(next!=null&&next!=undefined){
            if(current!=next){
                nv = parseInt(next+((current-next)/2));
            }else{
                nv = next;
            }
        }
        var pColor = getMapperColor(pv);
        var cColor = getMapperColor(current);
        var nColor = getMapperColor(nv);

        if(pColor){
            bgcolor += "from("+pColor+"),";
        }else{
            bgcolor += "from("+cColor+"),";
        }
        if(cColor){
            bgcolor += "color-stop(0.5,"+cColor+"),";
        }
        if(nColor){
            bgcolor += "to("+nColor+")";
        }else{
            bgcolor += "to("+cColor+")";
        }
        bgcolor += ")";
        return bgcolor;
    }

    // css 中添加如下样式
    //.wdtips{
    //    position: absolute;
    //    border-radius: 20%;
    //    background-color: #fff;
    //    border:1px solid #ccc;
    //    width: 20px;
    //    height: 20px;
    //}
    //.wd-triangle{
    //    position: absolute;
    //    top: 50%;
    //    margin-top: -4px;
    //    left: -12px;
    //    display: block;
    //    width: 0;
    //    height: 0;
    //    overflow: hidden;
    //    line-height: 0;
    //    font-size: 0;
    //    background-color: rgba(0,0,0,0);
    //    border-bottom: 4px solid rgba(0,0,0,0);
    //    border-top: 4px solid rgba(0,0,0,0);
    //    border-left: none;
    //    border-right: 12px solid #E0E0E0;
    //}
    //.wdft{
    //    font-size: 12px;
    //    margin-left: 3px;
    //}
    /**
     * 颜色值配置
     */
    var defaultOptions = {
        colorMaper:{
            0:"rgb(0,91,255)",
            1:"rgb(0,101,255)",
            2:"rgb(0,111,255)",
            4:"rgb(0,121,255)",
            5:"rgb(0,131,255)",
            6:"rgb(0,141,255)",
            7:"rgb(0,151,255)",
            8:"rgb(0,161,255)",
            9:"rgb(0,171,255)",
            10:"rgb(0,181,255)",
            11:"rgb(0,221,255)",
            12:"rgb(0,231,255)",
            13:"rgb(0,241,255)",
            14:"rgb(0,251,255)",
            15:"rgb(0,255,251)",
            16:"rgb(0,255,241)",
            17:"rgb(0,255,231)",
            18:"rgb(0,255,221)",
            19:"rgb(0,255,211)",
            20:"rgb(0,255,201)",
            21:"rgb(0,255,151)",
            22:"rgb(0,255,131)",
            23:"rgb(0,255,101)",
            24:"rgb(0,255,81)",
            25:"rgb(0,255,61)",
            26:"rgb(0,255,41)",
            27:"rgb(0,255,21)",
            28:"rgb(0,255,1)",
            29:"rgb(19,255,0)",
            30:"rgb(29,255,0)",
            31:"rgb(100,255,0)",
            32:"rgb(120,255,0)",
            33:"rgb(140,255,0)",
            34:"rgb(160,255,0)",
            35:"rgb(180,255,0)",
            36:"rgb(200,255,0)",
            37:"rgb(220,255,0)",
            38:"rgb(240,255,0)",
            39:"rgb(255,255,0)",
            40:"rgb(255,200,0)",
            41:"rgb(255,120,0)",
            42:"rgb(255,110,0)",
            43:"rgb(255,100,0)",
            44:"rgb(255,90,0)",
            45:"rgb(255,80,0)",
            46:"rgb(255,70,0)",
            47:"rgb(255,60,0)",
            48:"rgb(255,50,0)",
            49:"rgb(255,40,0)",
            50:"rgb(255,30,0)",
            51:"rgb(255,20,0)",
            52:"rgb(255,10,0)",
            53:"rgb(255,0,0)"
        }
    };
}(jQuery);
