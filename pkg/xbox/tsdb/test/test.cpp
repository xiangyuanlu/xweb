//
// Created by wuzhixi on 2020/5/15.
//
#include "../include/xtsdb_api.h"
#include "../common/shell_util.h"
#include "../common/string_util.h"
#include "../../../zstd_test/common/sqlite_util.h"
#include <random>
#include <unistd.h>
#include <sys/time.h>

using namespace std;
struct timeval gTpstart, gTpend;
void time_start() {
    memset(&gTpstart, 0, sizeof(timeval));
    memset(&gTpend, 0, sizeof(timeval));
    gettimeofday(&gTpstart, NULL);
}

void time_printf() {
    float timeuse;
    gettimeofday(&gTpend, NULL);
    timeuse = 1000000*(gTpend.tv_sec - gTpstart.tv_sec) + gTpend.tv_usec - gTpstart.tv_usec;
    timeuse /= 1000000;
    cout<<"Used Time:"<<timeuse<<endl;
}

time_t strTime2unix(string timeStr) {
    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    sscanf(timeStr.c_str(), "%d-%d-%d %d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
    tm.tm_year -= 1900;
    tm.tm_mon--;
    return mktime(&tm);
}

string getResourceId(int groupIndex, int batType, int batIndex) {
    if (batType >= 100 && batType <= 102) {
        return to_string(groupIndex + 1) + "_" + to_string(batType) + "_" + to_string(batIndex);
    } else {
        return to_string(groupIndex + 1) + "_" + to_string(batType) + "_0";
    }
}

int main() {
    XtsdbInit("xstd.json");

    TWebParam webParam;
    webParam.iTsStart = 1589644800;
    webParam.iTsEnd = 1590249600;
    webParam.SpotId = "1_1_0";
    vector<TDataUnit> dataVct;
    XtsdbGetData(webParam,dataVct);
    for (TDataUnit data : dataVct) {
        cout<<"sPointId:"<<data.sPointId<<"  iTstamp:"<<data.iTstamp<<"  val_:"<<data.val_.floatVal<<endl;
    }

    while (true) {
        usleep(1000000);
    }
}

void GetGroup(int iTime, list<TDataUnit> &dataList) {

}
bool sortList(const TDataUnit &m1, const TDataUnit &m2) {
    return m1.iTstamp < m2.iTstamp;
}

/*int main() {
     XtsdbInit("xstd.json");

    TConfigParam param;
    XtsdbGetConfig(param);
    list<TDataUnit> dataList;
    list<int> errList;

    Database *m_db = new Database("xbatData.db", OPEN_READWRITE);
    try {
        Statement query(*m_db, "SELECT * FROM GroupHistoryData ORDER BY iTime asc" );
        while (query.executeStep()) {
            int igroup = query.getColumn(1);
            TDataUnit data;
            data.sPointId = getResourceId(igroup, 1, 0);//组电压
            data.val_.floatVal = query.getColumn(2).getDouble();
            data.iTstamp = (uint64_t)query.getColumn(4).getDouble();
            data.dataType = 4;
            dataList.push_back(data);

            data.sPointId = getResourceId(igroup, 2, 0);//组电流
            data.val_.floatVal = query.getColumn(3).getDouble();
            dataList.push_back(data);
        }
    } catch (exception &e) {

    }

    string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "//序号
                  "iGroupIndex INT1 NOT NULL DEFAULT 0, "//组号
                  "iBatIndex INT2 NOT NULL DEFAULT 0, "//电池节号
                  "fV float NOT NULL DEFAULT 0, "//电压
                  //"fI float NOT NULL DEFAULT 0, "//电流
                  "fT float NOT NULL DEFAULT 0, "//温度
                  "fR float NOT NULL DEFAULT 0, "//内阻
                  "iTime int DEFAULT 0";//记录时间

    try {
        Statement query(*m_db, "SELECT * FROM BatHistoryData ORDER BY iTime asc" );

        while (query.executeStep()) {
            int igroup = query.getColumn(1);
            int batIndex = query.getColumn(2);
            TDataUnit data;
            data.sPointId = getResourceId(igroup, 100, batIndex);//电压
            data.val_.floatVal = query.getColumn(3).getDouble();
            data.iTstamp = query.getColumn(6).getInt64();
            data.dataType = 4;
            dataList.push_back(data);

            data.sPointId = getResourceId(igroup, 101, batIndex);//内阻
            data.val_.floatVal = query.getColumn(5).getDouble();
            dataList.push_back(data);

            data.sPointId = getResourceId(igroup, 102, batIndex);//温度
            data.val_.floatVal = query.getColumn(4).getDouble();
            dataList.push_back(data);
        }
    } catch (exception &e) {

    }
    dataList.sort(sortList);
    XtsdbAddData(dataList, errList);
    dataList.clear();
    errList.clear();

    cout<<"end"<<endl;
    while (true) {
        usleep(1000000);
    }
    return 1;
}*/
/*int main() {
    XtsdbInit("");
    TConfigParam param;
    XtsdbGetConfig(param);

    string result;
    writeSystemCmdWithResultNoEndl("date +%s", result);
    int ts = DecStringToInt(result);
    list<TDataUnit> dataList;
    list<int> errList;
    cout<<"add Data"<<endl;
    time_start();
    for (int i = 0; i < 2; i++) {
        int tt = ts + i*20;
        for (int j = 0; j< 2000; j++) {
            TDataUnit data;
            data.sPointId = to_string(j);
            data.iTstamp = tt;
            data.dataType = 4;
            int val = 1200 + rand()%100;
            data.val_.floatVal = ((float)(val))/100;
            dataList.push_back(data);
        }
        XtsdbAddData(dataList, errList);
        dataList.clear();
        errList.clear();
        cout<<"add:"<<i<<endl;
    }
    time_printf();
    sleep(61);

    cout<<"search Data"<<endl;
    time_start();
    TWebParam webParam;
    webParam.iTsStart = ts+20;
    webParam.iTsEnd = ts + 1000;
    webParam.SpotId = "0";
    vector<TDataUnit> dataVct;
    XtsdbGetData(webParam,dataVct);
    for (TDataUnit data : dataVct) {
        cout<<"sPointId:"<<data.sPointId<<"  iTstamp:"<<data.iTstamp<<"  val_:"<<data.val_.floatVal<<endl;
    }

    webParam.SpotId = "1";
    dataVct.clear();
    XtsdbGetData(webParam,dataVct);
    for (TDataUnit data : dataVct) {
        cout<<"sPointId:"<<data.sPointId<<"  iTstamp:"<<data.iTstamp<<"  val_:"<<data.val_.floatVal<<endl;
    }
    time_printf();
    while (true) {
        sleep(1);
    }

    return 0;
}*/
