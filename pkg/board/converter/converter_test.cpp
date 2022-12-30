//
// Created by chenjiachuan on 2019/6/26.
//

#include "gtest/gtest.h"
#include "converter_create.h"
#include <glog/logging.h>
#include "template/templateManage.h"
#include "template/loadManage.h"
#include <thread>
#include <chrono>
#include "lib/types/publisher.h"
#include "ISpotInfo.h"

using namespace xbrother;
using namespace xbrother::util;
using namespace std;
using namespace Poco;
using namespace xbrother::publisher;
using namespace xbrother::convert;

TEST(ConverterTest,CreateArifmetic){
    Arifmetic ari("5*(6/2)-1+(18/9+7)");
    if(ari.CheckforCorrect() && ari.WorkwithStack()){
        auto res = ari.Result();
        std::cout<<"res:"<<res<<std::endl;
    }
    this_thread::sleep_for(chrono::seconds(1));
}
/*
TEST(ConverterTest,CreateLuaFloatConverter){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    string Code = "lua:return y1+1+y2+1";
    auto Sum = converter::create(Code,tpl);
    vector<shared_ptr<ISpotInfo>> infos;
    std::shared_ptr<ISpotInfo> info = std::make_shared<SpotInfo>("0.2",1);
    infos.push_back(info);
    std::shared_ptr<ISpotInfo> info2 = std::make_shared<SpotInfo>("0.5",2);
    infos.push_back(info2);
    Sum->bindParamValue(infos);
    float b = Sum->exec<float>();
    float c =2.7;
    auto d = c-b;
    if(d>=-0.00001 && d<= 0.00001){
        ASSERT_TRUE(true);
    } else{
        ASSERT_TRUE(false);
    }
}
 */
/*
TEST(ConverterTest,CreateArifmeticFloatConverter){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    string Code = "p5+1+p6+0.6";
    auto Sum = converter::create(Code,tpl);
    vector<shared_ptr<ISpotInfo>>  infos;
    std::shared_ptr<ISpotInfo> info = std::make_shared<SpotInfo>("1",5);
    infos.push_back(info);
    std::shared_ptr<ISpotInfo> info2 = std::make_shared<SpotInfo>("2.5",6);
    infos.push_back(info2);
    Sum->bindParamValue(infos);
    float b = Sum->exec<float>();
    float c =5.1;
    auto d = c-b;
    if(d>=-0.00001 && d<= 0.00001){
        ASSERT_TRUE(true);
    } else{
        ASSERT_TRUE(false);
    }
}

TEST(ConverterTest,CreateArifmeticConverter){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    string Code = "p1+1+p2+0.6";
    auto Sum = converter::create(Code,tpl);
    vector<shared_ptr<ISpotInfo>> infos;
    std::shared_ptr<ISpotInfo> info = std::make_shared<SpotInfo>("1",1);
    infos.push_back(info);
    std::shared_ptr<ISpotInfo> info2 = std::make_shared<SpotInfo>("2",2);
    infos.push_back(info2);
    Sum->bindParamValue(infos);
    float b = Sum->exec<float>();
    float c =4.6;
    auto d = c-b;
    if(d>=-0.00001 && d<= 0.00001){
        ASSERT_TRUE(true);
    } else{
        ASSERT_TRUE(false);
    }
}


TEST(ConverterTest,CreateLuaConverter){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    string Code = "lua:return p3+1+p4+1";
    auto Sum = converter::create(Code,tpl);
    vector<shared_ptr<ISpotInfo>> infos;
    std::shared_ptr<ISpotInfo> info = std::make_shared<SpotInfo>("1",3);
    infos.push_back(info);
    std::shared_ptr<ISpotInfo> info2 = std::make_shared<SpotInfo>("2",4);
    infos.push_back(info2);
    Sum->bindParamValue(infos);
    int b = Sum->exec<int>();
    ASSERT_TRUE(b==5);
}

TEST(ConverterTest,CreateLuaFloatLoopConverter){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    string Code = "lua:return p1+1+p2+1";
    auto Sum = converter::create(Code,tpl);
    vector<shared_ptr<ISpotInfo>> infos;
    std::shared_ptr<ISpotInfo> info = std::make_shared<SpotInfo>("0.2",1);
    infos.push_back(info);
    std::shared_ptr<ISpotInfo> info2 = std::make_shared<SpotInfo>("0.5",2);
    infos.push_back(info2);
    Sum->bindParamValue(infos);
    while(true){
        Debugf("loop exec ############################");
        std::this_thread::sleep_for(chrono::seconds(1));
        float b = Sum->exec<float>();
        float c =2.7;
        auto d = c-b;
        if(d>=-0.00001 && d<= 0.00001){
            ASSERT_TRUE(true);
        } else{
            ASSERT_TRUE(false);
        }
    }
}
 */
int main(int argc, char **argv){
    google::InitGoogleLogging(argv[0]);
    ::testing::InitGoogleTest(&argc,argv);
    xbrother::log::getLog().installLog();
    return RUN_ALL_TESTS();
}
