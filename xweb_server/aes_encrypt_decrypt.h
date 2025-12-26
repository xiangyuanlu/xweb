#pragma once

#include "encrypt_decrypt.h"

namespace encrypt_decrypt_util {
class AESEncryptDecrypt : public EncryptDecrypt {
 public:
  AESEncryptDecrypt() = default;
  ~AESEncryptDecrypt() = default;

  bool EncryptData(const std::string &src, std::string &dest) override;

  bool DecryptData(const std::string &src, std::string &dest) override;

  bool BaseDataDecode(const std::string &src, std::string &dest) override;

  bool Test(const std::string &src, std::string &dest);

 private:
  bool Base64Decode(const std::string &src, std::string &dest);
  bool Base64Decode2(const std::string &src, std::string &dest);
  bool AESDecryptData(const std::string &src, std::string &dest);
  bool EVPDecryptData(const std::string &src, std::string &dest);

 private:
  const std::string m_key = "gongjikeji201909";  //使用固定密钥
};

}  // namespace encrypt_decrypt_util