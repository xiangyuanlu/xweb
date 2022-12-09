

#include "gtest/gtest.h"
#include <iostream>
#include "protocol.h"
#include <string>

using namespace xbrother::protocol;
using namespace std;

TEST(ProtocolTest, unmarshalProtocol) {
  Protocol pro;
  protocol::setTemplateDir("./");
  auto sucess = protocol::unmarshal_protocol("modbus", pro);
  ASSERT_TRUE(sucess);
  EXPECT_STREQ("modbusRTU", pro.Protocol.c_str());
  EXPECT_STREQ("modbus rtu", pro.Description.c_str());
  EXPECT_STREQ("comtransfer", pro.Transfer[0].c_str());
  EXPECT_STREQ("tcptransfer", pro.Transfer[1].c_str());
  EXPECT_STREQ("addr=addr", pro.Params[0].c_str());
  EXPECT_STREQ("", pro.Private.c_str());

  //fileds字段测试
  EXPECT_STREQ("addr", pro.Fields_[0].Name.c_str());
  EXPECT_STREQ("地址位", pro.Fields_[0].Desc.c_str());
  EXPECT_EQ(1, pro.Fields_[0].Length);
  EXPECT_EQ(3, pro.Fields_[0].Value_source);
  EXPECT_STREQ("01", pro.Fields_[0].Default.c_str());
  EXPECT_STREQ("UBInt8", pro.Fields_[0].Parse_function.c_str());
  EXPECT_EQ(0, pro.Fields_[0].Padding_mode);
  EXPECT_STREQ("", pro.Fields_[0].Padding_value.c_str());
  EXPECT_STREQ("", pro.Fields_[0].Convert_function.c_str());

  //packets字段测试
  EXPECT_EQ(1, pro.Packets_[0].Id);
  EXPECT_STREQ("读发送", pro.Packets_[0].Desc.c_str());
  EXPECT_STREQ("", pro.Packets_[0].Actions_[0].Name.c_str());
  EXPECT_STREQ("", pro.Packets_[0].Actions_[0].Params[0].c_str());
  EXPECT_STREQ("addr", pro.Packets_[0].Fields[0].c_str());
  EXPECT_STREQ("func", pro.Packets_[0].Fields[1].c_str());
  EXPECT_STREQ("register", pro.Packets_[0].Fields[2].c_str());

  //flows字段测试
  EXPECT_STREQ("01,02,03,04", pro.Flows_[0].Id.c_str());
  EXPECT_EQ(1, pro.Flows_[0].Flow_control_[0].Id);
  EXPECT_EQ(1, pro.Flows_[0].Flow_control_[0].Type);
  EXPECT_EQ(1, pro.Flows_[0].Flow_control_[0].Packet_id);
  EXPECT_STREQ("", pro.Flows_[0].Flow_control_[0].Params.c_str());
  EXPECT_STREQ("pack", pro.Flows_[0].Flow_control_[0].Actions_[0].Name.c_str());
  EXPECT_STREQ("", pro.Flows_[0].Flow_control_[0].Actions_[0].Params[0].c_str());
}

TEST(ProtocolTest, marshalProtocol) {
  Protocol pro;
  protocol::setTemplateDir("./");
  auto sucess = protocol::unmarshal_protocol("modbus", pro);
  ASSERT_TRUE(sucess);
  string testJson;
  sucess = protocol::marshal_protocol(pro, testJson);
  ASSERT_TRUE(sucess);
}


int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}