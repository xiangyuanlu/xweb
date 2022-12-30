#ifndef COMPRESS_GZ
#define COMPRESS_GZ
int gzCompress(const char *src, int srcLen, char *dest, int destLen);

int gzDecompress(const char *src, int srcLen, const char *dst, int dstLen);

#endif