#　log模块
使用log模块，可以根据需求，指定级别，输出log。

## Debugf、Infof、Warnf、Errorf、Fatalf

提供对外可调用接口



## log类

将需要解析的字符串置入JsonParson，完成解析




### static log& getLog()

获取静态log对象



### void installLog(const std::string &dir = "/tmp", logLevel level = DEBUG, bool stderr = true, int size = 2, int num = 5,int bufsecs=1);

调用程序首先使用该接口设置LOG环境参数，然后才能调用输出LOG接口。

参数：

dir: log输出文件的地址

level：log级别

stderr：是否将所有日志输出到stderr，而非文件

size: 最大日志大小（MB），如果设置为0，将默认为1

num：文件个数，当超过num个文件时，可以调用clear进行清除

bufsecs：日志最多缓存的秒数



### void clearLog()

清除log文件