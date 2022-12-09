# xnorth

## 介绍

​        本文档主要描述AU-C02中北向模块xnorth的软件设计，作为AU-C02软件开发设计的依据。本文讨论内容不涉及AU-C02整体软件方案的细节及硬件。

​        xnorth模块是针对当前AU-C02上的xbroker缺点进行重构。当前的xbroker由于使用go编写，存在二进制大的问题,而且采用的协议运行太重，不适宜轻量级运行.

# 软件架构

## xnorth在AU中的软件位置

```mermaid
  graph LR;
  
  web --> |request|xweb
  xweb --> |response|web
  xweb --> |resource|xboard
  xweb --> |resource|xnorth
  xweb --> |configure|xnorth
  xboard --> |value|xnorth
  xboard --> |event|xnorth
  xnorth --> |push|server1
  xnorth --> |push|server2
  xnorth --> |push|server...
```



其中AU包括xweb、xboard、xnorth三个模块。

broker为mqtt代理断。

## 软件数据流程图

### xnorth <==> xweb

xweb主要负责与web的一切人机界面的交互，北向的配置通过xweb重定向到xnroth，由xnorth进行处理。

主要交互内容有：

1. 配置管理：包含新增、更新、删除

2. 驱动配置传递：/bizmod.UpSide/PushResource

   包含新增设备、更新设备、重刷xnorth

   xweb接到web端设备新增/修改/删除等命令后，提取最新的设备信息，以json->string方式marsh后发送给xnorth，xnorth将string内容进行unmarsh后，经过各个客户端处理后，发送给各自的server。

```mermaid
sequenceDiagram
    participant xweb
    participant xnorth
    participant client
    participant server
    xweb->>xnorth:marsh resource
    xnorth->>client: unmarsh resource
    client->>server:push resource
```

### xnorth <==> xboard

xboard负责传感器的数值采集，采集到的数值marsh后传递给xnorth，由xnorth unmarsh后，传递给各个client加工后，传递给broker
```mermaid
sequenceDiagram
    participant xboard
    participant xnorth
    participant client
    participant server
    xboard->>xnorth:marsh v/e
    xnorth->>client:unmarsh v/e
    client->>server:push v/e
```


# 功能分解

## 模块划分

按照功能块，划分如下几大模块：

1、httpServer：负责uri解析和处理
   继承xweb的框架，去掉重定向、文件等模块。
   由于handy库无法模糊识别uir，因此修改onDefault函数，增加对/api/v2/.../uuid中uuid参数的提取。

2、northManager：管理北向实例列表

3、client：北向实例单元

​     client端使用interface-implement方式制定架构，接口类使用抽象类方式制定API，implement类可以包含与北向通信相关的协议，包括mqtt、snmp、modbus等，完成协议制定动作。



​     和mqtt broker通信的信息，包含：

​     1、broker ip、port、username、password

​     2、各个接口，包括connect/disconnect、publish、connectionLost、msgArrived




```mermaid
  graph LR;
  
  httpServer --> |add|northManager
  httpServer --> |update|northManager
  httpServer --> |delete|northManager
  northManager --> |r\v\e|mqttClient
  northManager --> |r\v\e|snmpClient
  northManager --> |r\v\e|modbusClient
  mqttClient --> |mqtt|mqttBroker
  snmpClient --> |snmp|snmpServer
  modbusClient --> |modbus|modbusServer
  
```



## 数据结构

### 动态注册

MQTT动态注册的CONNECT报文参数和取值结构如下。

| Key          | Value  |
| ------------ | :----: |
| mqttClientId | string |
| mqttUserName | string |
| mqttPassword | string |



### 资源上报

| resource_id | string | `protobuf:"bytes,1,opt,name=resourceID,proto3" json:"resource_id,omitempty"` |
| ----------- | ------ | ------------------------------------------------------------ |
| parent_id   | string | `protobuf:"bytes,2,opt,name=parentID,proto3" json:"parent_id,omitempty"` |
| version     | int64  | `protobuf:"varint,3,opt,name=version,proto3" json:"version,omitempty"` |
| deleted     | int32  | `protobuf:"varint,4,opt,name=deleted,proto3" json:"deleted,omitempty"` |
| attributes  | string | `protobuf:"bytes,5,opt,name=attributes,proto3" json:"attributes,omitempty"` |

attributes不再继续解编。



### 数据上报

|   接口内容   |          Topic           |
| :----------: | :----------------------: |
| ValpkgBundle | /bizmod.UpSide/PushValue |

| ResourceID | string | `protobuf:"bytes,1,opt,name=resourceID,proto3" json:"resourceID,omitempty"` |
| ---------- | ------ | ------------------------------------------------------------ |
| Value      | string | `protobuf:"bytes,2,opt,name=value,proto3" json:"value,omitempty"` |
| Status     | int32  | `protobuf:"varint,3,opt,name=status,proto3" json:"status"`   |
| Timestamp  | int64  | `protobuf:"varint,4,opt,name=timestamp,proto3" json:"timestamp,omitempty"` |

enum ResourceStatus {
​    losed = 0;
​    ready = 1;
​    error = 5;
​    default = 255;
}





### 事件上报

| 接口内容 |          Topic           |
| :------: | :----------------------: |
|  Event   | /bizmod.UpSide/PushEvent |

| GUID            | string        | `protobuf:"bytes,1,opt,name=GUID,proto3" json:"GUID,omitempty"` |
| --------------- | ------------- | ------------------------------------------------------------ |
| ResourceID      | string        | `protobuf:"bytes,2,opt,name=resourceID,proto3" json:"resourceID,omitempty"` |
| Type            | int32         | `protobuf:"varint,3,opt,name=type,proto3" json:"type,omitempty"` |
| Level           | int32         | `protobuf:"varint,4,opt,name=level,proto3" json:"level,omitempty"` |
| LifeCycle       | []*EventState | `protobuf:"bytes,6,rep,name=lifeCycle" json:"lifeCycle,omitempty"` |
| SystemType      | int32         | `protobuf:"varint,7,opt,name=systemType,proto3" json:"systemType,omitempty"` |
| QAQ_Passthrough | []byte        | `protobuf:"bytes,10086,opt,name=QAQ_Passthrough,json=QAQPassthrough,proto3" json:"QAQ_Passthrough,omitempty"` |




# 软件依赖

## mqtt

paho是mqtt的官方开源库，有很多版本，从eclipse的github站点（https://github.com/eclipse/）搜索mqtt，可以查到paho.mqtt使用各语言编写的库，各版本的特性比较如下：

![1583310343247](C:\Users\chenjunjie\AppData\Roaming\Typora\typora-user-images\1583310343247.png)

我们能用到的涉及paho.mqtt.c、paho.mqtt.cpp、paho.mqtt.embeded-c三个模块。

paho.mqtt.c是最全的版本，其余版本是在之上进行包装和阉割。经过编译成静态文件，发现C版本的大小只有300KB，不足以占用太大空间，因此可以直接使用c版本。

编译流程：

下载paho.mqtt.c，执行：

1、cmake . -DPAHO_BUILD_STATIC=TRUE

2、make

3、提取src目录下的libpaho-mqtt3c.a，并提取src目录下的MQTTClient.h、MQTTClientPersistence.h、MQTTProperties.h、MQTTReasonCodes.h、MQTTSubscribeOpts.h即可用于工程

## 断点续传

mqtt协议当启用Qos=1/2后，内部通过设置持久化级别，进行控制断点续传，其中MQTTCLIENT_PERSISTENCE_DEFAULT使用默认的持久化文件系统机制，MQTTCLIENT_PERSISTENCE_USER为用户定制化持久方案。目前采用默认的方案进行管理断点续传。

## 线程库及任务队列

每一个北向实例相当于一个任务，需要使用一条线程作为载体。

线程池在系统启动时，进行初始化，并使各个线程进入休眠，当新增一条实例时，则启动一条线程进行工作。

优秀的线程池能够根据任务的动态变化调整线程池大小。

```

```