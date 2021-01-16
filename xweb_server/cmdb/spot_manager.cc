#include <map>
#include "Poco/Data/Statement.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "template/loadManage.h"
#include "template/label.h"
#include "cmdb_manager.h"

using namespace xbrother;
using namespace Poco::Data::Keywords;
using Poco::Data::Session;

E_ERROR CmdbManager::UpdateDriverSpotsToJsonFile(const string &deviceType) {
    std::vector<S_DriverSpot> vctSpot;
    auto x = loadManage::load(deviceType);
    if (!x) {
        Errorf("UpdateDriverSpotsToJsonFile fail: loadManage load fail: %s", deviceType.c_str());
        return ERROR_READ_FAIL;
    }
    int readSpotCnt = x->getReadLineNum();
    if (readSpotCnt == 0) {
        Errorf("UpdateDriverSpotsToJsonFile fail: getReadLineNum readSpotCnt == 0");
        return ERROR_READ_FAIL;
    }

    string now_time = to_string(time(NULL));
    CJsonObject spotsObj;
    spotsObj.AddEmptySubArray(XwebLabel::DATA);
    spotsObj.Set(XwebLabel::SPOT_COUNT, readSpotCnt);
    map<int, CJsonObject> mapIdToSpot;
    for (int i = 0; i < readSpotCnt; i++) {
        Spot *pSpot = x->GetReadSpot(i);
        if (pSpot == nullptr) {
            Errorf("GetReadSpot %d fail, continue", i);
            continue;
        }

        CJsonObject spot;
        spot.Set(XwebLabel::ID, pSpot->GetValue(label::Label_ID));//增加id字段，代表测点在点表中的序号
        spot.Set(XwebLabel::ACCESS, "r");//增加access字段，代表r-读测点，w-写测点，rw-读写测点
        Errorf("UpdateDriverSpotsToJsonFile ID: %s", pSpot->GetValue(label::Label_ID).c_str());
        spot.Set(XwebLabel::NAME, pSpot->GetValue(label::Label_SPointName));
        spot.Set(XwebLabel::UPDATE_AT, now_time);
        string standard_id = pSpot->GetValue(label::Label_StandardID);
        if (!containString(standard_id, "_")) {
            continue;
        }
        string isShow = pSpot->GetValue(label::Label_IsShow);
        if (isShow == "0") {
            continue;
        }

        spot.Set(XwebLabel::MAP_IDS, standard_id);
        spot.Set(XwebLabel::SPOT_TYPE, splitString(standard_id, "_")[0]);
        string value_type = pSpot->GetValue(label::Label_DataType);
        spot.Set(XwebLabel::VALUE_TYPE, value_type);
        if (value_type == "float") {
            spot.Set(XwebLabel::PRECISION, "2");
        } else {
            spot.Set(XwebLabel::PRECISION, "0");
        }
        spot.Set(XwebLabel::UNIT, pSpot->GetValue(label::Label_Units));
        spot.Set(XwebLabel::CI_TYPE, "3");
        spot.Set(XwebLabel::MAPPER, pSpot->GetValue(label::Label_StateMapp));
        spot.Set(XwebLabel::DATA_SOURCE, "0");
        spot.Set("compressor", "compressor=DefCompressor;type=value;param=0.5;interval=60");
        spot.Set("filter", "filter=DefFilter;max=9999999;min=-9999999;times=2");

        std::vector<string> ids = splitString(standard_id, "_");
        int id = 0;
        for (int i = 0; i < ids.size(); i++) {
            id = id * 1000 + decStringToInt(ids[i]);
        }
        mapIdToSpot[id] = spot;
    }

    int writeSpotCnt = x->getWriteLineNum();

    Errorf("spot count: %d, %d", readSpotCnt, writeSpotCnt);

    for (int i = 0; i < writeSpotCnt; i++) {
        Spot *pSpot = x->GetWriteSpot(i);
        if (pSpot == nullptr) {
            Errorf("GetReadSpot %d fail, continue", i);
            continue;
        }

        CJsonObject spot;
        //-----根据与读测点的关系设置id字段-----//
        int i_LabelId = stoi(pSpot->GetValue(label::Label_ID));
        spot.Set(XwebLabel::ID, pSpot->GetValue(label::Label_ID));//增加id字段，代表测点在点表中的序号
        if(i_LabelId > readSpotCnt) {
            spot.Set(XwebLabel::ACCESS, "w");//增加access字段，代表r-读测点，w-写测点，rw-读写测点
        } else {
            spot.Set(XwebLabel::ACCESS, "rw");//增加access字段，代表r-读测点，w-写测点，rw-读写测点
        }
        //---------------------------------//

        spot.Set(XwebLabel::NAME, pSpot->GetValue(label::Label_SPointName));
        spot.Set(XwebLabel::UPDATE_AT, now_time);
        string standard_id = pSpot->GetValue(label::Label_StandardID);
        if (!containString(standard_id, "_")) {
            continue;
        }
        string isShow = pSpot->GetValue(label::Label_IsShow);
        if (isShow == "0") {
            continue;
        }

        spot.Set(XwebLabel::MAP_IDS, standard_id);
        spot.Set(XwebLabel::SPOT_TYPE, "3");
        string value_type = pSpot->GetValue(label::Label_DataType);
        spot.Set(XwebLabel::VALUE_TYPE, value_type);
        if (value_type == "float") {
            spot.Set(XwebLabel::PRECISION, "2");
        } else {
            spot.Set(XwebLabel::PRECISION, "0");
        }
        spot.Set(XwebLabel::UNIT, pSpot->GetValue(label::Label_Units));
        spot.Set(XwebLabel::CI_TYPE, "3");
        spot.Set(XwebLabel::MAPPER, pSpot->GetValue(label::Label_StateMapp));
        spot.Set(XwebLabel::DATA_SOURCE, "0");

        std::vector<string> ids = splitString(standard_id, "_");
        int id = 0;
        for (int i = 0; i < ids.size(); i++) {
            id = id * 1000 + decStringToInt(ids[i]);
        }
        if(i_LabelId > readSpotCnt || (i_LabelId <= readSpotCnt && mapIdToSpot.count(id))) {
            mapIdToSpot[id] = spot;
        } else {
            Errorf("%s", standard_id.c_str());
            continue;
        }
    }
    spotsObj.Set(XwebLabel::SPOT_COUNT, mapIdToSpot.size());

    //通过map进行排序，按照递增顺序保存
    for (auto iter = mapIdToSpot.begin(); iter != mapIdToSpot.end(); iter++) {
        spotsObj[XwebLabel::DATA].Add(iter->second);
    }

    string file_path = m_sDriverJsonDir + deviceType + ".json";
    if (CanAccess(file_path)) {
        writeSystemCmdWithoutResult("rm " + file_path);
    }
    WriteFile(file_path, spotsObj.ToString());

    return ERROR_NONE;
}

//spotsObj 数组
E_ERROR CmdbManager::GetDriverSpotsCJsonObject(string &deviceType, string &path) {
    Infof("GetDriverSpotsCJsonObject:%s", deviceType.c_str());
    std::vector<string> vctString = splitString(deviceType, ".");
    if (vctString.size() < 2) {
        Errorf("GetDriverSpotsCJsonObject device type is wrong:%s", deviceType.c_str());
        return ERROR_READ_FAIL;
    }
    string resource_id = vctString[0] + "_" + vctString[1];

    path = m_sDriverJsonDir + deviceType + ".json";
    if (!CanAccess(path)) {
        Errorf("%s not exist", path.c_str());
        return ERROR_READ_FAIL;
    }

    return ERROR_NONE;
}

E_ERROR CmdbManager::GetSpotValueType(const string &deviceType, const string &standardId, string &valueType) {
    string path = m_sDriverJsonDir + deviceType + ".json";
    if (!CanAccess(path)) {
        Errorf("%s not exist", path.c_str());
        return ERROR_READ_FAIL;
    }
    CJsonObject srcObj;
    srcObj.BindFile(path);
    //提取CJsonObject，添加到数组中
    int size = srcObj[XwebLabel::DATA].GetArraySize();
    for (int i = 0; i < size; i++) {
        string id;
        srcObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, id);
        if (id == standardId) {
            srcObj[XwebLabel::DATA][i].Get(XwebLabel::VALUE_TYPE, valueType);
            return ERROR_NONE;
        }
    }
    return ERROR_READ_FAIL;
}

void CmdbManager::sortSpotByMappId(CJsonObject &array, CJsonObject &newArray) {
    int data_size = array.GetArraySize();
    std::map<string, int> mapMapperId2Index;
    std::vector<string> vctMapper;
    int count = 0;
    for (int i = 0; i < data_size; i++) {
        string mapper_id;
        array[i].Get("map_ids", mapper_id);
        if (mapper_id.size() != 0) {
            mapMapperId2Index[mapper_id] = i;
            vctMapper.push_back(mapper_id);
        } else {
            newArray.Add(array[i]);
        }
    }
    count = vctMapper.size();
    std::vector<int> vctIndex;
    quickSortVector(vctMapper, 0, vctMapper.size() - 1);
    for (int i = 0; i < count; i++) {
        vctIndex.push_back(mapMapperId2Index[vctMapper[i]]);
    }

    for (auto &index : vctIndex) {
        newArray.Add(array[index]);
    }
}
