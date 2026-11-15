#ifndef slhdsa_H
#define slhdsa_H

/*
 * SLH-DSA-SHA2-128s signatures (FIPS 205)
 * https://github.com/jedisct1/slh-dsa.h
 *
 * In exactly one C or C++ file, define SLHDSA_IMPLEMENTATION before including this header.
 */

#include <stddef.h>
#include <stdint.h>

#define slhdsa_PUBLICKEYBYTES 32U
#define slhdsa_SECRETKEYBYTES 64U
#define slhdsa_SEEDBYTES      48U
#define slhdsa_BYTES          7856U
#define slhdsa_PRIMITIVE      "SLH-DSA-SHA2-128s"

#endif
