#pragma once
#include "MiniExcelReader.h"
#include "templateManage.h"
#include <exception>
#include "common/log.h"

namespace xbrother{

enum BoradType
{
    ModbusBoardType = 1,
    LecsBoardType = 2,
    SnmpBoardType = 3,
    SantakBoradType = 4,
    ByteCommBoardType = 5,
    Common_Binary_Extend=6,
    Common=7
};

class xlsxParse
{
public:
    xlsxParse(const char *path):path_(path){}
    ~xlsxParse(){}
    //加载电子表格文件
    bool loadXlsx(){
        try{
            return xlsx.open(path_.c_str());
        }catch(std::invalid_argument &e){
            Errorf("load xlsx fail message:%s",e.what());
            return false;
        }catch (std::exception &e){
            Errorf("load xlsx fail unkown message:%s",e.what());
            return false;
        }
    }
    bool loadXlsxByBaseInfo(){
        try{
            return xlsx.openBaseInfo(path_.c_str());
        }catch(std::invalid_argument &e){
            Errorf("load xlsx fail message:%s",e.what());
            return false;
        }catch (std::exception &e){
            Errorf("load xlsx fail unkown message:%s",e.what());
            return false;
        }
    }

    //获取borad类型
    BoradType getBoardType(std::string body){
        if(body =="modbus"){
            return ModbusBoardType;
        }else if(body == "lecs"){
            return LecsBoardType;
        }else if(body == "snmp"){
            return SnmpBoardType;
        }else if(body == "santak"){
            return SantakBoradType;
        }else if(body=="common_binary"){
            return ByteCommBoardType;
        }else if(body=="common_binary_extend"){
            return Common_Binary_Extend;
        } else if(body=="common"){
            return Common;
        }
    }

    //解析基本信息
    bool parseBaseInfo(baseInfo &info);
    bool parseReadSpot(Spots &sp,Header &r);
    bool parseWriteSport(Spots &sp,Header &w);
    bool parseCommand(commands &commd);

    bool valiSheetName(const std::vector<std::string> &sheetNames);
    bool valiSheetSize(int sheetSize);

private:
    bool rHeaderMappIndex(Header &h);
    bool wHeaderMappIndex(Header &h);
    ExcelFile xlsx;
    std::string path_;
    std::string err_; //错误信息主要记录电子表格解析中的问题
};
}