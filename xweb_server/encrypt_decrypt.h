#pragma once
#include <string>
namespace encrypt_decrypt_util {
class EncryptDecrypt {
 public:
  EncryptDecrypt() = default;
  virtual ~EncryptDecrypt() = default;

 public:
  virtual bool EncryptData(const std::string &src, std::string &dest) = 0;
  virtual bool DecryptData(const std::string &src, std::string &dest) = 0;
  virtual bool BaseDataDecode(const std::string &src, std::string &dest) = 0;
};
}  // namespace encrypt_decrypt_util