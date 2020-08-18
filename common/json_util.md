#　json_manage
Js中，一切都是对象。对象和数组是比较特殊且常用的两种类型：
* 对象表示为键值对
* 花括号保存对象
* 方括号保存数组
* 数据由逗号分隔

本文档基于Poco库进行处理Json数据，以高内聚低耦合的原则，将解析和设置两个功能以类形式分开，数组单独分开处理。
其中：
JsonParser负责将string值转化为Json对象，并提供接口读取各个对象的值，用于解析Http request的body。
JsonObject和JsonArray负责将输入的值组成Json对象和数组，并提供接口转化为string值，用于Http返回值。

## JsonParser
Json字符串解析

### E_ERROR bind(const string &contentString);
将需要解析的字符串置入JsonParson，完成解析

* 返回：成功/失败 E_ERROR


### int arrayLen(const string &arrayName);

获取名为arrayName的数组长度

* 返回：数组长度

### E_ERROR getValue(const string &key, string &value);

获取key对应的对象值

* 返回：成功/失败 E_ERROR

### E_ERROR getArrayString(const string &arrayName, int arrayIndex, string &content);

* 返回：成功/失败 E_ERROR

## JsonObject

Json对象管理单元

负责Json对象的生成、清理、转化成string

### JSON::Object getObject();

输出Json Object对象

* 返回：JSON::Object

### void addObject(const string &key, const Dynamic::Var &value);

添加JsonObject字段：key:value

* 返回：void

### void addMap(map<Dynamic::Var, Dynamic::Var> mapContent);

将map值转化成json对象中的值

* 返回：void

### string toString();

将Json Object转化为String

* 返回：string

### void clear();

清除Json Object内容

* 返回：void

## JsonArray

Json数组管理单元：负责Json数组对象的生成、清理、转化成string

### JSON::Array getArray();

输出Json Array

* 返回：JSON::Array

### void addObject(const JSON::Object &object);

添加JSON Object

* 返回：void

### void clear();

清除内容

* 返回：void

