#include "check_func.h"
namespace xbrother {
namespace action {
static unsigned char tbcrch[] = {
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  1, 192, 128, 65, 0, 193, 129, 64, 0, 193, 129, 64, 1, 192, 128, 65,
  0, 193, 129, 64, 1, 192, 128, 65, 1, 192, 128, 65, 0, 193, 129, 64,};

static unsigned char tbcrcl[] = {
  0, 192, 193, 1, 195, 3, 2, 194, 198, 6, 7, 199, 5, 197, 196, 4,
  204, 12, 13, 205, 15, 207, 206, 14, 10, 202, 203, 11, 201, 9, 8, 200,
  216, 24, 25, 217, 27, 219, 218, 26, 30, 222, 223, 31, 221, 29, 28, 220,
  20, 212, 213, 21, 215, 23, 22, 214, 210, 18, 19, 211, 17, 209, 208, 16,
  240, 48, 49, 241, 51, 243, 242, 50, 54, 246, 247, 55, 245, 53, 52, 244,
  60, 252, 253, 61, 255, 63, 62, 254, 250, 58, 59, 251, 57, 249, 248, 56,
  40, 232, 233, 41, 235, 43, 42, 234, 238, 46, 47, 239, 45, 237, 236, 44,
  228, 36, 37, 229, 39, 231, 230, 38, 34, 226, 227, 35, 225, 33, 32, 224,
  160, 96, 97, 161, 99, 163, 162, 98, 102, 166, 167, 103, 165, 101, 100, 164,
  108, 172, 173, 109, 175, 111, 110, 174, 170, 106, 107, 171, 105, 169, 168, 104,
  120, 184, 185, 121, 187, 123, 122, 186, 190, 126, 127, 191, 125, 189, 188, 124,
  180, 116, 117, 181, 119, 183, 182, 118, 114, 178, 179, 115, 177, 113, 112, 176,
  80, 144, 145, 81, 147, 83, 82, 146, 150, 86, 87, 151, 85, 149, 148, 84,
  156, 92, 93, 157, 95, 159, 158, 94, 90, 154, 155, 91, 153, 89, 88, 152,
  136, 72, 73, 137, 75, 139, 138, 74, 78, 142, 143, 79, 141, 77, 76, 140,
  68, 132, 133, 69, 135, 71, 70, 134, 130, 66, 67, 131, 65, 129, 128, 64,};

static unsigned short ccitt_table[256] = {
  0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
  0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
  0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
  0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
  0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
  0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
  0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
  0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
  0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
  0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
  0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
  0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
  0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
  0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
  0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
  0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
  0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
  0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
  0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
  0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
  0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
  0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
  0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
  0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
  0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
  0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
  0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
  0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
  0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
  0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
  0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
  0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

#define CPH 0
#define CPL 1

unsigned short TwoHexCharToChar(char ch1, char ch2) {
  unsigned short Numb1;
  unsigned short Numb2;

  if (ch1 >= 'A') {
    Numb1 = (toupper(ch1) - '0' - 7) * 16;
  } else {
    Numb1 = (ch1 - '0') * 16;
  }

  if (ch2 >= 'A') {
    Numb2 = (toupper(ch2) - '0' - 7);
  } else {
    Numb2 = (ch2 - '0');
  }

  return (Numb1 + Numb2);
}

bool make_array(const string &value, bool b_hex, std::vector<unsigned char> &buf) {
  int start, end, mid;
  unsigned char b_start, b_end;
  mid = value.find('-');
  start = value.find('[') != string::npos ? value.find('[') + 1 : 0;
  end = value.find(']') != string::npos ? value.find(']') : value.length();
  if ((mid - 2) < start || (mid + 2) >= end) {
    return false;
  }
  b_start = static_cast<unsigned char>(TwoHexCharToChar(value[start], value[start + 1]));
  b_end = static_cast<unsigned char>(TwoHexCharToChar(value[mid + 1], value[mid + 2]));
  if (b_start > b_end) {
    return false;
  }
  buf.reserve(b_end - b_start + 1);
  for (unsigned char b = b_start; b <= b_end; b++) {
    buf.push_back(b);
  }
  return true;
}

void GetCRC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  unsigned short i = 0;
  unsigned short j = 0;
  union {
    unsigned short ival;
    unsigned char cval[2];
  } crcal;
  crcal.ival = 0xFFFF;

  while (i < iStrLen) {
    j = (unsigned short) ((szString[i] ^ crcal.cval[CPH]) & 0x00FF);
    crcal.cval[CPH] = tbcrch[j] ^ crcal.cval[CPL];
    crcal.cval[CPL] = tbcrcl[j];
    i++;
  }
  buf.resize(2);
  if (endian == "B") {
    buf[1] = crcal.cval[CPH];
    buf[0] = crcal.cval[CPL];
  } else {
    buf[0] = crcal.cval[CPH];
    buf[1] = crcal.cval[CPL];
  }
}

void GetLRC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  if (iStrLen % 2 != 0) {
    return;
  }
  unsigned char uchSum = 0;
  for (int i = 0; i < iStrLen; i += 2) {
    uchSum += (unsigned char) TwoHexCharToChar(szString[i], szString[i + 1]);
  }
  uchSum = 256 - uchSum;
  char pchLRC[3];
  sprintf(pchLRC, "%02X", uchSum);
  buf.resize(2);
  if (endian == "L") {
    buf[0] = pchLRC[1];
    buf[1] = pchLRC[0];
  } else {
    buf[0] = pchLRC[0];
    buf[1] = pchLRC[1];
  }
}

void CalcCheck(const string &func, const unsigned char *szString, int iStrLen, const string &endian,
               std::vector<unsigned char> &buf) {
  if (func == "crc") {
      return GetCRC(szString, iStrLen, endian, buf);
  }
  if (func == "lrc") {
      return GetLRC(szString, iStrLen, endian, buf);
  }
  if (func == "checksum") {
      return GetCheckSum(szString, iStrLen, endian, buf);
  }
  if (func == "checksumhex") {
      return GetCheckSumHex(szString, iStrLen, endian, buf);
  }
  if (func == "sum") {
      return GetSum(szString, iStrLen, endian, buf);
  }
  if (func == "sumlen1") {
      return GetSumLen1(szString, iStrLen, buf);
  }
  if (func == "sm21") {
      return GetSM21(szString, iStrLen, endian, buf);
  }
  if (func == "crcsc") {
      return GetCRCSC(szString, iStrLen, endian, buf);
  }
  if (func == "sum30") {
      return GetSum30(szString, iStrLen, endian, buf);
  }
  if (func == "crc16ccitt") {
      return GetCRC16_CCITT(szString, iStrLen, endian, buf);
  }
  if (func == "crc16ccittfalse") {
      return GetCRC16_CCITT_FALSE(szString, iStrLen, endian, buf);
  }
  if (func == "crc16xmodem") {
      return GetCRC16_XMODEM(szString, iStrLen, endian, buf);
  }
  if (func == "crc16x25") {
      return GetCRC16_X25(szString, iStrLen, endian, buf);
  }
  if (func == "crc16modbus") {
      return GetCRC16_MODBUS(szString, iStrLen, endian, buf);
  }
  if (func == "crc16ibm") {
      return GetCRC16_IBM(szString, iStrLen, endian, buf);
  }
  if (func == "crc16maxim") {
      return GetCRC16_MAXIM(szString, iStrLen, endian, buf);
  }
  if (func == "crc16usb") {
      return GetCRC16_USB(szString, iStrLen, endian, buf);
  }
  if (func == "sumcomplement") {
      return GetSumComplement(szString, iStrLen, endian, buf);
  }
  if (func == "asciixor") {
      return GetAsciiXor(szString, iStrLen, endian, buf);
  }
  if (func == "sumonescomplement") {
      return GetSumOnesComplement(szString, iStrLen, endian, buf);
  }
}

void GetCheckSum(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  int sum = 0;
  for (int i = 0; i < iStrLen; i++) {
    sum += szString[i];
  }
  sum = ~(sum % 65536) + 1;
  unsigned char b_byte = (sum & 0xFF00) >> 8;
  unsigned char l_byte = sum & 0xFF;
  buf.resize(4);
  if (endian == "L") {
    buf[2] = (b_byte >> 4) > 9 ? (b_byte >> 4) + 0x37 : (b_byte >> 4) + 0x30;
    buf[3] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
    buf[0] = (l_byte >> 4) > 9 ? (l_byte >> 4) + 0x37 : (l_byte >> 4) + 0x30;
    buf[1] = (l_byte & 0x0F) > 9 ? (l_byte & 0x0F) + 0x37 : (l_byte & 0x0F) + 0x30;
  } else {
    buf[0] = (b_byte >> 4) > 9 ? (b_byte >> 4) + 0x37 : (b_byte >> 4) + 0x30;
    buf[1] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
    buf[2] = (l_byte >> 4) > 9 ? (l_byte >> 4) + 0x37 : (l_byte >> 4) + 0x30;
    buf[3] = (l_byte & 0x0F) > 9 ? (l_byte & 0x0F) + 0x37 : (l_byte & 0x0F) + 0x30;
  }
}

void GetCheckSumHex(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  int sum = 0;
  if (iStrLen == 6){
    for (int i = 0; i < iStrLen; i++) {
      sum += szString[i];
    }
  }else {
    for (int i = 0; i < 4; i++) {
      sum += szString[i];
    }
    int c_len = szString[4] >> 4;
    int l_len = (szString[4] & 3) * 256;
    sum += c_len;
    sum += l_len;
    for (int i = 5; i < iStrLen; i++) {
      sum += szString[i];
    }
  }

  sum = ~(sum % 65536) + 1;
  unsigned char b_byte = (sum & 0xFF00) >> 8;
  unsigned char l_byte = sum & 0xFF;
  buf.resize(2);
  if (endian == "L") {
    buf[1] = b_byte;
    buf[0] = l_byte;
  } else {
    buf[0] = b_byte;
    buf[1] = l_byte;
  }
}

void GetSum(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  int sum = 0;
  for (int i = 0; i < iStrLen; i++) {
    sum += szString[i];
  }
  unsigned char b_byte = (sum & 0xFF00) >> 8;
  unsigned char l_byte = sum & 0xFF;
  buf.resize(2);
  if (endian == "L") {
    buf[0] = l_byte;
    buf[1] = b_byte;
  } else {
    buf[0] = b_byte;
    buf[1] = l_byte;
  }
}

void GetSumLen1(const unsigned char *szString, int iStrLen, std::vector<unsigned char> &buf) {
    int sum = 0;
    for (int i = 0; i < iStrLen; i++) {
        sum += szString[i];
    }
    unsigned char l_byte = sum & 0xFF;
    buf.resize(1);
    buf[0] = l_byte;
}

void GetSM21(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  int sum = 0;
  for (int i = 0; i < iStrLen; i++) {
    if (szString[i] == 0x2C) {
      continue;
    }
    sum += szString[i];
  }
  unsigned char b_byte = sum & 0xFF;
  b_byte = ~b_byte;
  buf.resize(2);
  buf[0] = (b_byte >> 4) > 9 ? (b_byte >> 4) + 0x37 : (b_byte >> 4) + 0x30;
  buf[1] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
}

void GetCRCSC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  unsigned short crc = 0;
  for (int i = 0; i < iStrLen; i++) {
    crc = ccitt_table[(crc >> 8 ^ szString[i]) & 0xFF] ^ (crc << 8);
  }
  buf.resize(2);
  if (endian == "L") {
    buf[0] = crc & 0xFF;
    buf[1] = (crc & 0xFF00) >> 8;
  } else {
    buf[0] = (crc & 0xFF00) >> 8;
    buf[1] = crc & 0xFF;
  }
}

void GetSum30(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
  int sum = 0;
  for (int i = 0; i < iStrLen; i++) {
    sum += szString[i];
  }
  unsigned char l_byte = sum & 0xFF;
  buf.resize(2);
  buf[0] = (l_byte >> 4) + 0x30;
  buf[1] = (l_byte & 0x0F) + 0x30;
}

/**
**************************************************************************************************
* @Brief    Single byte data inversion
* @Param
*            @DesBuf: destination buffer
*            @SrcBuf: source buffer
* @RetVal    None
* @Note      (MSB)0101_0101 ---> 1010_1010(LSB)
**************************************************************************************************
*/
void InvertUint8(unsigned char *DesBuf, unsigned char *SrcBuf) {
    int i;
    unsigned char temp = 0;
    for(i = 0; i < 8; i++) {
        if(SrcBuf[0] & (1 << i)) {
            temp |= 1<<(7-i);
        }
    }
    DesBuf[0] = temp;
}
/**
**************************************************************************************************
* @Brief    double byte data inversion
* @Param
*            @DesBuf: destination buffer
*            @SrcBuf: source buffer
* @RetVal    None
* @Note      (MSB)0101_0101_1010_1010 ---> 0101_0101_1010_1010(LSB)
**************************************************************************************************
*/
void InvertUint16(unsigned short *DesBuf, unsigned short *SrcBuf) {
    int i;
    unsigned short temp = 0;
    for(i = 0; i < 16; i++) {
        if(SrcBuf[0] & (1 << i)) {
            temp |= 1<<(15 - i);
        }
    }
    DesBuf[0] = temp;
}
void GetCRC16_CCITT(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = wCRCin & 0xFF;
        buf[1] = (wCRCin & 0xFF00) >> 8;
    } else {
        buf[0] = (wCRCin & 0xFF00) >> 8;
        buf[1] = wCRCin & 0xFF;
    }
}
void GetCRC16_CCITT_FALSE(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0xFFFF;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    buf.resize(2);
    if (endian == "L") {
        buf[0] = wCRCin & 0xFF;
        buf[1] = (wCRCin & 0xFF00) >> 8;
    } else {
        buf[0] = (wCRCin & 0xFF00) >> 8;
        buf[1] = wCRCin & 0xFF;
    }
}
void GetCRC16_XMODEM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
    buf.resize(2);
    while (iStrLen--)
    {
        wChar = *(szString++);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    if (endian == "L") {
        buf[0] = wCRCin & 0xFF;
        buf[1] = (wCRCin & 0xFF00) >> 8;
    } else {
        buf[0] = (wCRCin & 0xFF00) >> 8;
        buf[1] = wCRCin & 0xFF;
    }
}
void GetCRC16_X25(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0xFFFF;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0;i < 8;i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = (wCRCin^0xFFFF) & 0xFF;
        buf[1] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
    } else {
        buf[0] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
        buf[1] = (wCRCin^0xFFFF) & 0xFF;
    }
}
void GetCRC16_MODBUS(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0xFFFF;
    unsigned short wCPoly = 0x8005;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = wCRCin & 0xFF;
        buf[1] = (wCRCin & 0xFF00) >> 8;
    } else {
        buf[0] = (wCRCin & 0xFF00) >> 8;
        buf[1] = wCRCin & 0xFF;
    }
}
void GetCRC16_IBM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x8005;
    unsigned char wChar = 0;
    int iTemp = iStrLen;
    while (iStrLen > 0)
    {
        iStrLen--;
        wChar = szString[iTemp-iStrLen-1];
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin,&wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = wCRCin & 0xFF;
        buf[1] = (wCRCin & 0xFF00) >> 8;
    } else {
        buf[0] = (wCRCin & 0xFF00) >> 8;
        buf[1] = wCRCin & 0xFF;
    }
}
void GetCRC16_MAXIM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x8005;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = (wCRCin^0xFFFF) & 0xFF;
        buf[1] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
    } else {
        buf[0] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
        buf[1] = (wCRCin^0xFFFF) & 0xFF;
    }
}
void GetCRC16_USB(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf)
{
    unsigned short wCRCin = 0xFFFF;
    unsigned short wCPoly = 0x8005;
    unsigned char wChar = 0;
    while (iStrLen--)
    {
        wChar = *(szString++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for(int i = 0; i < 8; i++)
        {
            if(wCRCin & 0x8000)
            {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            }
            else
            {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    buf.resize(2);
    if (endian == "L") {
        buf[0] = (wCRCin^0xFFFF) & 0xFF;
        buf[1] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
    } else {
        buf[0] = ((wCRCin^0xFFFF) & 0xFF00) >> 8;
        buf[1] = (wCRCin^0xFFFF) & 0xFF;
    }
}

//和的补码
void GetSumComplement(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
    int sum = 0;
    for (int i = 0; i < iStrLen; i++) {
        sum += szString[i];
    }
    unsigned char b_byte = (((sum^0xFFFF)+1) & 0xFF00) >> 8;
    unsigned char l_byte = ((sum^0xFFFF)+1) & 0xFF;
    buf.resize(2);
    if (endian == "L") {
        buf[0] = l_byte;
        buf[1] = b_byte;
    } else {
        buf[0] = b_byte;
        buf[1] = l_byte;
    }
}

//和的取反
void GetSumOnesComplement(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
    int sum = 0;
    for (int i = 0; i < iStrLen; i++) {
        sum += szString[i];
    }
    unsigned char b_byte = ((sum^0xFFFF) & 0xFF00) >> 8;
    unsigned char l_byte = (sum^0xFFFF) & 0xFF;
    buf.resize(2);
    if (endian == "L") {
        buf[0] = l_byte;
        buf[1] = b_byte;
    } else {
        buf[0] = b_byte;
        buf[1] = l_byte;
    }
}

//所有字符ascii求异或
void GetAsciiXor(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf) {
    int result = 0;
    for (int i = 0; i < iStrLen; i++) {
        result ^= szString[i];
    }
    unsigned char b_byte = result & 0xFF;
    buf.resize(2);
    if (endian == "L") {
        buf[1] = (b_byte >> 4) > 9 ? (b_byte >> 4) + 0x37 : (b_byte >> 4) + 0x30;
        buf[0] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
    } else {
        buf[0] = (b_byte >> 4) > 9 ? (b_byte >> 4) + 0x37 : (b_byte >> 4) + 0x30;
        buf[1] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
    }
}


} // namespace action
} // namespace xbrother