#ifndef XWEB_CRYPTO_H
#define XWEB_CRYPTO_H

using namespace std;
typedef struct {
  uint32_t eK[44], dK[44];
  int rounds;
} AESKEY;
#define ROF32(x, n) ((x << n) | (x >> (32 - n)))

#define ROR32(x, n) ((x >> n) | (x << (32 - n)))

#define BYTE(x, n) (((x) >> ((n)*8)) & 0xff)

#define MIX(x)                                                                \
  (((S[BYTE((x), 2)] << 24) & 0xff000000) ^                                   \
   ((S[BYTE((x), 1)] << 16) & 0xff0000) ^ ((S[BYTE((x), 0)] << 8) & 0xff00) ^ \
   ((S[BYTE((x), 3)]) & 0xff))

#define LOAD32(x, y)                                                      \
  do {                                                                    \
    (x) = ((uint32_t)((y)[0] & 0xff) << 24) |                             \
          ((uint32_t)((y)[1] & 0xff) << 16) |                             \
          ((uint32_t)((y)[2] & 0xff) << 8) | ((uint32_t)((y)[3] & 0xff)); \
  } while (0)

#define STORE32(x, y)                       \
  do {                                      \
    (y)[0] = (uint8_t)(((x) >> 24) & 0xff); \
    (y)[1] = (uint8_t)(((x) >> 16) & 0xff); \
    (y)[2] = (uint8_t)(((x) >> 8) & 0xff);  \
    (y)[3] = (uint8_t)((x)&0xff);           \
  } while (0)
  
uint8_t hexCharToUint8(char c);

void hexStringToUint8Array(const std::string &hexString, uint8_t *result);

int KeyExpansion(uint8_t *key, AESKEY *aeskey);

void loadStateArray(uint8_t (*state)[4], uint8_t *in);

void storeStateArray(uint8_t (*state)[4], uint8_t *out);

void shiftRows(uint8_t (*state)[4]);

void invShiftRows(uint8_t (*state)[4]);

uint8_t GMul(uint8_t u, uint8_t v);

void mixColumns(uint8_t (*state)[4]);

void invMixColumns(uint8_t (*state)[4]);

int addRoundKey(uint8_t (*state)[4], const uint32_t *key);

int subBytes(uint8_t (*state)[4]);

int invSubBytes(uint8_t (*state)[4]);

void aesEncryptBlock(uint8_t *mblock, uint8_t *cblock, uint8_t *key);

void aesDecryptBlock(uint8_t *mblock, uint8_t *cblock, uint8_t *key);

int splitBlock(char *message, uint8_t **blocks);

uint8_t *aesEncryptCBC(uint8_t *blocks, uint8_t *key, int block_num,
                       uint8_t *iv);
void aesDecryptCBC(uint8_t *blocks, uint8_t *key, int block_num, uint8_t *iv);

#endif