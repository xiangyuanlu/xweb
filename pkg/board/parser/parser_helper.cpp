#include "parser_helper.h"

#include "Poco/Bugcheck.h"

using namespace Poco;

unsigned short TwoHexCharToChar(char ch1, char ch2) {
  unsigned short Numb1;
  unsigned short Numb2;
  if (ch1 == 0x20 && ch2 == 0x20) {
    return 0;
  }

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
