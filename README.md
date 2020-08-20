# 注意事项

## 构建

```shell
# 构建armv5tejl平台(彩虹C)版本xweb
make arm

# 构建centos(通用 linux)平台版本xweb
make x86
```

## 问题记录

### make x86找不到uuid/uuid.h

```shell
#yum install e2fsprogs-devel
#yum install uuid-devel
yum install libuuid-devel
```



# RainbowC_02接口设计

## 静态文件代理

* page
* js
* 环境信息`[GET]/api/v2/system/info/env.js`
* 主题信息`[POST]/api/v2/cmdb/resources/items`
* 版权信息`[GET]/api/v2/system/page_info`
* 版本信息`[GET]/api/v2/system/info/version`——需带`Content-Type:application/json`

##　系统配置

### 系统授权

#### 获取序列号

浏览器访问AU时，通过此接口获取授权状态，若已授权，则跳转至登录界面，否则打开授权界面，要求上传授权文件进行授权操作

* 请求格式

```shell
[GET]/api/v2/system/authorization
```

* 返回格式

**注: 返回默认带`error_code`与`error_msg`，后续不再做解释**

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"sn": "32131234132321313432",
		"status": 1
	}
}
```

| 字段   | 类型   | 说明                          | 备注 |
| ------ | ------ | ----------------------------- | ---- |
| sn     | string | 序列号                        |      |
| status | bool   | 是否已授权，0:未授权,1:已授权 |      |

#### 上传授权文件

```shell
[POST]/api/v2/system/authorization
```

| 字段        | 类型 | 是否必填 | 说明     | 备注 |
| ----------- | ---- | -------- | -------- | ---- |
| upload_file | file | 是       | 授权文件 |      |

#### 设备授权/更改授权

后续设备授权也使用授权文件进行管理

```shell
[POST]/api/v2/system/authorization
```

| 字段        | 类型 | 是否必填 | 说明     | 备注 |
| ----------- | ---- | -------- | -------- | ---- |
| upload_file | file | 是       | 授权文件 |      |



### 用户登录

#### 登录

密码用明文可能存在安全性问题，这点KE也一样，再议。返回session_id直接由前端存Cookie，带Cookie请求方可正常访问，session_id缓存在内存中，重启后需重新登录。

* 请求格式

```shell
[POST]/api/v2/auth/sso/login
```

```json
{
    "account": "admin",
    "password": encrypted("123456")
}
```

| 字段     | 类型   | 是否必填 | 说明                 | 备注         |
| -------- | ------ | -------- | -------------------- | ------------ |
| account  | string | 是       | 授权文件             | 固定 admin   |
| password | string | 是       | 用户密码加密后的结果 | 加密算法待定 |

* 返回格式

'#'注掉的内容不需要返回

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
        "id": 1,
		"status": "10",
		"name": "系统管理员",
        "account": "admin",
		"session": "XSS_sODZzY6m67filloFkn04u8vovYp9Z99gt2f4bXIwd0DooVg"
		#"roles": {
		#	"1": "系统管理员"
		#},
		#"mobile": "00000000000",
		#"remark": "",
		#"departments": {
		#	"1": "GU"
		#},
		#"email": "admin@xxx.com",
		#"add_info": "",
		#"phone": "",
		#"user_level": "10",
		#"login_type": "",
		#"time_period": {
		#
		#},
		#"password": "cd8056e87f0a3dd066b0dfb0b9ae3b9169461e0e",
		#"last_change_password_time": 0,
		#"default_user": 10,
		#"fax": "",
		#"lock_time": 0
	}
}
```

| 字段    | 类型   | 说明        | 备注                      |
| ------- | ------ | ----------- | ------------------------- |
| id      | int    | 用户ID      | 固定 1                    |
| status  | string | 用户状态    | 固定 10                   |
| name    | string | 用户名      | 固定 系统管理员           |
| account | string | 用户账户    | 固定 admin                |
| session | string | 登录session | 使用客户端IP+账号加密产生 |

#### 注销

* 请求格式(带Cookie请求，服务端删除Cookie即可)

```shell
[POST]/api/v2/auth/sso/logout
```

```json
{
    "session": "XSS_sODZzY6m67filloFkn04u8vovYp9Z99gt2f4bXIwd0DooVg"
}
```

| 字段    | 类型   | 是否必填 | 说明        | 备注           |
| ------- | ------ | -------- | ----------- | -------------- |
| session | string | 是       | 登录session | 从Cookie中获取 |

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```

#### <font color=#FF0000>TODO: 修改密码</font>

* 请求格式

```shell
[POST]/api/v2/auth/employee/change_password
```

```json
{
	"old_password": "123456",
	"new_password": "new123456"
}
```

| 字段         | 类型   | 是否必填 | 说明   | 备注 |
| ------------ | ------ | -------- | ------ | ---- |
| old_password | string | 是       | 旧密码 |      |
| new_password | string | 是       | 新密码 |      |

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```



#### ~~设置IP白名单~~

设置白名单之后可不登录访问接口(用于KE做集中管理)

* 请求格式(带Cookie请求)

```
[POST]/api/sys/whitelist
```

```json
{
    "ip": "192.168.3.100"
}
```



### *<u>~~系统升级~~</u>*

升级方案有待商议，AU的资源极其有限，不宜上传太大的文件，升级之后相关文件需要删除掉

#### 获取当前版本信息

* 请求格式

```shell
[GET]/api/v2/sys/version/info
```

* 返回格式

```json
{
    "version": "1.0.1",
    "modules": [
        {
            "module": "xconfig",
            "version": "1.0.0"
        },
        {
            "module": "xboard",
            "version": "1.0.0"
        },
        {
            "module": "xnorth",
            "version": "2.0.0"
        }
    ],
    "upgrade_log": [
        {
            "time": "2019-07-18 12:00:00",
            "from": "1.0.0",
            "to": "1.0.1"
        }
    ]
}
```

| 字段        | 类型     | 说明       | 备注 |
| ----------- | -------- | ---------- | ---- |
| version     | string   | 系统版本号 |      |
| modules     | []object | 模块列表   |      |
| `module`    | string   | 模块名称   |      |
| `version`   | string   | 模块版本   |      |
| upgrade_log | []object | 升级日志   |      |
| `time`      | string   | 时间       |      |
| `from`      | string   | 升级前版本 |      |
| `to`        | string   | 升级后版本 |      |

#### 上传升级文件

- 请求格式

```shell
[POST]/api/v2/sys/version/upload
```

| 字段 | 类型 | 是否必填 | 说明     | 备注 |
| ---- | ---- | -------- | -------- | ---- |
| file | file | 是       | 升级文件 |      |

- 返回格式

```json
{
    "version": {
        "from": "1.0.0",
        "to": "1.0.1"
    },
    "modules": [
        {
            "module": "xconfig",
            "version": {
                "from": "1.0.0",
                "to": "1.0.1"
            }
        },
        {
            "module": "xboard",
            "verison": {
                "from": "1.0.0",
                "to": "1.0.1"
            }
        },
        {
            "module": "xnorth",
            "version": {
                "from": "2.0.0",
                "to": "2.0.1"
            }
        }
    ]
}
```

| 字段          | 类型     | 说明           | 备注 |
| ------------- | -------- | -------------- | ---- |
| version       | object   | 系统版本号升级 |      |
| `from`        | string   | 升级前版本     |      |
| `to`          | string   | 目标版本       |      |
| modules       | []object | 模块列表       |      |
| **`module`**  | string   | 模块名称       |      |
| **`version`** | object   | 模块版本       |      |
| `from`        | string   | 升级前版本     |      |
| `to`          | string   | 目标版本       |      |

#### 执行升级

启动一个后台脚本，执行升级动作，替换相关文件，然后重启系统

```shell
[GET]/api/v2/sys/version/upgrade
```

#### ~~设置升级服务器~~

在级联部署的场景下，可以考虑将升级包放在上层服务器，AU*定时检测*，或手动触发，从中心服务器自动获取更新并升级，此方案待议

### TODO: 备份还原

#### 系统备份(配置导出)

* 请求格式

使用`GET`请求，直接将配置导出，系统除北向以外的所有配置，都是放在`xbrother/app/xtemplate`目录下的，直接压缩此目录至`/tmp/backup.tar.gz`，然后直接通过接口下载

```shell
[GET]/api/v3/system/backup/export
```



#### 系统还原(配置导入)

```json
[POST]/api/v3/system/backup/import
```



### 系统操作

#### 重启

对于重启操作需请求之后立即返回，异步重启

* 请求格式

```shell
[POST]/api/v2/system/reboot_system
```

```json
{
    "commands": "reboot_system"
}
```

| 字段     | 类型   | 是否必填 | 说明         | 备注                    |
| -------- | ------ | -------- | ------------ | ----------------------- |
| commands | string | 是       | 需要做的操作 | reboot_system: 重启系统 |

- 返回格式

```json
{
	"data": {
		"commands_exec_result": "success",
		"time_consuming": "420"
	},
	"error_code": "00",
	"error_msg": "Succeed"
}
```

| 字段                 | 类型   | 说明         | 备注 |
| -------------------- | ------ | ------------ | ---- |
| commands_exec_result | string | 命令执行结果 |      |
| time_consuming       | string | 耗时         |      |

#### ~~关机~~



### 设置时间

#### 获取当前时间

* 请求格式

```shell
[GET]/api/v2/system/time_info
```

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"current_time": "2019-08-02 10:32:39 星期五",
		"time_zone": "40",
		"time_server": "192.168.5.91",
		"last_update_time": "2019-07-23 19:36:09",
		"update_status": "0",
		"auto_update": false
	}
}
```

| 字段         | 类型   | 说明         | 备注 |
| ------------ | ------ | ------------ | ---- |
| current_time | string | 当前时间     |      |
| sync_method  | string | 时间同步方式 |      |
| time_zone    | string | 时区         |      |

#### 设置指定时间

* 请求格式

```
[POST]/api/v2/system/time_info
```

```json
{
	"current_time": "2019-07-19 11:19:58",
	"sync_method": "0",
	"time_zone": "40"
}
```

| 字段         | 类型   | 是否必填 | 说明         | 备注 |
| ------------ | ------ | -------- | ------------ | ---- |
| current_time | string | 是       | 当前时间     |      |
| sync_method  | string | 是       | 时间同步方式 |      |
| time_zone    | string | 是       | 时区         |      |

- 返回格式

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

#### 设置时间同步

* 请求格式

```shell
[POST]/api/v2/system/time_sync
```

```json
{
	"time_server": "192.168.3.100",
	"auto_update": true,
	"now_update": true
}
```

| 字段        | 类型   | 是否必填 | 说明         | 备注                      |
| ----------- | ------ | -------- | ------------ | ------------------------- |
| time_server | string | 是       | 时钟服务器   |                           |
| auto_update | bool   | 是       | 时间同步方式 |                           |
| now_update  | bool   | 是       | 现在更新     | 没有ntpdate指令，可能不行 |

- 返回格式

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

### 网络配置

```shell
ifconfig eth0 192.168.5.225 netmask 255.255.255
```

#### 获取当前网络配置

* 请求格式

```shell
[GET]/api/v2/system/network_addr
```

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"interfaces": [{
			"interface_id": "eth0",
            "hardname": "LAN1",
			"dhcp": "0",
			"gateway": "192.168.3.1",
			"ip": "192.168.3.223",
			"mac": "00:1f:f2:11:ea:9d",
			"mask": "255.255.255.0",
            "dns1": "",
			"dns2": ""
		}]
	}
}
```

| 字段         | 类型   | 说明           | 备注      |
| ------------ | ------ | -------------- | --------- |
| interface_id | string | 网口号         |           |
| hardname     | string | 硬件网口名称   |           |
| dhcp         | string | 是否自动获取IP | 0=否,1=是 |
| ip           | string | IP地址         |           |
| mac          | string | MAC地址        |           |
| mask         | string | 子网掩码       |           |
| gateway      | string | 网关           |           |
| dns1         | string | DNS1           |           |
| dns2         | string | DNS2           |           |

#### 更改网络配置

* 请求格式

```shell
[POST]/api/v2/system/network_addr
```

```json
{
	"interfaces": [{
		"interface_id": "eth0",
		"dhcp": "0",
		"ip": "192.168.3.223",
		"mask": "255.255.255.0",
		"gateway": "192.168.3.1",
		"dns1": "...",
		"dns2": "..."
	}]
}
```

| 字段         | 类型   | 是否必填 | 说明           | 备注               |
| ------------ | ------ | -------- | -------------- | ------------------ |
| interface_id | string | 是       | 网口号         | 仅可修改eth0(固定) |
| dhcp         | int    | 是       | 是否自动获取IP | 在彩虹A上没必要    |
| ip           | string | 是       | IP地址         | 需校验             |
| mask         | string | 是       | 子网掩码       | 需校验             |
| gateway      | string | 否       | 网关           | 需校验             |
| dns1         | string | 否       | DNS1           | `...`表示未配置    |
| dns2         | string | 否       | DNS2           | `...`表示未配置    |

* 返回格式

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

### 操作日志

#### 操作日志查询

* 请求格式

```shell
[POST]/api/v2/system/op_record
```

```json
{
	"where": [{
		"terms": [{
			"field": "time",
			"operator": "gt",
			"value": "2018-09-03 11:12:34"
		},
		{
			"field": "time",
			"operator": "lt",
			"value": "2019-09-02 11:12:36"
		}]
	}],
	"sorts": [{
		"field": "time",
		"type": "DESC"
	}],
	"page": {
		"number": 1,
		"size": 20
	}
}
```

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"records": [{
			"id": 1,
			"user": "admin",
			"module": "工程配置",
			"type": "更新",
			"ip": "192.168.4.163",
			"desc": "更新串口参数",
			"result": "成功",
			"time": "2019-09-02 11:07:44"
		},
		{
			"id": 2,
			"user": "admin",
			"module": "系统配置",
			"type": "登录",
			"ip": "192.168.4.163",
			"desc": "系统登录",
			"result": "成功",
			"time": "2019-09-02 11:07:02"
		}],
		"page": {
			"size": 20,
			"number": 1,
			"total": 2
		}
	}
}
```

#### TODO: 操作日志导出

直接导出`oplog.db`文件，可使用`navicat`，`sqlite3`等工具查看

```shell
[GET]/api/v3/system/oplog/export
```



## 工程配置

### 硬件配置

#### 获取当前硬件配置

此处硬件配置指串口的工作模式(RS232/RS485)，IO口的工作模式(电流型/电压型)

* 请求格式

```shell
[GET]/api/v2/system/mode
```

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"com": [{
			"com": "COM1",
			"mode": "0"
		},
		{
			"com": "COM2",
			"mode": "0"
		}],
		"io": [{
			"io": "AI/DI1",
			"mode": "0"
		},
		{
			"io": "AI/DI2",
			"mode": "0"
		},
		{
			"io": "AI/DI3",
			"mode": "0"
		},
		{
			"io": "AI/DI4",
			"mode": "0"
		}],
        "do": {
			"do_oe": "0",
        	"do_le": "1"
        }
	}
}
```

| 字段    | 类型     | 说明                                           | 备注                                                         |
| ------- | -------- | ---------------------------------------------- | ------------------------------------------------------------ |
| com     | []object | 串口列表                                       |                                                              |
| `com`   | string   | 串口编号                                       |                                                              |
| `mode`  | string   | 串口工作模式：`0=RS485;1=RS232`                |                                                              |
| io      | []object | IO口列表                                       |                                                              |
| `io`    | string   | IO口编号                                       |                                                              |
| `mode`  | string   | IO口工作模式：`0=电压型;1=电流型`              |                                                              |
| do      | object   | DO口工作状态                                   |                                                              |
| `do_oe` | string   | do_oe状态: `0: 使能输出;1:关闭输出`            | do_oe为1的情况下，DO口输出不受控制                           |
| `do_le` | string   | do_le状态: `0:锁存状态(默认);1:同步状态(透传)` | do_le为0的情况下，DO口输出为上次设定的值(锁存)，do_le为1的情况下，DO输出可由系统控制 |

#### 修改硬件配置

* 请求格式

```
[POST]/api/v2/system/mode
```

```json
{
	"com": [{
		"com": "COM1",
		"mode": "0"
	},
	{
		"com": "COM2",
		"mode": "1"
	}],
	"io": [{
		"io": "AI/DI1",
		"mode": "0"
	},
	{
		"io": "AI/DI2",
		"mode": "0"
	},
	{
		"io": "AI/DI3",
		"mode": "0"
	},
	{
		"io": "AI/DI4",
		"mode": "0"
	}],
    "do": {
		"do_oe": "0",
        "do_le": "1"
    }
}
```

| 字段    | 类型     | 是否必填 | 说明                                           | 备注                                                         |
| ------- | -------- | -------- | ---------------------------------------------- | ------------------------------------------------------------ |
| com     | []object | 是       | 串口列表                                       |                                                              |
| `com`   | string   | 是       | 串口编号                                       |                                                              |
| `mode`  | string   | 是       | 串口工作模式：`0=RS232;1=RS485`                |                                                              |
| io      | []object | 是       | IO口列表                                       |                                                              |
| `io`    | string   | 是       | IO口编号                                       |                                                              |
| `mode`  | string   | 是       | IO口工作模式：`0=电压型;1=电流型`              |                                                              |
| do      | []object | 是       | 蓄电池                                         | 保留                                                         |
| `do_oe` | string   | 是       | do_oe状态: `0: 使能输出;1:关闭输出`            | do_oe为1的情况下，DO口输出不受控制                           |
| `do_le` | string   | 是       | do_le状态: `0:锁存状态(默认);1:同步状态(透传)` | do_le为0的情况下，DO口输出为上次设定的值(锁存)，do_le为1的情况下，DO输出可由系统控制 |

- 返回格式

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

### 驱动管理

出厂可考虑不带任何驱动，在驱动管理过程中更新当前可选的驱动列表，**程序启动时需扫描已有驱动放在drivers表中，后续相关信息直接从drivers表中取即可**

#### 获取设备点表列表

- 请求格式

```shell
[POST]/api/v2/driver/query
```

```json
{
	"s_context": "",
	"page": {
		"number": 1,
		"size": 20
	}
}
```

| 字段      | 类型   | 是否必填 | 说明       | 备注 |
| --------- | ------ | -------- | ---------- | ---- |
| s_context | string | 是       | 查询字符串 |      |
| page      | object | 是       | 分页参数   |      |



- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"drivers": [{
            "name": "Xbrother/温湿度/TH03",
			"device_type": "2.5.14.1.1.1.2",
            "board_type": "2.5.14.1.1.1.2",
			"debug_status": 0,
			"device_info": "基础设施/环境空调/温湿度检测/深圳市共济科技股份有限公司/Xbrother/所有系列/TH03",
			"file_name": "2_5_14_1_1_1_2.xlsx",
			"protocol": "modbusRTU",
			"up_time": 1565602807
		}],
		"page": {
			"number": 1,
			"size": 20,
			"total": 1
		}
	}
}
```

| 字段        | 类型   | 说明     | 备注         |
| ----------- | ------ | -------- | ------------ |
| device_type | string | 设备类型 |              |
| board_type  | string | 板卡类型 | 兼容原有接口 |
| file_name   | string | 模板文件 |              |
| protocol    | string | 协议类型 |              |
| up_time     | string | 更新时间 |              |

#### 驱动文件上传

- 请求格式

```shell
[POST]/api/v2/driver/import
```

| 字段   | 类型 | 是否必填 | 说明     | 备注 |
| ------ | ---- | -------- | -------- | ---- |
| driver | file | 是       | 驱动文件 |      |

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
    "data": {
        "devices": [
            {
                "resource_id": "0_101",
                "name": "温湿度",
                "device_type": "2.5.14.1.1.1.2"
            },
            {
                "resource_id": "0_102",
                "name": "温湿度",
                "device_type": "2.5.14.1.1.1.2"
            }
        ]
    }
}
```

* 通知到采集，查询出关联设备

```shell
[POST]/update
```

```
{
	"resource_id": ["0_1", "0_2"]
}
```

- TODO: 通知到北向

将相关的设备与测点通知到北向

```shell
[POST]/bizmod.UpSide/PushResource
```

```json
{"resource_id": "0_1", "parent_id": "project_root", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温湿度\", \"device_type\": \"2.7.9.243.1.1.1\", \"ci_type\": \"2\", \"template_page\":{\"templateType\":\"\"},...}"}\r\n
{"resource_id": "0_1_1_1_0", "parent_id": "0_1", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温度\", \"ci_type\": \"3\", \"mapper\": \"\",  \"data_source\": \"0\",...}"}\r\n
...
```



#### 驱动删除

- 请求格式

```shell
[DELETE]/api/v2/driver/del?device_type=2.5.14.1.1.1.2&confirm=1
```

| 字段        | 类型   | 是否必填 | 说明                                 | 备注   |
| ----------- | ------ | -------- | ------------------------------------ | ------ |
| device_type | string | 是       | 设备类型                             |        |
| confirm     | int    | 否       | 确认删除，主要针对已经添加设备的情况 | 1:确认 |

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
    "data": {
        "result": 1,
        "devices": [
            {
                "resource_id": "0_101",
                "name": "温湿度",
                "device_type": "2.5.14.1.1.1.2"
            },
            {
                "resource_id": "0_102",
                "name": "温湿度",
                "device_type": "2.5.14.1.1.1.2"
            }
        ]
    }
}
```

| 字段    | 类型     | 说明                       | 备注                                             |
| ------- | -------- | -------------------------- | ------------------------------------------------ |
| result  | int      | 删除结果,0:未删除;1:已删除 | 存在已添加的设备时通常不允许直接删除(需二次确认) |
| devices | []object | 本驱动相关设备列表         |                                                  |

- TODO: 通知到北向



#### 获取驱动模板信息

* 请求格式

```shell
[GET]/api/v3/driver/info?device_type=2.5.14.1.1.1.2
```

* 返回格式

```json
{
	"error_msg": "Succeed",
	"error_code": "00",
	"data": {
        "device_type": "2.5.14.1.1.1.2",
		"desc": "温湿度TH03",
		"limit_interval": "50",
		"name": "温湿度TH03",
        "protocol": "modbus",
        "transfer": [
            "ComTransfer",
            "TcpTransfer"
        ]
	}
}
```

| 字段           | 类型     | 说明         | 备注                                |
| -------------- | -------- | ------------ | ----------------------------------- |
| device_type    | string   | 模板类型     | 与前端交互部分将统一使用device_type |
| protocol       | string   | 协议类型     |                                     |
| transfer       | []string | 通信参数信息 | 使用字符串数组                      |
| name           | string   | 驱动名称     |                                     |
| desc           | string   | 驱动描述     |                                     |
| limit_interval | string   | 最小间隔(ms) |                                     |

#### 获取驱动分组信息

- 请求格式

```shell
[GET]/api/v3/driver/groups
```

- 返回格式

```json
{
	"error_msg": "Succeed",
	"error_code": "00",
	"data": {
		"groups": [{
			"device_type": "2.5.14.1.1.1.2",
			"desc": "共济/TH03/温湿度"
		},
		{
			"device_type": "2.4.14.7.1.8.1",
			"desc": "艾默生/NETSURE501CAA/直流电源"
		}]
	}
}
```

| 字段        | 类型   | 说明     | 备注                                |
| ----------- | ------ | -------- | ----------------------------------- |
| device_type | string | 模板类型 | 与前端交互部分将统一使用device_type |
| desc        | string | 分组描述 |                                     |

### TODO: 协议描述文件管理

#### 获取协议列表

* 请求示例

```shell
[GET]/api/v3/protocol/list?number=1&size=20
```

* 返回示例

```shell
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"protocols": [{
			"name": "modbus",
            "desc": "modbus协议",
			"agent": "ModbusAgent",
			"version": "1.0.0",
			"updated_at": 1565602807,
			"builtin": 1
		}, {
			"name": "xxxx",
            "desc": "拓展协议",
			"agent": "ModbusAgent",
			"version": "1.0.0",
			"updated_at": 1565602807,
			"builtin": 1
		}],
		"page": {
            "number": 1,
            "size": 20,
            "total": 2
		}
	}
}
```

| 字段       | 类型   | 说明                | 备注             |
| ---------- | ------ | ------------------- | ---------------- |
| name       | string | 协议名称            |                  |
| desc       | string | 协议描述            |                  |
| agent      | string | 代理组件            |                  |
| version    | string | 版本号              |                  |
| updated_at | int    | 更新时间            |                  |
| builtin    | int    | 是否内置，0:否,1:是 | 内置协议不可删除 |

#### 导入协议描述文件

* 请求格式

```
[POST]/api/v3/protocol/import
```

| 字段     | 类型 | 是否必填 | 说明         | 备注   |
| -------- | ---- | -------- | ------------ | ------ |
| protocol | file | 是       | 协议描述文件 | *.json |

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```

#### 删除协议

- 请求格式

```
[DELETE]/api/v3/protocol/delete?name=modbus
```

| 字段 | 类型   | 是否必填 | 说明     | 备注 |
| ---- | ------ | -------- | -------- | ---- |
| name | string | 是       | 协议名称 |      |

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```



### TODO: 采集组件管理

#### 获取采集组件列表

- 请求示例

```shell
[GET]/api/v3/plugin/list?number=1&size=20
```

- 返回示例

```shell
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"agents": [{
			"name": "ModbusAgent",
            "desc": "modbus代理组件",
			"plugin": "modbus.so",
			"version": "1.0.0",
			"updated_at": 1565602807,
			"builtin": 1
		}, {
			"name": "XxxxAgent",
            "desc": "拓展代理",
			"plugin": "xxxx.so",
			"version": "1.0.0",
			"updated_at": 1565602807,
			"builtin": 0
		}],
		"page": {
            "number": 1,
            "size": 20,
            "total": 2
		}
	}
}
```

| 字段       | 类型   | 说明                | 备注             |
| ---------- | ------ | ------------------- | ---------------- |
| name       | string | 协议名称            |                  |
| desc       | string | 协议描述            |                  |
| plugin     | string | 代理组件二进制实体  |                  |
| version    | string | 版本号              |                  |
| updated_at | int    | 更新时间            |                  |
| builtin    | int    | 是否内置，0:否,1:是 | 内置组件不可删除 |

#### 导入采集组件——文件句柄被占用怎么办?

**注意： 若组件之前存在(更新的情况)，需kill掉xboard进程，由syswatch自动拉起来**

- 请求格式

```
[POST]/api/v3/plugin/import
```

| 字段   | 类型 | 是否必填 | 说明         | 备注                      |
| ------ | ---- | -------- | ------------ | ------------------------- |
| plugin | file | 是       | 协议描述文件 | *.tgz，需包含相关描述文件 |

上传的`.tgz`文件中的目录结构如下：

```shell
./
|- desc.json
|- plugins
    |- modbus.so
    |- lecs.so
|- config_ui.json
```

其中，`desc.json`为描述文件，一包可以包含多个插件，格式如下:

```json
{
	"agents": [{
		"name": "ModbusAgent",
		"desc": "modbus代理组件",
		"plugin": "modbus.so",
		"version": "1.0.0",
		"md5": "e4c8ca544819d0ba77efadee87ac55ff",
		"updated_at": 1565602807,
		"builtin": 1
	},
	{
		"name": "LecsAgent",
		"desc": "电总协议代理组件",
		"plugin": "lecs.so",
		"version": "1.0.0",
		"md5": "ae991cee4d0767eb9878b23c709884dc",
		"updated_at": 1565602807,
		"builtin": 1
	}],
    "config_ui": "merge"
}
```

其中，md5是指定插件的md5校验和，用于校验上传的包的完整性，`config_ui`表示`config_ui.json`的更新方式: `"merge":合并，"cover":覆盖，"":不更新`

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```

#### 删除拓展代理

- 请求格式

```
[DELETE]/api/v3/plugin/delete?name=ModbusAgent
```

| 字段 | 类型   | 是否必填 | 说明     | 备注 |
| ---- | ------ | -------- | -------- | ---- |
| name | string | 是       | 协议名称 |      |

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```



### 北向配置

北向服务端口: `6000`

#### 获取北向配置列表

* 请求格式

```shell
[GET]/api/v2/configs/xbroker/xnorth:list
```

* 重定向

* 从北向服务获取北向配置列表

```json
[GET]/api/v2/configs/xbroker/xnorth:list
```

```json
{
  "configs": [
    {
      "ID": "xnorth",
      "name": "标准服务",
      "template_uri": "xbroker/xnorth/xnorth_xbt",
      "payload": "{\"target\":\"192.168.3.236\",\"name\":\"RB-C\",\"guid\":\"RB-C\"}"
    }
  ]
}

```



#### 新增北向配置

```shell
[POST]/api/v2/configs/xbroker/xnorth
```

```json
{
  "ID": "xnorth",
  "name": "标准服务",
  "template_uri": "xbroker/xnorth/xnorth_xbt",
  "payload": "{\"target\":\"192.168.3.236\",\"name\":\"RB-C\",\"guid\":\"RB-C\"}"
}
```



### *串口工具*

#### 获取串口列表

- 请求格式

```shell
[GET]/api/v2/system/comlist
```



- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": {
		"/dev/ttyS1": "COM1",
		"/dev/ttyS2": "COM2",
		"/dev/ttyS3": "COM3",
		"/dev/ttyS4": "COM4",
		"/dev/ttyS5": "COM5",
		"/dev/ttyS6": "COM6",
		"/dev/ttyS7": "COM7",
		"/dev/ttyS8": "COM8",
		"/dev/ttyS9": "COM9",
		"/dev/ttyS10": "COM10"
	}
}
```

| 字段         | 类型   | 说明               | 备注              |
| ------------ | ------ | ------------------ | ----------------- |
| error_code   | string | 错误码             | 成功返回 '00'     |
| error_msg    | string | 错误信息           | 成功返回'Success' |
| data         | object | 返回数据内容       |                   |
| `/dev/ttyS*` | string | 硬件到串口名称映射 |                   |

#### 串口发送

```
[POST]/api/v2/tools/com/msg
```

```json
{
	"com": "/dev/ttyUSB4",
	"baudrate": "9600",
	"databits": "8",
	"stopbits": "1",
	"parity": "None",
	"flow_control": "None",
	"timeout": "1000",
	"send_code_type": "0",
	"ignore_space": true,
	"recv_code_type": "0",
	"msg": "01 03 00 00 02 AA AA",
	"check": {
		"type": "0",
		"start_byte": "1",
		"end_mark": "",
		"parameters": {

		}
	}
}
```

| 字段           | 类型   | 是否必填 | 说明         | 备注 |
| -------------- | ------ | -------- | ------------ | ---- |
| com            | string | 是       | 真实硬件名   |      |
| baudrate       | string | 是       | 波特率       |      |
| databits       | string | 是       | 数据位       |      |
| stopbits       | string | 是       | 停止位       |      |
| parity         | string | 是       | 校验位       |      |
| flow_control   | string | 是       | 流控         |      |
| timeout        | string | 是       | 超时         | 保留 |
| send_code_type | string | 是       | 输入编码方式 |      |
| ignore_space   | bool   | 是       | 忽略空格     |      |
| recv_code_type | string | 是       | 输出编码方式 |      |
| msg            | string | 是       | 发送消息     |      |
| check          | object | 是       | 校验         |      |
| `type`         | string | 是       | 类型         |      |
| `start_byte`   | string | 是       | 开始位       |      |
| `end_mark`     | string | 是       | 停止标志     |      |
| `parameters`   | object | 是       | 参数列表     |      |

### 网络调试工具

#### 消息发送

```
[POST]/api/v2/tools/tcp/msg
```

```json
{
	"ip": "192.168.5.150",
	"port": "21001",
	"timeout": "1000",
	"send_code_type": "0",
    "recv_code_type": "0",
	"ignore_space": true,
	"msg": "01 03 00 00 02 AA AA"
}
```

| 字段           | 类型   | 是否必填 | 说明         | 备注 |
| -------------- | ------ | -------- | ------------ | ---- |
| ip             | string | 是       | 真实硬件名   |      |
| port           | string | 是       | 波特率       |      |
| timeout        | string | 是       | 超时         | 保留 |
| send_code_type | string | 是       | 输入编码方式 |      |
| ignore_space   | bool   | 是       | 忽略空格     |      |
| recv_code_type | string | 是       | 输出编码方式 |      |
| msg            | string | 是       | 发送消息     |      |

### ~~存储配置~~



## 工程组态

AU上不需要支持空间

### 获取界面配置

用于动态指示界面上的元素如何渲染，也可考虑使用通用配置解析

* 请求格式

```shell
[GET]/device_template/config_ui.json
```



### 新增设备



```shell
create_device <device_type> <name>
```

* 请求格式

```shell
[POST]/api/v3/project/device/new
```

```json
{
    "devices": [
        {
            "device_type": "2.5.14.1.1.1.2",
            "name": "温湿度",
            "limit_interval": 1000,
            "protocol": "protocol=modbusRTU;addr=1",
            "transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
        },
        {
            "device_type": "2.5.14.1.1.1.2",
            "name": "温湿度",
            "limit_interval": 1000,
            "protocol": "protocol=modbusRTU;addr=2",
            "transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
        }
	]
}
```



| 字段        | 类型   | 是否必填 | 说明     | 备注                     |
| ----------- | ------ | -------- | -------- | ------------------------ |
| device_type | string | 是       | 设备类型 |                          |
| name        | string | 是       | 设备名称 |                          |
| transfer    | string | 否       | 通信参数 | 为空默认使用模板中的内容 |

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success",
    "data": {
        "devices": [
            {
                "resource_id": "0_101",
                "device_type": "2.5.14.1.1.1.2",
                "name": "温湿度",
                "transfer": "transfer=VirtualTransfer"
            },
            {
                "resource_id": "0_102",
                "device_type": "2.5.14.1.1.1.2",
                "name": "温湿度",
                "transfer": "transfer=VirtualTransfer"
            }
        ]
    }
}
```

| 字段          | 类型   | 说明             | 备注              |
| ------------- | ------ | ---------------- | ----------------- |
| error_code    | string | 错误码           | 成功返回 '00'     |
| error_msg     | string | 错误信息         | 成功返回'Success' |
| data          | object | 返回数据内容     |                   |
| `resource_id` | string | 返回新建的设备ID |                   |

* 通知到采集

```shell
[POST]/update
```

```json
{
	"resource_id": ["0_101", "0_102"]
}
```

* TODO: 通知到北向

独立此段逻辑，以处理通用北向不存在的情况

```shell
[POST]/bizmod.UpSide/PushResource
```

```json
{"resource_id": "0_1", "parent_id": "project_root", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温湿度\", \"device_type\": \"2.7.9.243.1.1.1\", \"ci_type\": \"2\", \"template_page\":{\"templateType\":\"\"},...}"}\r\n
{"resource_id": "0_1_1_1_0", "parent_id": "0_1", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温度\", \"ci_type\": \"3\", \"mapper\": \"\",  \"data_source\": \"0\",...}"}\r\n
...
```



### 删除设备

新版AU上考虑支持ID复用，删除设备的时候将设备ID归还，以便下次复用

```shell
delete_device <deviceID>
```

- 请求格式

```shell
[DELETE]/api/v3/project/device/delete?resource_id=0_101
```

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success"
}
```

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

- 通知到采集

```shell
[DELETE]/delete?resource_id=0_101
```

* TODO: 通知到北向

<font color=red>通知到北向与新增设备使用同一个接口，唯一的区别是将deleted字段置为1</font>

```shell
[POST]/bizmod.UpSide/PushResource
```

```json
{"resource_id": "0_1", "parent_id": "project_root", "version": "0", "deleted": 1, "attributes": "{\"name\": \"温湿度\", \"device_type\": \"2.7.9.243.1.1.1\", \"ci_type\": \"2\", \"template_page\":{\"templateType\":\"\"},...}"}\r\n
{"resource_id": "0_1_1_1_0", "parent_id": "0_1", "version": "0", "deleted": 1, "attributes": "{\"name\": \"温度\", \"ci_type\": \"3\", \"mapper\": \"\",  \"data_source\": \"0\",...}"}\r\n
...
```



### 修改设备信息

```shell
rename <deviceID>
modify_transfer <deviceID> <newTransfer>
```

- 请求格式

```shell
[POST]/api/v3/project/device/update
```

```json
{
    "devices": [
        {
            "resource_id": "0_101",
            "device_type": "2.5.14.1.1.1.2",
            "name": "温湿度",
            "protocol": "protocol=modbusRTU;addr=1",
            "limit_interval": 1000,
            "transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
        },
        {
            "resource_id": "0_102",
            "device_type": "2.5.14.1.1.1.2",
            "name": "温湿度",
            "protocol": "protocol=modbusRTU;addr=2",
            "limit_interval": 1000,
            "transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
        }
	]
}
```

| 字段           | 类型   | 是否必填 | 说明         | 备注           |
| -------------- | ------ | -------- | ------------ | -------------- |
| resource_id    | string | 是       | 设备ID       |                |
| name           | string | 否       | 设备名称     | 为空默认不修改 |
| transfer       | string | 否       | 通信参数     | 为空默认不修改 |
| protocol       | string | 否       | 协议信息     | 为空默认不修改 |
| limit_interval | int    | 否       | 最小采集间隔 | 为空默认不修改 |

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success"
}
```

| 字段        | 类型   | 说明             | 备注              |
| ----------- | ------ | ---------------- | ----------------- |
| error_code  | string | 错误码           | 成功返回 '00'     |
| error_msg   | string | 错误信息         | 成功返回'Success' |
| data        | object | 返回数据内容     |                   |
| `device_id` | string | 返回新建的设备ID |                   |

- TODO: 通知到采集，**异步通知**

```shell
[POST]/update
```

```json
{
	"resource_id": ["0_101", "0_102"]
}
```

- TODO: 通知到北向

```shell
[POST]/bizmod.UpSide/PushResource
```

```json
{"resource_id": "0_1", "parent_id": "project_root", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温湿度\", \"device_type\": \"2.7.9.243.1.1.1\", \"ci_type\": \"2\", \"template_page\":{\"templateType\":\"\"},...}"}\r\n
{"resource_id": "0_1_1_1_0", "parent_id": "0_1", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温度\", \"ci_type\": \"3\", \"mapper\": \"\",  \"data_source\": \"0\",...}"}\r\n
...
```



### 启动/停止采集

* 请求格式

```shell
[PUT]/api/v3/project/device/status/control
```

```json
{
    "resource_id": ["0_101", "0_102"],
    "is_collect": 1
}
```

| 字段        | 类型     | 是否必填 | 说明         | 备注          |
| ----------- | -------- | -------- | ------------ | ------------- |
| resource_id | []string | 是       | 设备ID       |               |
| is_collect  | int      | 是       | 是否启动采集 | 0:停止,1:启动 |

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success"
}
```

* 通知到采集

```shell
[POST]/status
```

```json
{
    "resource_id": ["0_101", "0_102"],
    "is_collect": 1
}
```



### 查看设备信息

```shell
# 显示设备详细信息
info <deviceID>
# 显示测点详细信息，测点不需实例化，直接从驱动获取，包含名称，状态，实时值
childinfo <deviceID>
```

#### 获取设备列表

```shell
list_device
```

- 请求格式

```shell
[GET]/api/v3/project/device/list?number=1&size=10000
```

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Success",
	"data": {
		"devices": [{
			"resource_id": "0_101",
			"ci_type": "2",
			"name": "虚拟设备1",
            "is_collect": 1,
            "limit_interval": 1000,
			"device_type": "2.6.1.1.1.1.1",
			"protocol": "protocol=modbusRTU;addr=1",
			"transfer": "transfer=VirtualTransfer"
		},
		{
			"resource_id": "0_102",
			"ci_type": "2",
			"name": "虚拟设备2",
            "is_collect": 1,
            "limit_interval": 1000,
			"device_type": "2.6.1.1.1.1.1",
			"protocol": "protocol=modbusRTU;addr=1",
			"transfer": "transfer=VirtualTransfer"
		}],
		"page": {
			"number": 1,
			"size": 10000,
			"total": 2
		}
	}
}
```

| 字段          | 类型   | 说明         | 备注              |
| ------------- | ------ | ------------ | ----------------- |
| error_code    | string | 错误码       | 成功返回 '00'     |
| error_msg     | string | 错误信息     | 成功返回'Success' |
| data          | object | 返回数据内容 |                   |
| `resource_id` | string | 设备ID       |                   |
| `ci_type`     | string | 资源类型     |                   |
| `name`        | string | 设备名称     |                   |
| `device_type` | string | 设备类型     |                   |
| `protocol`    | string | 协议参数     |                   |
| `transfer`    | string | 通信参数     |                   |

#### 获取设备列表(只给采集使用)

```shell
[GET]/api/v3/xboard/device/list
```

```json
{
  "boards": [
   {
      "resource_id": "0_102",
      "name": "SF6-2500",
      "board_type": "2.7.9.243.1.1.1",
      "protocol": "protocol=modbusRTU;addr=1",
      "is_collect": 1,
      "limit_interval": 1000,
      "transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
    }
  ]
}
```

#### 获取设备信息(只给采集使用)

- 请求格式

```shell
[GET]/api/v3/xboard/device/info?resource_id=0_101
```

- 返回格式

```json
{
	"resource_id": "0_101",
	"name": "SF6-2500",
	"board_type": "2.7.9.243.1.1.1",
	"protocol": "protocol=modbusRTU;addr=1",
	"is_collect": 1,
	"limit_interval": 1000,
	"transfer": "transfer=TcpTransfer;ip=192.168.3.129;port=21008;timeout=30000"
}
```

| 字段           | 类型   | 说明         | 备注                                |
| -------------- | ------ | ------------ | ----------------------------------- |
| resource_id    | string | 设备ID       |                                     |
| name           | string | 设备名称     |                                     |
| board_type     | string | 板卡类型     | 对应device_type，内部使用board_type |
| protocol       | string | 协议         |                                     |
| transfer       | string | 通信参数     |                                     |
| is_collect     | int    | 采集状态     | 0:停止,1:启动                       |
| limit_interval | string | 最小采集间隔 | 单位: ms                            |



#### 获取设备信息

* 请求格式

```shell
[GET]/api/v3/project/device/info?resource_id=0_101
```

* 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success",
    "data": {
        "resource_id": "0_101",
        "name": "虚拟设备1",
        "device_type": "2.7.9.243.1.1.1",
        "protocol": "protocol=modbusRTU;addr=1",
        "transfer": "transfer=VirtualTransfer",
        "is_collect": 1,
        "limit_interval": 1000
    }
}
```

| 字段          | 类型   | 说明         | 备注              |
| ------------- | ------ | ------------ | ----------------- |
| error_code    | string | 错误码       | 成功返回 '00'     |
| error_msg     | string | 错误信息     | 成功返回'Success' |
| data          | object | 返回数据内容 |                   |
| `resource_id` | string | 设备ID       |                   |
| `name`        | string | 设备名称     |                   |
| `transfer`    | string | 通信参数     |                   |

#### 获取设备当前状态

采集服务端口: `6100`

- 请求格式

```shell
[GET]/api/v3/project/device/status?resource_id=0_1,0_2
```

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Success",
	"data": [{
		"error_code": 101,
		"is_collect": false,
		"name": "",
		"resource_id": "0_2",
		"status": 31
	},
	{
		"error_code": 101,
		"is_collect": false,
		"name": "",
		"resource_id": "0_1",
		"status": 31
	}]
}
```

| 字段          | 类型   | 说明         | 备注                                    |
| ------------- | ------ | ------------ | --------------------------------------- |
| error_code    | string | 错误码       | 成功返回 '00'                           |
| error_msg     | string | 错误信息     | 成功返回'Success'                       |
| data          | object | 返回数据内容 |                                         |
| `resource_id` | string | 设备ID       |                                         |
| `status`      | string | 设备状态     | 0:通信中断;1:正常30:停止采集;31加载失败 |
| `is_collect`  | string | 数据时间     |                                         |

* 从采集获取设备状态

```
[GET]/status?resource_id=0_1,0_2
```

```json
{
	"data": [{
		"error_code": 101,
		"is_collect": false,
		"name": "",
		"resource_id": "0_3",
		"status": 31
	},
	{
		"error_code": 101,
		"is_collect": false,
		"name": "",
		"resource_id": "0_3",
		"status": 31
	}],
	"error_code": "00",
	"error_msg": "Success"
}
```



#### 获取设备测点列表

设备测点列表按照map_ids进行排序，如：'1_2_0'与'2_1_0'，按下划线'_'分隔之后，第一位权重最高，第二位次之，第三位最低

- 请求格式

```shell
[GET]/api/v3/project/device/children?resource_id=0_101
```

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Success",
	"data": [{
		"resource_id": "0_101_1_1_0",
		"id": "1",
		"map_ids": "1_1_0",
		"name": "虚拟测点1",
		"spot_type": "1",
		"ci_type": "3",
        "mapper": ""
	},
	{
		"resource_id": "0_101_2_1_0",
		"id": "2",
		"map_ids": "1_1_0",
		"name": "虚拟测点2",
		"spot_type": "1",
		"ci_type": "3",
        "mapper": "0=关;1=开"
	}]
}
```

| 字段          | 类型     | 说明         | 备注              |
| ------------- | -------- | ------------ | ----------------- |
| error_code    | string   | 错误码       | 成功返回 '00'     |
| error_msg     | string   | 错误信息     | 成功返回'Success' |
| data          | []object | 返回数据内容 |                   |
| `resource_id` | string   | 测点ID       |                   |
| `name`        | string   | 设备名称     |                   |
| `id`          | string   | 序号         |                   |
| `spot_type`   | string   | 测点类型     |                   |
| `ci_type`     | string   | 资源类型     |                   |

#### 获取设备测点状态

- 请求格式

```shell
[GET]/api/v3/project/device/children/status?resource_id=0_101
```

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success",
    "data": [
        {
            "resource_id": "0_101_1_1_0"，
        	"status": 1,
        	"timestamp": 1563539035,
        	"real_value": "23.1"
        }，
        {
            "resource_id": "0_101_2_1_0"，
        	"status": 1,
        	"timestamp": 1563539035,
        	"real_value": "1"
        }
    ]
}
```

| 字段          | 类型     | 说明         | 备注              |
| ------------- | -------- | ------------ | ----------------- |
| error_code    | string   | 错误码       | 成功返回 '00'     |
| error_msg     | string   | 错误信息     | 成功返回'Success' |
| data          | []object | 返回数据内容 |                   |
| `resource_id` | string   | 测点ID       |                   |
| `status`      | int      | 状态         |                   |
| `timestamp`   | int      | 数据时间     |                   |
| `real_value`  | string   | 实时值       |                   |

* 从采集获取数据，**采集的输出直接使用标准化ID，此处不再需要做ID转换**

```shell
[GET]/value?resource_id=0_101&debug_id=de427434365111e9896a0050563ff0cf
```

```json
{
	"data": {
		"board_id": "0_101",
		"version": "1.0",
		"spots": [{
			"time": 1550806095,
			"value": "-83.93941497802734",
			"resource_id": "0_101_1_1_0"
            "status": 1
		}],
		"debug_id": "de427434365111e9896a0050563ff0cf"
	}
}
```



#### 获取指定测点状态

- 请求格式

```shell
[POST]/api/v3/project/device/spots/value
```

```json
{
    "resource_id": "0_101",
    "spots": [
        "0_101_1_1_0",
        "0_101_2_1_0"
    ]
}
```



- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success",
    "data": [
        {
            "resource_id": "0_101_1_1_0",
        	"status": 1,
        	"timestamp": 1563539035,
        	"real_value": 23.1
        },
        {
            "resource_id": "0_101_2_1_0",
        	"status": 1,
        	"timestamp": 1563539035,
        	"real_value": 1
        }
    ]
}
```

| 字段          | 类型   | 说明         | 备注              |
| ------------- | ------ | ------------ | ----------------- |
| error_code    | string | 错误码       | 成功返回 '00'     |
| error_msg     | string | 错误信息     | 成功返回'Success' |
| data          | object | 返回数据内容 |                   |
| `resource_id` | string | 测点ID       |                   |
| `status`      | int    | 测点状态     |                   |
| `timestamp`   | int    | 数据时间     |                   |
| `real_value`  | string | 当前值       |                   |

- 从采集获取数据，**采集的输出直接使用标准化ID，此处不再需要做ID转换**

```shell
[POST]/value
```

request:

```json
{
    "resource_id": "0_101",
    "spots": [
        "0_101_1_1_0",
        "0_101_2_1_0"
    ]
}
```

response:

```json
{
	"data": {
		"board_id": "0_101",
		"version": "1.0",
		"spots": [{
			"time": 1550806095,
			"value": "-83.93941497802734",
			"resource_id": "0_101_1_1_0",
            "status": 1
		},
		{
			"time": 1550806095,
			"value": "-83.93941497802734",
			"resource_id": "0_101_1_2_0",
            "status": 1
		}],
		"debug_id": "de427434365111e9896a0050563ff0cf"
	}
}
```



### 测试连接

- 请求格式

```shell
[GET?]/api/v3/project/device/test?resource_id=0_1
```

- 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": [{
		"err_code": 1,
		"err_msg": "参数错误",
		"operate": "打开端口"
	}]
}
```

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

* 调用采集接口

```shell
[GET]/test?resource_id=0_1
```

* 返回

```json
{
	"error_code": "00",
	"error_msg": "Succeed",
	"data": [{
		"operate": "打开端口",
		"err_code": 0,
		//0通过；1异常
        "err_msg": "正常"
	},
	{
		"operate": "发送命令1",
		"err_code": 0,
		//0通过；1异常
        "err_msg": "收发正常"
	}]
}
```



### TODO: 设备测点控制

- 请求格式

```shell
[POST]/api/v3/project/device/spot/control
```

```json
{
    "resource_id": "0_1_3_1_0",
    "value": "24"
}
```

- 返回格式

```json
{
    "error_code": "00",
    "error_msg": "Success"
}
```

| 字段       | 类型   | 说明     | 备注              |
| ---------- | ------ | -------- | ----------------- |
| error_code | string | 错误码   | 成功返回 '00'     |
| error_msg  | string | 错误信息 | 成功返回'Success' |

* 调用采集接口(同步)

```shell
[POST]/control
```

```json
{
  "resource_id": "0_1_3_1_0",
  "value":"24"
}
```



### 设备信息导入导出

客户端工具使用上述接口实现，因表格大小不可控，防止撑爆AU，必须控制输入

```shell
export_device
import_device
```

### TODO: 设备测点统计

#### 设备数量统计

* 请求格式

```shell
[GET]/api/v3/project/device/count
```

* 返回格式

```json
{
	"data": {
		"count": 2
	},
	"error_code": "00",
	"error_msg": "Succeed"
}
```



#### 测点数量统计

上传驱动时预先统计好测点数量

* 请求格式

```
[GET]/api/v3/project/spots/count
```

* 返回格式

```json
{
	"data": {
		"count": 2
	},
	"error_code": "00",
	"error_msg": "Succeed"
}
```



### 设备调试

#### 调试

* 请求格式

```shell
[GET]/api/v3/project/device/debug?resource_id=0_1&debug_id=
```

| 字段        | 类型   | 是否必填 | 说明                         | 备注 |
| ----------- | ------ | -------- | ---------------------------- | ---- |
| resource_id | string | 是       | 设备ID                       |      |
| debug_id    | string | 是       | debug_id为空的时候为启动调试 |      |

* 返回格式

```json
{
	"data": {
		"commands": [{
			"command_id": 1,
			"error_code": 0,
			"error_msg": "success",
			"interact": [{
				"packet": "read: 48"
			}],
			"spots": [{
				"name": "DO锁存",
				"resource_id": "0_1_3_621_0",
				"value": "0"
			}]
		}],
		"debug_id": "1569555667",
		"resource_id": "0_1",
		"version": "2.0"
	},
	"error_code": "00",
	"error_msg": "success"
}
```



| 字段       | 类型     | 说明                  | 备注                                                         |
| ---------- | -------- | --------------------- | ------------------------------------------------------------ |
| board_id   | string   | 对应请求的resource_id |                                                              |
| debug_id   | string   | 初次请求返回的会话ID  |                                                              |
| version    | string   | 版本号                |                                                              |
| commands   | []object | 命令列表              |                                                              |
| `interact` | []object | 发送与接收指令信息    | 命令信息，字段说明：<br>send: string 发布数据<br>recv:(string)　收包数据<br>error_msg: string 错误信息 |
| `spots`    | []object | 测点列表              | 测点信息，字段说明<br>resource_id: 测点ID<br>name：测点名称<br>value: 测点值 |



#### 抓包

```shell
# 使用调试接口客户端自行实现抓包
```

## TODO: 模拟CMDB接口

### 流式获取配置数据

`ListGetLocalResources`

- 请求格式

```shell
[POST]/xcmdb.Cmdb/ListGetLocalResources
```

```json
{
    "version": 0
}
```



- 返回格式

```json
{"resource_id": "0_1", "parent_id": "project_root", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温湿度\", \"device_type\": \"2.7.9.243.1.1.1\", \"ci_type\": \"2\", \"device_info\": \"2.7.9\", \"vendor_info\": \"243.1.1.1\", \"template_page\":{\"templateType\":\"\"},...}"}\r\n
{"resource_id": "0_1_1_1_0", "parent_id": "0_1", "version": "0", "deleted": 0, "attributes": "{\"name\": \"温度\", \"ci_type\": \"3\", \"mapper\": \"\", \"value_type\": \"float\",\"precision\": \"2\", \"compressor\": \"compressor=DefCompressor;type=value;param=0.5;interval=60\", \"filter\": \"filter=DefFilter;max=9999999;min=-9999999;times=2\", \"data_source\": \"0\",...}"}\r\n
...

```

* **注意**，attributes中默认若不存在`mapper`字段，需添加`mapper=""`，对应设备点表的`状态映射`字段，`data_source="0"`，`value_type=float`的测点，默认增加`precision="2"`

### 连接重刷

* 请求格式

```shell
[POST]/api/v3/project/xnorth/refresh
```

```json
{
    "id": "66666"
}
```

其中`id`为北向接口的`ID`

* 返回格式

```json
{
	"error_code": "00",
	"error_msg": "Succeed"
}
```

