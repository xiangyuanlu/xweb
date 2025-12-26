#include "aes_encrypt_decrypt.h"

#include <openssl/aes.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <vector>

namespace encrypt_decrypt_util {

bool AESEncryptDecrypt::EncryptData(const std::string &src, std::string &dest) {
  if (src.empty()) return false;
  std::cout << "EncryptData src:" << src << std::endl;
  // std::string key = "gongjikeji201909";
  unsigned char iv[AES_BLOCK_SIZE] = {'g', 'o', 'n', 'g', 'j', 'i', 'k', 'e', 'j', 'i', '2', '0', '1', '9', '0', '9'};
  // if (RAND_bytes(iv, AES_BLOCK_SIZE) != 1) {
  //   std::cerr << "Error generating random IV" << std::endl;
  //   return;
  //   }

  // AES加密
  AES_KEY aesKey;
  if (AES_set_encrypt_key((const unsigned char *)m_key.c_str(), 256, &aesKey) != 0) {
    std::cerr << "Error Setting AES encrypt key" << std::endl;
    return false;
  }

  // PKCS7填充
  std::vector<unsigned char> encryptedData;
  auto paddLen = ((src.length() + AES_BLOCK_SIZE - 1) / AES_BLOCK_SIZE) * AES_BLOCK_SIZE;
  encryptedData.resize(paddLen);
  AES_cbc_encrypt((const unsigned char *)src.c_str(), &encryptedData[0], src.length(), &aesKey, iv, AES_ENCRYPT);

  std::cout << "Ciphertext: ";
  for (auto &v : encryptedData) {
    std::cout << std::hex << static_cast<int>(v);
  }
  std::cout << std::endl;

  dest = std::string(encryptedData.begin(), encryptedData.end());
  std::cout << "EncryptData dest:" << dest << std::endl;
  return true;
}

bool AESEncryptDecrypt::DecryptData(const std::string &src, std::string &dest) { return AESDecryptData(src, dest); }

bool AESEncryptDecrypt::BaseDataDecode(const std::string &src, std::string &dest) { return Base64Decode(src, dest); }

bool AESEncryptDecrypt::AESDecryptData(const std::string &src, std::string &dest) {
  if (src.empty()) return false;
  // std::cout << "DecryptData src:" << src << std::endl;
  unsigned char iv[AES_BLOCK_SIZE] = {'g', 'o', 'n', 'g', 'j', 'i', 'k', 'e', 'j', 'i', '2', '0', '1', '9', '0', '9'};
  AES_KEY aesKey;
  // AES解密
  if (AES_set_decrypt_key((const unsigned char *)m_key.c_str(), 128, &aesKey) != 0) {
    std::cerr << "Error Setting AES dencrypt key" << std::endl;
    return false;
  }

  std::vector<unsigned char> decryptedData;
  decryptedData.resize(src.length());
  AES_cbc_encrypt((const unsigned char *)src.c_str(), &decryptedData[0], src.length(), &aesKey, iv, AES_DECRYPT);

  //去除PKCS7填充
  size_t unpaddLen = decryptedData.size();
  while (unpaddLen > 0 && decryptedData[unpaddLen - 1] != '}') {
    unpaddLen--;
  }
  dest = std::string(decryptedData.begin(), decryptedData.begin() + unpaddLen);
  // std::cout << "DecryptData dest:" << dest << std::endl;
  return true;
}

bool AESEncryptDecrypt::EVPDecryptData(const std::string &src, std::string &dest) {
  if (src.empty()) return false;
  // std::cout << "DecryptData src:" << src << std::endl;
  unsigned char iv[AES_BLOCK_SIZE] = {'g', 'o', 'n', 'g', 'j', 'i', 'k', 'e', 'j', 'i', '2', '0', '1', '9', '0', '9'};
  EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
  EVP_CIPHER_CTX_init(ctx);

  std::vector<unsigned char> decryptedData;
  decryptedData.resize(src.length());

  int outLen = 0;
  if (EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), nullptr, (const unsigned char *)m_key.c_str(), iv) != 1) {
    std::cerr << "EVP_DecryptInit_ex error" << std::endl;
    return false;
  }

  if (EVP_DecryptUpdate(ctx, &decryptedData[0], &outLen, (const unsigned char *)src.c_str(), src.length()) != 1) {
    std::cerr << "EVP_DecryptUpdate error" << std::endl;
    return false;
  }

  //该方法返回错误，需要后面的手动去除填充内容
  if (EVP_DecryptFinal_ex(ctx, &decryptedData[0], &outLen) != 0) {
    std::cerr << "EVP_DecryptFinal_ex error" << std::endl;
  }

  size_t unpaddLen = decryptedData.size();
  while (unpaddLen > 0 && decryptedData[unpaddLen - 1] != '}') {
    unpaddLen--;
  }

  dest = std::string(decryptedData.begin(), decryptedData.begin() + unpaddLen);
  // std::cout << "DecryptData dest:" << dest << std::endl;
  return true;
}

bool AESEncryptDecrypt::Base64Decode(const std::string &src, std::string &dest) {
  // std::string strBase64 = "1o/jKmeWIGTmqfE2RNWEw5DxmtuCV7FzVzLbZsxBZ3E52RMr6iYAoklzwS8lfY6HYBWVTHijeUxXFieY8xL+3g==";
  if (src.empty()) return false;
  // std::cout << "Base64Decode src:" << src << std::endl;
  //创建一个BIO对象用于Base64解码
  BIO *bio = BIO_new(BIO_s_mem());
  BIO *base64 = BIO_new(BIO_f_base64());
  //不处理换行符
  BIO_set_flags(base64, BIO_FLAGS_BASE64_NO_NL);

  //将Base64字符串写入BIO对象
  BIO_write(bio, src.c_str(), src.length());
  BIO_flush(bio);
  bio = BIO_push(base64, bio);

  //计算解码后的数据长度
  size_t decodedLen = BIO_pending(bio);
  dest.resize(decodedLen);

  //执行解码
  BIO_read(bio, &dest[0], decodedLen);

  //去除填充
  while (!dest.empty() && (dest.back() == '\0' || dest.back() == '=')) dest.pop_back();

  // std::cout << "Base64Decode dest:" << dest << std::endl;

  //释放资源
  BIO_free_all(base64);

  return true;
}

bool AESEncryptDecrypt::Base64Decode2(const std::string &src, std::string &dest) {
  // std::string strBase64 = "1o/jKmeWIGTmqfE2RNWEw5DxmtuCV7FzVzLbZsxBZ3E52RMr6iYAoklzwS8lfY6HYBWVTHijeUxXFieY8xL+3g==";
  // strBase64.erase(std::remove(strBase64.begin(), strBase64.end(), '='), strBase64.end());
  // size_t lastValidChar = strBase64.find_last_not_of('=');
  // if (lastValidChar != std::string::npos) {
  //   strBase64 = strBase64.substr(0, lastValidChar + 1);
  // }

  if (src.empty()) return false;
  // std::cout << "Base64Decode src:" << src << std::endl;

  //创建一个BIO对象
  BIO *b64 = BIO_new(BIO_f_base64());
  BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);

  //创建一个内存缓冲区BIO对象
  BIO *mem = BIO_new_mem_buf((void *)src.c_str(), -1);

  //把两个BIO对象关联起来
  mem = BIO_push(b64, mem);

  size_t decodedLen = BIO_pending(mem);
  dest.resize(decodedLen);

  //执行解码
  BIO_read(mem, &dest[0], decodedLen);

  //去除填充
  while (!dest.empty() && (dest.back() == '\0' || dest.back() == '=')) dest.pop_back();
  // std::cout << "Base64Decode dest:" << dest << std::endl;

  BIO_free_all(mem);

  return true;
}

bool AESEncryptDecrypt::Test(const std::string &src, std::string &dest) {
  // shell命令：base64 -d aes.txt > bit.txt  aes.txt的内容=strBase64
  std::string strBase64 = "1o/jKmeWIGTmqfE2RNWEw5DxmtuCV7FzVzLbZsxBZ3E52RMr6iYAoklzwS8lfY6HYBWVTHijeUxXFieY8xL+3g==";
  std::ofstream file("/home/xbrother/test/hello/dist/bin/bit11.txt");
  std::string strSrc, strDest;
  Base64Decode(strBase64, strDest);
  file << strDest;
  file.close();

  std::string shellOut, myOut;
  // std::stringstream ss;
  std::ifstream shellFile("/home/xbrother/test/hello/dist/bin/bit.txt");
  std::ifstream myFile("/home/xbrother/test/hello/dist/bin/bit11.txt");
  std::getline(shellFile, shellOut);
  std::getline(myFile, myOut);
  // shellFile >> shellOut;
  // myFile >> myOut;
  std::cout << "shellOut:" << shellOut << std::endl;
  std::cout << "shell size:" << shellOut.length() << std::endl;
  std::cout << "myOut:" << myOut << std::endl;
  std::cout << "my size:" << myOut.length() << std::endl;

  std::string shellDest, myDest;
  DecryptData(shellOut, shellDest);
  DecryptData(myOut, myDest);
  std::cout << "shellDest:" << shellDest << std::endl;
  std::cout << "shell dest size:" << shellDest.length() << std::endl;
  std::cout << "myDest:" << myDest << std::endl;
  std::cout << "my dest size:" << myDest.length() << std::endl;
  return true;
}
}  // namespace encrypt_decrypt_util