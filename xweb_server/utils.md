#　utils
提供一些通用的功能接口。

## vector<string> splitString(const string &srcStr, const string &patten)

由于std::string未携带分隔功能，此处扩展split功能。

入参：

srcStr：待切割的字符串

patten：待匹配的字符串

返回：切割后的string向量

* 若srcStr长度为0，则返回空vector

* 若srcStr中不存在patten，则返回空vector
* 使用patten切割，剩余的每段string，推入vector中，如src:123abc456abc，patten:abc，则输出["123", "456"]

