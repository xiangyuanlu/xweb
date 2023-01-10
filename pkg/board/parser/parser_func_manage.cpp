#include "parser_func_manage.h"
#include "byte_parser.h"
#include "common/log.h"
#include "hex_parser.h"
#include "lecs.h"
#include "l2.h"
#include "santak.h"
#include "JKQFloat.h"
#include "XTDFloat.h"
#include "b2_parser.h"
#include "version.h"

using namespace std;
using namespace xbrother;
using namespace placeholders;

namespace xbrother
{
        namespace parser
        {
                void parserManage::initMappingDecodeFunc()
                {
                        lock_guard<mutex> lock(lock_);
                        //无符号大端
                        decodes["UBInt8"] = move(bind(&byteParser<uint8_t, uint8_t>::decode, _1, _2, _3));
                        decodes["UBInt16"] = move(bind(&byteParser<uint16_t, uint16_t>::decode, _1, _2, _3));
                        decodes["UBInt32"] = move(bind(&byteParser<uint32_t, uint32_t>::decode, _1, _2, _3));
                        decodes["UBInt64"] = move(bind(&byteParser<uint64_t, uint64_t>::decode, _1, _2, _3));
                        //无符号小端
                        decodes["ULInt8"] = move(bind(&byteParser<uint8_t, uint8_t, ELigEndial<uint8_t, uint8_t>,
                                                                  DLigEndial<uint8_t, uint8_t>>::decode,
                                                      _1, _2, _3));
                        decodes["ULInt16"] = move(bind(&byteParser<uint16_t, uint16_t, ELigEndial<uint16_t, uint16_t>,
                                                                   DLigEndial<uint16_t, uint16_t>>::decode,
                                                       _1, _2, _3));
                        decodes["ULInt32"] = move(bind(&byteParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                                                                   DLigEndial<uint32_t, uint32_t>>::decode,
                                                       _1, _2, _3));

                        //3字节的ulint
                        decodes["ULInt24"] = move(bind(&byteParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                                                                   DLigEndial<uint32_t, uint32_t>>::decode,
                                                       _1, _2, _3));

                        decodes["ULInt64"] = move(bind(&byteParser<uint64_t, uint64_t, ELigEndial<uint64_t, uint64_t>,
                                                                   DLigEndial<uint64_t, uint64_t>>::decode,
                                                       _1, _2, _3));
                        //有符号大端
                        decodes["SBInt8"] = move(bind(&byteParser<int8_t, int8_t>::decode, _1, _2, _3));
                        decodes["SBInt16"] = move(bind(&byteParser<int16_t, int16_t>::decode, _1, _2, _3));
                        decodes["SBInt32"] = move(bind(&byteParser<int32_t, int32_t>::decode, _1, _2, _3));
                        decodes["SBInt64"] = move(bind(&byteParser<int64_t, int64_t>::decode, _1, _2, _3));
                        decodes["SHBInt16"] = move(bind(&byteSingleHighBParser<int16_t, int16_t>::decode, _1, _2, _3));
                        //有符号小端
                        decodes["SLInt8"] = move(bind(&byteParser<int8_t, int8_t, ELigEndial<int8_t, int8_t>,
                                                                  DLigEndial<int8_t, int8_t>>::decode,
                                                      _1, _2, _3));
                        decodes["SLInt16"] = move(bind(&byteParser<int16_t, int16_t, ELigEndial<int16_t, int16_t>,
                                                                   DLigEndial<int16_t, int16_t>>::decode,
                                                       _1, _2, _3));
                        decodes["SLInt32"] = move(bind(&byteParser<int32_t, int32_t, ELigEndial<int32_t, int32_t>,
                                                                   DLigEndial<int32_t, int32_t>>::decode,
                                                       _1, _2, _3));
                        decodes["SLInt64"] = move(bind(&byteParser<int64_t, int64_t, ELigEndial<int64_t, int64_t>,
                                                                   DLigEndial<int64_t, int64_t>>::decode,
                                                       _1, _2, _3));
                        decodes["SHLInt16"] = move(bind(&byteSingleHighLParser<int16_t, int16_t, ELigEndial<int16_t, int16_t>, DLigEndial<int16_t, int16_t>>::decode, _1, _2, _3));
                        //bitField
                        //decodes["BitField8"] = move(bind(&BitField<int8_t ,int8_t >::decodeBitField,_1,_2,_3));
                        //TODO修改成通用
                        decodes["BitField"] = move(bind(&CommBitField::decodeBit, _1, _2, _3));
                        //HB: 将所有的byte数据转化成对应的string类型，例子：0x12345678 -> "12345678"
                        //HB(start, size): 将原始的byte数据中的start - (start + size) 转化成对应的string类型，例子：0x12345678 (HB(0,1))-> "12"
                        decodes["HB"] = move(bind(&HBStrParser::decode, _1, _2, _3));
                        decodes["BH"] = move(bind(&BHStrParser::decode, _1, _2, _3));
                        decodes["BB30"] = move(bind(&BB30StrParser::decode, _1, _2, _3));
                        //0x46 0x45 -> 0xFE
                        decodes["AsciiToHex"] = move(bind(&AsciiToHexParser::decode, _1, _2, _3));
                        decodes["B30B"] = move(bind(&B30BStrParser::decode, _1, _2, _3));
                        decodes["HEXB30"] = move(bind(&HEXB30StrParser::decode, _1, _2, _3));
                        decodes["B30UBInt8"] = move(bind(&b230Parser<uint8_t, uint8_t>::decode, _1, _2, _3));
                        decodes["HexDirect"] = move(bind(&StringParser::decode, _1, _2, _3));
                        //AsciiString:  0x30 31 32 33 34 35  -> "012345"
                        decodes["AsciiString"] = move(bind(&AsciiStringParser::decode, _1, _2, _3));

                        //bit
                        //TODO增加大小可变的bit
                        //decodes["Bit8"] = move(bind(&Bit<int8_t ,int8_t >::decodeBit,_1,_2,_3));
                        //TODO修改成通用
                        decodes["Bit"] = move(bind(&CommBit::decodeBit, _1, _2, _3));
                        //float 大端
                        decodes["BFloat32"] = move(bind(&byteParser<float, uint32_t>::decode, _1, _2, _3));
                        decodes["BFloat64"] = move(bind(&byteParser<double, uint64_t>::decode, _1, _2, _3));
                        //float小端
                        decodes["LFloat32"] = move(bind(&byteParser<float, uint32_t, ELigEndial<float, uint32_t>,
                                                                    DLigEndial<float, uint32_t>>::decode,
                                                        _1, _2, _3));
                        decodes["LFloat64"] = move(bind(&byteParser<double, uint64_t, ELigEndial<double, uint64_t>,
                                                                    DLigEndial<double, uint64_t>>::decode,
                                                        _1, _2, _3));
                        //新增的
                        decodes["LecsLen"] = move(bind(&LecsParser::DLecsLen, _1, _2, _3));
                        decodes["LecsLenHex"] = move(bind(&LecsParserByte::DLecsLen, _1, _2, _3));
                        decodes["L2UInt16"] = move(bind(&L2Parser<uint16_t, uint16_t>::decodeUnsigned, _1, _2, _3));
                        //四字节ASCII码交换高低字整型
                        decodes["Low16H"] = move(bind(&L2Parser<uint16_t, uint16_t>::decodeUnsigned, _1, _2, _3));
                        decodes["L2"] = move(bind(&L2Parser<uint32_t, uint32_t>::decodeUnsigned, _1, _2, _3));
                        decodes["L2SInt16"] = move(bind(&L2Parser<int16_t, int16_t>::decodeSigned, _1, _2, _3));
                        decodes["L2SInt32"] = move(bind(&L2Parser<int32_t, int32_t>::decodeSigned, _1, _2, _3));
                        decodes["L2Float"] = move(bind(&L2Parser<float, uint32_t>::decodeFloat, _1, _2, _3));
                        decodes["HexString"] = move(bind(&santakParser::DHexString, _1, _2, _3));
                        decodes["SantakStr"] = move(bind(&santakParser::DSantakStr, _1, _2, _3));
                        decodes["FloatStr"] = move(bind(&santakParser::DFloatStr, _1, _2, _3));
                        decodes["FloatSubStr"] = move(bind(&santakParser::DFloatSubStr, _1, _2, _3));
                        decodes["IntStr"] = move(bind(&santakParser::DIntStr, _1, _2, _3));
                        decodes["ConstSpace"] = move(bind(&santakParser::DConstSpace, _1, _2, _3));
                        decodes["BytesOneInt"] = move(bind(&santakParser::DBytesOneInt<uint32_t>, _1, _2, _3));
                        //TODO配置几位
                        decodes["HEXSTRUBInt"] = move(bind(&hexCommParse::decodeBUInt, _1, _2, _3));
                        decodes["HEXSTRULInt"] = move(bind(&hexCommParse::decodeLUInt, _1, _2, _3));
                        decodes["HEXSTRSBInt"] = move(bind(&hexCommParse::decodeBSInt, _1, _2, _3));
                        decodes["HEXSTRSLInt"] = move(bind(&hexCommParse::decodeLSInt, _1, _2, _3));
                        decodes["B30UBInt"] = move(bind(&B230CommParse::decodeBUInt, _1, _2, _3));
                        decodes["B30ULInt"] = move(bind(&B230CommParse::decodeLUInt, _1, _2, _3));
                        decodes["B30BInt"] = move(bind(&B230CommParse::decodeBSInt, _1, _2, _3));
                        decodes["B30SLInt"] = move(bind(&B230CommParse::decodeLSInt, _1, _2, _3));
                        decodes["HEXSTRBFloat32"] = move(bind(&hexParser<float, uint32_t>::decode, _1, _2, _3));
                        decodes["HEXSTRLFloat32"] = move(bind(&hexParser<float, uint32_t, ELigEndial<float, uint32_t>, DLigEndial<float, uint32_t>>::decode, _1, _2, _3));
                        decodes["HEXSTRBFloat64"] = move(bind(&hexParser<double, uint64_t>::decode, _1, _2, _3));
                        decodes["HEXSTRLFloat64"] = move(bind(&hexParser<double, uint64_t, ELigEndial<double, uint64_t>, DLigEndial<double, uint64_t>>::decode, _1, _2, _3));
                        decodes["HexStrBitStruct"] = move(bind(&CommHexBit::decodeBit, _1, _2, _3));
                        decodes["JKQFloat30"] = move(bind(&jkQFloatParser::decode, _1, _2, _3));
                        decodes["XTDFloat32"] = move(bind(&xtdFloatParser::decode, _1, _2, _3));
                        decodes["IsEqual"] = move(bind(&IsEqual::decode, _1, _2, _3));
                        decodes["NL16"] = move(bind(&byteNL16Parse<int16_t, int16_t>::decode, _1, _2, _3));
                        decodes["KLFDMFloat64"] = move(bind(&KLFDMFloat64::decode, _1, _2, _3));
                }

                void parserManage::initMappingEncodeFunc()
                {
                        lock_guard<mutex> lock(lock_);

                        //无符号大端
                        encodes["UBInt8"] = move(bind(&byteParser<uint8_t, uint8_t>::encode, _1, _2, _3));
                        encodes["UBInt16"] = move(bind(&byteParser<uint16_t, uint16_t>::encode, _1, _2, _3));
                        encodes["UBInt32"] = move(bind(&byteParser<uint32_t, uint32_t>::encode, _1, _2, _3));
                        encodes["UBInt64"] = move(bind(&byteParser<uint64_t, uint64_t>::encode, _1, _2, _3));

                        encodes["HUBInt8"] = move(bind(&hexParser<uint8_t, uint8_t>::encode, _1, _2, _3));
                        encodes["HUBInt16"] = move(bind(&hexParser<uint16_t, uint16_t>::encode, _1, _2, _3));
                        encodes["HUBInt32"] = move(bind(&hexParser<uint32_t, uint32_t>::encode, _1, _2, _3));
                        encodes["HUBInt64"] = move(bind(&hexParser<uint64_t, uint64_t>::encode, _1, _2, _3));

                        encodes["B30UBInt8"] = move(bind(&b230Parser<uint8_t, uint8_t>::encode, _1, _2, _3));
                        encodes["B30UBInt16"] = move(bind(&hexParser<uint16_t, uint16_t>::encode, _1, _2, _3));
                        encodes["B30UBInt32"] = move(bind(&hexParser<uint32_t, uint32_t>::encode, _1, _2, _3));
                        encodes["B30UBInt64"] = move(bind(&hexParser<uint64_t, uint64_t>::encode, _1, _2, _3));
                        //无符号小端
                        encodes["ULInt8"] = move(bind(&byteParser<uint8_t, uint8_t, ELigEndial<uint8_t, uint8_t>,
                                                                  DLigEndial<uint8_t, uint8_t>>::encode,
                                                      _1, _2, _3));
                        encodes["ULInt16"] = move(bind(&byteParser<uint16_t, uint16_t, ELigEndial<uint16_t, uint16_t>,
                                                                   DLigEndial<uint16_t, uint16_t>>::encode,
                                                       _1, _2, _3));
                        encodes["ULInt32"] = move(bind(&byteParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                                                                   DLigEndial<uint32_t, uint32_t>>::encode,
                                                       _1, _2, _3));
                        encodes["ULInt64"] = move(bind(&byteParser<uint64_t, uint64_t, ELigEndial<uint64_t, uint64_t>,
                                                                   DLigEndial<uint64_t, uint64_t>>::encode,
                                                       _1, _2, _3));

                        encodes["HULInt8"] = move(bind(&hexParser<uint8_t, uint8_t, ELigEndial<uint8_t, uint8_t>,
                                                                  DLigEndial<uint8_t, uint8_t>>::encode,
                                                       _1, _2, _3));
                        encodes["HULInt16"] = move(bind(&hexParser<uint16_t, uint16_t, ELigEndial<uint16_t, uint16_t>,
                                                                   DLigEndial<uint16_t, uint16_t>>::encode,
                                                        _1, _2, _3));
                        encodes["HULInt32"] = move(bind(&hexParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                                                                   DLigEndial<uint32_t, uint32_t>>::encode,
                                                        _1, _2, _3));
                        encodes["HULInt64"] = move(bind(&hexParser<uint64_t, uint64_t, ELigEndial<uint64_t, uint64_t>,
                                                                   DLigEndial<uint64_t, uint64_t>>::encode,
                                                        _1, _2, _3));

                        encodes["AsciiToHex"] = move(bind(&AsciiToHexParser::encode, _1, _2, _3));

                        //有符号大端
                        encodes["SBInt8"] = move(bind(&byteParser<int8_t, int8_t>::encode, _1, _2, _3));
                        encodes["SBInt16"] = move(bind(&byteParser<int16_t, int16_t>::encode, _1, _2, _3));
                        encodes["SBInt32"] = move(bind(&byteParser<int32_t, int32_t>::encode, _1, _2, _3));
                        encodes["SBInt64"] = move(bind(&byteParser<int64_t, int64_t>::encode, _1, _2, _3));

                        encodes["HSBInt8"] = move(bind(&hexParser<int8_t, int8_t>::encode, _1, _2, _3));
                        encodes["HSBInt16"] = move(bind(&hexParser<int16_t, int16_t>::encode, _1, _2, _3));
                        encodes["HSBInt32"] = move(bind(&hexParser<int32_t, int32_t>::encode, _1, _2, _3));
                        encodes["HSBInt64"] = move(bind(&hexParser<int64_t, int64_t>::encode, _1, _2, _3));
                        //有符号小端
                        encodes["SLInt8"] = move(bind(&byteParser<int8_t, int8_t, ELigEndial<int8_t, int8_t>, DLigEndial<int8_t, int8_t>>::encode, _1, _2, _3));
                        encodes["SLInt16"] = move(bind(&byteParser<int16_t, int16_t, ELigEndial<int16_t, int16_t>, DLigEndial<int16_t, int16_t>>::encode, _1, _2, _3));
                        encodes["SLInt32"] = move(bind(&byteParser<int32_t, int32_t, ELigEndial<int32_t, int32_t>, DLigEndial<int32_t, int32_t>>::encode, _1, _2, _3));
                        encodes["SLInt64"] = move(bind(&byteParser<int64_t, int64_t, ELigEndial<int64_t, int64_t>, DLigEndial<int64_t, int64_t>>::encode, _1, _2, _3));

                        encodes["HSLInt8"] = move(bind(&hexParser<int8_t, int8_t, ELigEndial<int8_t, int8_t>,
                                                                  DLigEndial<int8_t, int8_t>>::encode,
                                                       _1, _2, _3));
                        encodes["HSLInt16"] = move(bind(&hexParser<int16_t, int16_t, ELigEndial<int16_t, int16_t>,
                                                                   DLigEndial<int16_t, int16_t>>::encode,
                                                        _1, _2, _3));
                        encodes["HSLInt32"] = move(bind(&hexParser<int32_t, int32_t, ELigEndial<int32_t, int32_t>,
                                                                   DLigEndial<int32_t, int32_t>>::encode,
                                                        _1, _2, _3));
                        encodes["HSLInt64"] = move(bind(&hexParser<int64_t, int64_t, ELigEndial<int64_t, int64_t>,
                                                                   DLigEndial<int64_t, int64_t>>::encode,
                                                        _1, _2, _3));

                        //bitField
                        encodes["SBBitField8"] = move(bind(&BitField<int8_t, int8_t>::encodeBitField, _1, _2, _3));
                        encodes["SBBitField16"] = move(bind(&BitField<int16_t, int16_t>::encodeBitField, _1, _2, _3));
                        encodes["SLBitField8"] = move(bind(&BitField<int8_t, int8_t, ELigEndial<int8_t, int8_t>,
                                                                     DLigEndial<int8_t, int8_t>>::encodeBitField,
                                                           _1, _2, _3));
                        encodes["SLBitField16"] = move(bind(&BitField<int16_t, int16_t, ELigEndial<int16_t, int16_t>,
                                                                      DLigEndial<int16_t, int16_t>>::encodeBitField,
                                                            _1, _2, _3));
                        //bit
                        encodes["SBBit8"] = move(bind(&Bit<int8_t, int8_t>::encodeBit, _1, _2, _3));
                        encodes["SBBit16"] = move(bind(&Bit<int16_t, int16_t>::encodeBit, _1, _2, _3));
                        encodes["SLBit8"] = move(bind(&Bit<int8_t, int8_t, ELigEndial<int8_t, int8_t>,
                                                           DLigEndial<int8_t, int8_t>>::encodeBit,
                                                      _1, _2, _3));
                        encodes["SLBit16"] = move(bind(&Bit<int16_t, int16_t, ELigEndial<int16_t, int16_t>,
                                                            DLigEndial<int16_t, int16_t>>::encodeBit,
                                                       _1, _2, _3));
                        //float大端
                        encodes["BFloat32"] = move(bind(&byteParser<uint32_t, float>::encode, _1, _2, _3));
                        encodes["BFloat64"] = move(bind(&byteParser<uint64_t, double>::encode, _1, _2, _3));
                        //float小端
                        encodes["LFloat32"] = move(bind(&byteParser<uint32_t, float, ELigEndial<uint32_t, float>,
                                                                    DLigEndial<uint32_t, float>>::encode,
                                                        _1, _2, _3));
                        encodes["LFloat64"] = move(bind(&byteParser<uint64_t, double, ELigEndial<uint64_t, double>,
                                                                    DLigEndial<uint64_t, double>>::encode,
                                                        _1, _2, _3));
                        encodes["LecsLen"] = move(bind(&LecsParser::ELecsLen, _1, _2, _3));
                        //电总十进制字符串转16进制字符串
                        encodes["StrDecToHEX"] = move(bind(&LecsParser::SDecToHEX, _1, _2, _3));
                        encodes["LecsLenHex"] = move(bind(&LecsParserByte::ELecsLen, _1, _2, _3));
                        encodes["HB"] = move(bind(&HBStrParser::encode, _1, _2, _3));
                        encodes["BH"] = move(bind(&BHStrParser::encode, _1, _2, _3));
                        encodes["TwoHexStrToByte"] = move(bind(&BHStrParser::HexStrToByte, _1, _2, _3));
                        encodes["BB30"] = move(bind(&BB30StrParser::encode, _1, _2, _3));
                        encodes["B30B"] = move(bind(&B30BStrParser::encode, _1, _2, _3));
                        encodes["HEXB30"] = move(bind(&HEXB30StrParser::encode, _1, _2, _3));

                        encodes["HEXSTRUBInt"] = move(bind(&hexParser<uint32_t, uint32_t>::encode, _1, _2, _3));
                        encodes["HEXSTRULInt"] = move(bind(&hexParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                                                                      DLigEndial<uint32_t, uint32_t>>::encode,
                                                           _1, _2, _3));
                        encodes["HEXSTRSBInt"] = move(bind(&hexParser<int32_t, int32_t, ELigEndial<int32_t, int32_t>,
                                                                      DLigEndial<int32_t, int32_t>>::encode,
                                                           _1, _2, _3));
                        encodes["HEXSTRBFloat32"] = move(bind(&hexParser<uint32_t, float>::encode, _1, _2, _3));
                        encodes["HEXSTRLFloat32"] = move(bind(&hexParser<uint32_t, float, ELigEndial<uint32_t, float>,
                                                                         DLigEndial<uint32_t, float>>::encode,
                                                              _1, _2, _3));
                        encodes["HEXSTRBFloat64"] = move(bind(&hexParser<uint64_t, double>::encode, _1, _2, _3));
                        encodes["HEXSTRLFloat64"] = move(bind(&hexParser<uint64_t, double, ELigEndial<uint64_t, double>,
                                                                         DLigEndial<uint64_t, double>>::encode,
                                                              _1, _2, _3));
                        encodes["JKQFloat30"] = move(bind(&jkQFloatParser::encode, _1, _2, _3));
                }

                string parserManage::GetParserVersion()
                {
                        return version;
                }

                ecodeFunc parserManage::getEcode(const string &name)
                {
                        try
                        {
                                lock_guard<mutex> lock(lock_);
                                Debugf("parserManage get ecode func name:%s", name.c_str());
                                return encodes.at(name);
                        }
                        catch (out_of_range &e)
                        {
                                Errorf("parser func manage get ecode func is not find name:%s", name.c_str());
                        }
                        catch (exception &e)
                        {
                                Errorf("parser func manage get ecode func unkown exception name:%s msg:%s", name.c_str(), e.what());
                        }
                        ecodeFunc nil;
                        return nil;
                }

                decodeFunc parserManage::getDecode(const string &name)
                {
                        try
                        {
                                lock_guard<mutex> lock(lock_);
                                Debugf("parsermange get decode func name:%s", name.c_str());
                                return decodes.at(name);
                        }
                        catch (out_of_range &e)
                        {
                                Errorf("parser func manage get dcode func is not find name:%s", name.c_str());
                        }
                        catch (exception &e)
                        {
                                Errorf("parser func manage get dcode func unkown exception name:%s msg:%s", name.c_str(), e.what());
                        }
                        decodeFunc nil;
                        return nil;
                }
        }
}
