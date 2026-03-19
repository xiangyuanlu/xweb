1. 删除时间选择，导出功能
2. 修改/api/v3/tsdb/orig/query_resampling接口为以下新接口，固定请求最近24小时数据

/api/v3/project/device/history_data?action=get_data&time_begin=2026-03-18%2000:00:00&time_end=-1&oid=0_1_1
返回格式为
```json
{
  "data": {
      "data": [
          {
              "resource_id": "0_1_1",
              "values": [
                  {
                      "time": "2026-03-18 17:37:54",
                      "val_snap": "36.5"
                  },
                  {
                      "time": "2026-03-18 17:42:54",
                      "val_snap": "36.299999"
                  }
              ]
          }
      ]
  },
  "error_code": "00",
  "error_msg": "success"
}
```
