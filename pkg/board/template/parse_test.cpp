
#include "gtest/gtest.h"
#include "parse.h"
#include <iostream>
#include "Poco/Types.h"
#include <glog/logging.h>
#include "loadManage.h"
#include <thread>
#include <chrono>
#include "lib/util/cache.h"
#include <memory>
#include "common/log.h"
#include "label.h"
#include "Poco/DirectoryIterator.h"
#include <vector>
#include <thread>
#include <chrono>

using namespace xbrother;
using namespace xbrother::util;
using namespace std;
using namespace Poco;
/*
class commParse:public testing::test{
    protected:
    void SetUp() override{

    }
    void TearDown() override{

    }
}

//测试缓存两分钟过期
TEST(CommParseTest,TTL120Second){
    cache<shared_ptr<int>> aa;
    aa.addCache("bb",shared_ptr<int>(new int(10)));
    ASSERT_TRUE(aa.getCache("bb"));
    this_thread::sleep_for(chrono::seconds(10));
    ASSERT_TRUE(aa.getCache("bb"));
    this_thread::sleep_for(chrono::seconds(10));
    ASSERT_TRUE(aa.getCache("bb"));
    this_thread::sleep_for(chrono::seconds(70));
    ASSERT_TRUE(aa.getCache("bb"));
}

TEST(CommParseTest,getBoardType){
    vector<string> files;
    Poco::DirectoryIterator iter(string("/tmp/tmp.Kj85Or3szT/template/"));
    Poco::DirectoryIterator end;
    while(iter != end ){
        if(iter->isFile() && iter->path().find("xlsx") != string::npos){
            files.push_back(iter->path());
        }
        iter++;
    }
    int sucess=0;
    int fail =0;
    vector<string> failfils;
    std::for_each(files.begin(),files.end(),[&](string &name){
        std::cout<<" process file name:"<<name<<std::endl;
        xlsxParse parse(name.c_str());
        if(parse.loadXlsx()){
            sucess++;
            baseInfo info;
            parse.parseBaseInfo(info);
            Spots r;
            Header hr;
            parse.parseReadSpot(r,hr);
            Spots w;
            Header wr;
            parse.parseWriteSport(w,wr);
        }else{
            failfils.push_back(name);
            fail++;
        }
    });
    std::for_each(failfils.begin(),failfils.end(),[](string &name){
       std::cout<<"fail name:"<<name<<std::endl;
    });
    std::cout<<"sucess size;"<<sucess<<std::endl;
    std::cout<<" fail size;"<<fail<<std::endl;
}

TEST(CommParseTest,parseCommand){
    thread a([]{
        {
            auto tpl = loadManage::loadFile("./big.xlsx");
            std::cout<<" 111111111111aaaaaaaaaaaaaaaaaaaaa"<<std::endl;
            std::cout<<" 2222222222222222aaaaaaaaaaaaaaaaaaaaa"<<std::endl;
            ASSERT_TRUE(tpl);
            baseInfo info;
            auto base = tpl->getBaseInfo();
            Spots sp;
            Header hr;
            int64_t  byteSize =0;
            for(int i=0;i<tpl->getReadLineNum();i++){
                auto sp = tpl->GetReadSpot(i);
                std::cout<<"value:"<<sp->Name()<<std::endl;
                byteSize +=sp->property_.size();
                std::cout<<"############### resize:"<<sp->property_.capacity()<< "tpl size:"<<tpl->readSpot_.capacity()<<std::endl;
            }

            this_thread::sleep_for(chrono::seconds(20));
        }
        std::cout<<"############end sssssssssss#################"<<std::endl;
        while(true){
            this_thread::sleep_for(chrono::seconds(10));
        }
    });
    while(true){
        this_thread::sleep_for(chrono::seconds(10));
    }

    for(auto &value : info){
        std::cout<<"baseinfo key:"<<value.first<<" value:"<<value.second<<std::endl;
    }
    Spots sp;
    Header hr;
    parse.parseReadSpot(sp,hr);
    for(auto &i : sp){
        i.header_ = &hr;
        std::cout<<"sp info:"<<i.Name()<<std::endl;
    }
    Spots sp1;
    Header hr1;
    parse.parseWriteSport(sp1,hr1);
    for(auto &i : sp1){
        i.header_ = &hr1;
        std::cout<<"witer sp info:"<<i.Name()<<std::endl;
    }
}

TEST(CommParseTest,loadManage){
    loadManage::setTemplateDir(".",300);
    auto tpl = loadManage::load("2.4.14.36.1.1.1");
    ASSERT_TRUE(tpl);
    for(auto &i : tpl->getCommand()){
        for(auto &c : i){
            std::cout<<"info:"<<c<<std::endl;
        }
    }
    ASSERT_STREQ("电压变比(PT值)",tpl->GetReadSpot(0)->Name().c_str());
    ASSERT_STREQ("UBInt16(\"pspot\")",tpl->GetReadSpot(0)->ParseFunc().c_str());
    ASSERT_STREQ("",tpl->GetReadSpot(0)->ConvertFunc().c_str());
    ASSERT_STREQ("x*y1",tpl->GetReadSpot(2)->ConvertFunc().c_str());
}

TEST(CommParseTest,loadXlsx){
    xlsxParse parse("./2_4_14_7_1_8_1.xlsx");
    ASSERT_TRUE(parse.loadXlsx());
}

TEST(CommParseTest,getBoardType){
    xlsxParse parse("./2_5_14_1_1_1_2.xlsx");
    ASSERT_TRUE(parse.loadXlsx());
    baseInfo info;
    ASSERT_TRUE(parse.parseBaseInfo(info));
    EXPECT_STREQ("",info.at("company").c_str());
    EXPECT_STREQ("",info.at("model").c_str());
    EXPECT_STREQ("2.5.14.1.1.1.2",info.at("board_type").c_str());
    EXPECT_STREQ("",info.at("auth_code").c_str());
    EXPECT_STREQ("aa",info.at("procotol_filename").c_str());
    EXPECT_STREQ("bb",info.at("procotol_caption").c_str());
    EXPECT_STREQ("chenjq",info.at("author").c_str());
    EXPECT_STREQ("2016-11-21",info.at("create_time").c_str());
    EXPECT_STREQ("modbus",info.at("procotol_type").c_str());
    EXPECT_STREQ("50",info.at("limit_interval").c_str());
    EXPECT_STREQ("",info.at("standard_model").c_str());
    EXPECT_STREQ("128",info.at("command_max_register").c_str());
}

TEST(CommParseTest,parseReadSpot){
    xlsxParse parse("./2_5_14_1_1_1_2.xlsx");
    ASSERT_TRUE(parse.loadXlsx();
    Spots sp;
    Header hr;
    EXPECT_TRUE(parse.parseReadSpot(sp,hr));
    sp[0].header_ = &hr;
    EXPECT_STREQ("Temperature",sp[0].Name().c_str());
    sp[1].header_ = &hr;
    EXPECT_STREQ("Humidity",sp[1].Name().c_str());
}
 */

TEST(CommParseTest,parseWriteSpot){
    auto parse = loadManage::loadFile("./mage1.xlsx");
    ASSERT_TRUE(parse);
    auto command = parse->getCommand();
    for(auto &a :command){
        for(auto &b :a){
            std::cout<<"b"<<b<<std::endl;
        }
    }
    int num = parse->getReadLineNum();
    for(int i=0;i<num;i++){
        std::cout<<"name:"<<parse->GetReadSpot(i)->Name()<<std::endl;
    }
}

int main(int argc, char **argv){
    google::InitGoogleLogging(argv[0]);
    ::testing::InitGoogleTest(&argc,argv);
    xbrother::log::getLog().installLog();
    return RUN_ALL_TESTS();
}
