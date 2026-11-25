# slh-dsa.h

`slh-dsa.h` is a compact, single-file, self-contained implementation of SLH-DSA-SHA2-128s (FIPS 205) written in portable C.

## Constants

+---------------------------+-------+-------------------------------------------+
| Constant                  | Bytes | Description                               |
+---------------------------+-------+-------------------------------------------+
| slhdsa_PUBLICKEYBYTES     |    32 | Public key (PK.seed || PK.root)           |
| slhdsa_SECRETKEYBYTES     |    64 | Secret key (SK.seed || SK.prf || PK)      |
| slhdsa_SEEDBYTES          |    48 | Secret seed for key generation            |
| slhdsa_RNDBYTES           |    16 | Optional per-signature randomness         |
| slhdsa_BYTES              |  7856 | Detached signature                        |
| slhdsa_CONTEXTBYTES_MAX   |   255 | Maximum FIPS 205 context string length    |
+---------------------------+-------+-------------------------------------------+

## Integration

Include `slh-dsa.h` normally wherever declarations are needed.

In one C or C++ source file, define `SLHDSA_IMPLEMENTATION` before including `slh-dsa.h` to emit the implementation:

```c
#define SLHDSA_IMPLEMENTATION
#include "slh-dsa.h"
```

And you're done :)

To force a specific SHA-256 backend at compile time, define `SLHDSA_SHA256_PORTABLE`, `SLHDSA_SHA256_ARM64`, or `SLHDSA_SHA256_X86_64` alongside `SLHDSA_IMPLEMENTATION`.

## Usage

`slh-dsa.h` keeps random number generation outside the core so that it stays self-contained across desktop, server, and embedded targets.

Supply 48 cryptographically random bytes from your platform CSPRNG to `slhdsa_seed_keypair`, and supply 16 fresh random bytes in `rnd` for hedged signing (or pass `NULL` to select deterministic signing):

```c
uint8_t     seed[slhdsa_SEEDBYTES];
uint8_t     pk[slhdsa_PUBLICKEYBYTES];
uint8_t     sk[slhdsa_SECRETKEYBYTES];
uint8_t     rnd[slhdsa_RNDBYTES];
uint8_t     sig[slhdsa_BYTES];
const char *msg = "Firmware image digest or payload";

/* Fill seed (48 bytes) and rnd (16 bytes) from your OS CSPRNG first. */
if (slhdsa_seed_keypair(pk, sk, seed) != 0) {
    /* Handle error. */
}

if (slhdsa_sign_detached(sig, msg, 32, sk, rnd) != 0) {
    /* Handle error. */
}

if (slhdsa_verify_detached(sig, sizeof sig, msg, 32, pk) != 0) {
    /* Invalid signature. */
}
```

To bind signatures to a domain-separation context string of up to 255 bytes, use `slhdsa_sign_detached_ctx` and `slhdsa_verify_detached_ctx`.
