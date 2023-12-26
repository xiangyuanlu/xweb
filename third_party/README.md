# third_party



| 序号 |  变更时间  | 变更人 | 主要变更 | 版本 |
| :--: | :--------: | :----- | :------: | :--: |
|  1   | 2023-12-26 | 李晓强 |   初版   | 1.0  |
|      |            |        |          |      |

[TOC]

## 0.概述

​	依赖的第三方库，包括两部分，一部分为随之工程编译，另外一部分为离线静态链接(预先按平台编译)。目前xweb第三库依懒库比较杂乱，有一些无用库，还有一些库只用了很少的一部分，更有一些第三库的功能是重复，建议后面重构时可以适当精简。

## 1.源码编译

​		主要包括handy、cinatra、asio、abseil、openssl等。

## 1.预编译静态链接：

​	为了提升编译速度，部分第三库采用离线且静态链接的方式，其中静态链接且离线编译的包括(必须的)：

1. glog

2. zlib

3. minizip

4. tinyxml2

5. poco

6. abseil-cpp

7. grpc

8. libuuid(部分)

相对来说，glog、zlib、minizip、tinyxml2、libuuid编译相对简单一些，较复杂的poco、abseil-cp，最复杂为grpc。grpc编译时需要安装go的运行环境。

### 1.1 ARM32编译

​	早期已编译好，此次不涉及。理论上与ARM64类似。

### 1.2 ARM64编译

​	**编译器：**aarch64--glibc--stable-2020.08-1      **C库版本：**>=2.31

​	ARM64不怎么好编译，主要的库都要修改部分工程文件。

1）glog/zlib/minizip/tinyxml2

第一步：	cmake . -DCMAKE_BUILD_TYPE:STRING=Release -DCMAKE_C_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-gcc -DCMAKE_CXX_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-g++

第二步：当前路径下面需要的静态库复制到  thirty/libs/arm64即可。

**注意：编译失败里或都其他环境异常问题，可以删除“CMakeCache.txt”再尝试。**

2）poco

第一步：build_cmake.sh 中增加  -DPOCO_STATIC=1 编译选项，如下所示：

`cmake ../ -DPOCO_STATIC=1 -DCMAKE_BUILD_TYPE=Release $1 $2 $3 $4 $5`

第二步：	编译

`./build_cmake.sh -DCMAKE_C_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-gcc -DCMAKE_CXX_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-g++`

第三步：把 cmake-build/lib 下面需要的静态库复制到  thirty/libs/arm64即可。

3）grpc

​	第一步：构建go的环境变量，将用go环境变量加入PATH中；

​    第二步：执行如下命令编译grpc，期间会出现源码编译问题，需要搜索修改对应源码；

`cmake . -DHAVE_STD_REGEX=ON -DRUN_HAVE_STD_REGEX=1 -DCMAKE_BUILD_TYPE:STRING=Release -DCMAKE_C_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-gcc -DCMAKE_CXX_COMPILER:FILEPATH=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-g++`

   第三步：编译成功后，搜索当前目录下面的静态库，复制到 thirty/libs/arm64即可。

**注意：可以先编译AMD64平台，先修复相关源代码错误后，再来编译ARM64平台。**

4）libuuid

​     需要将libuuid相关的头文件放到/usr/include目录中。

第一步：编译

`./configure --host=aarch64-linux CC=/opt/aarch64--glibc--stable-2020.08-1/bin/aarch64-linux-gcc --enable-shared --enable-static`

第二步：编译成功后，搜索当前目录下面的静态库，复制到 thirty/libs/arm64即可。

### 1.3 AMD64编译

​	**编译器：**x86_64-linux-gnu            **C库版本：**>=2.31

​	最好编译的平台，基本上按src下面路径按顺序编译即可。

1）glog/zlib/minizip/tinyxml2/abseil-cpp

​    第一步：执行"cmake ." 编译工程；

​    第二步：编译成功后，搜索当前目录下面的静态库，复制到 thirty/libs/amd64即可。

2）poco

​	第一步：进入poco目录后，执行  ./build_cmake.sh 脚本即可；

​    第二步：编译成功后，搜索当前目录下面的静态库，复制到 thirty/libs/amd64即可

3）grpc

​	第一步：构建go的环境变量，将用go环境变量加入PATH中；

​    第二步：执行"cmake ." 编译grpc，期间会出现源码编译问题，需要搜索修改对应源码；

   第三步：编译成功后，搜索当前目录下面的静态库，复制到 thirty/libs/amd64即可。

4）libuuid(不需要)

​     需要将libuuid相关的头文件放到/usr/include目录中。



