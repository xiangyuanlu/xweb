#　com_io_manage
本模块用于管理com和io的读写。


## ComManager

COM读写管理单元

### void bindFile(const string &filepath)

解析com：tty对应的json文件，得到对应的map关系，COM1：/dev/ttyS1

### E_ERROR readModesFromSystem()

从系统文件直接读取各个COM口的值

* 返回：void

### E_ERROR readModeFromCache(const string &com, string &mode)

从map值中读取com对应的mode。



## IoManager

GPIO输入输出管理单元

### E_ERROR readAllDiModeFromSystem()

直接从系统文件里读取DI值

* 返回：处理结果


### E_ERROR readDiModeFromCache(const string &di, string &mode)

从cache的map变量中读取di对应的mode

* 返回：处理结果

### E_ERROR writeDoModeToSystem(const string &doString, const string &mode)

输出mode值到do脚上

* 返回：处理结果

