#ifndef XWEB_CRYPTO_H
#define XWEB_CRYPTO_H


using namespace std;


bitset<28> RotateL(bitset<28> &in, int loop);

void Des_SetKey(bitset<64> g_key,bitset<48> g_subKeys[16]);

bitset<64> Transform64_64(bitset<64> &out, const bitset<64> &in,
                          const int *table, int len) ;

bitset<48> Transform48_32(bitset<48> &out, const bitset<32> &in,
                          const int *table, int len) ;

bitset<32> Transform32_32(bitset<32> &out, const bitset<32> &in,
                          const int *table, int len) ;

void Xor(bitset<32> &ina, const bitset<32> &inb) ;

void Xor48(bitset<48> &ina, const bitset<48> &inb) ;

string Des_Run(string in, int type,bitset<48> g_subKeys[]) ;

string remove(string inputtext);

string generatekey();


#endif