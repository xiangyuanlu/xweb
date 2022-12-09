#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <memory>
#include "Poco/Types.h"
#include <tuple>
namespace  xbrother{
class Spot;
typedef std::unordered_map<std::string, int> Header;
typedef std::unordered_map<std::string, std::string> baseInfo;
typedef std::vector<Spot> Spots;
typedef std::vector<std::vector<std::string>> commands;
class Spot
{
public:
    int ID();
    std::string Name();
    double Rate();
    std::string ParseFunc();
    std::string ConvertFunc();
    std::string Mapper();
    std::string ValueType();
    int Priority();
    int Display();
    Spot() : property_() {}
    void appendProperty(const std::string &value) {
         property_.push_back(value.c_str());
    }
    Header *header_;
    std::vector<std::string> property_;
    std::string GetValue(const std::string &labelName);
private:
    std::tuple<std::string, bool> getValue(const std::string &labelName);
};

struct templateManage
{
    ~templateManage();
    Spot *GetReadSpot(int index){
        if (index <= readSpot_.size()){
            readSpot_[index].header_ = &readH_;
            return &readSpot_[index];
        }
        return  nullptr;
    }

    int getReadLineNum(){
        return readSpot_.size();
    }

    int getWriteLineNum(){
        return writeSpot_.size();
    }

    Spot *GetWriteSpot(int index){
        if (index <= writeSpot_.size()){
            writeSpot_[index].header_ = &writeH_;
            return &writeSpot_[index];
        }
        return nullptr;
    }
    const commands &getCommand(){
        return command_;
    }

    const baseInfo& getBaseInfo(){
        return baseInfo_;
    }
    templateManage(Spots &&read, Spots &&write,
                   baseInfo &&baseInfo,Header &&hr,Header &&hw,commands &&commd) : readSpot_(read),
                    writeSpot_(write),baseInfo_(baseInfo),readH_(hr),writeH_(hw),command_(commd){
    }

private:
    Header readH_;
    Header writeH_;
    Spots readSpot_;
    Spots writeSpot_;
    baseInfo baseInfo_;
    commands command_;
};
} // namespace xboard