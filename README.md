# slh-dsa.h

`slh-dsa.h` is a compact, single-file, self-contained implementation of SLH-DSA-SHA2-128s (FIPS 205) written in portable C.

It uses no dynamic memory allocation, compiles to about 7 KB of code (x86_64, aarch64) and keeps peak library stack usage around 3 KB.

## Constants

```text
+---------------------------+-------+----------------------------------------+
| Constant                  | Bytes | Description                            |
+---------------------------+-------+----------------------------------------+
| slhdsa_PUBLICKEYBYTES     |    32 | Public key (PK.seed || PK.root)        |
| slhdsa_SECRETKEYBYTES     |    64 | Secret key (SK.seed || SK.prf || PK)   |
| slhdsa_SEEDBYTES          |    48 | Secret seed for key generation         |
| slhdsa_RNDBYTES           |    16 | Optional per-signature randomness      |
| slhdsa_BYTES              |  7856 | Detached signature                     |
| slhdsa_CONTEXTBYTES_MAX   |   255 | Maximum FIPS 205 context string length |
+---------------------------+-------+----------------------------------------+
```

## Integration

Include `slh-dsa.h` normally wherever declarations are needed.

In one C or C++ source file, define `SLHDSA_IMPLEMENTATION` before including `slh-dsa.h` to emit the implementation:

```c
#define SLHDSA_IMPLEMENTATION
#include "slh-dsa.h"
```

And you're done :)

SHA-256 uses the CPU's SHA instructions when both the CPU and the compiler support them.
No special compiler flags are needed.

Multithreaded programs should call `slhdsa_init()` once before starting threads.

To force a specific SHA-256 backend, define `SLHDSA_SHA256_PORTABLE`, `SLHDSA_SHA256_ARM64`, or `SLHDSA_SHA256_X86_64` alongside `SLHDSA_IMPLEMENTATION`.
The last two skip the CPU check, so the program will crash on CPUs without these instructions.

A backend must be forced in SGX enclaves, and in AArch64 Linux programs that don't use the C library.

## Using your own SHA-256 implementation

If your application already has a SHA-256 implementation, `slh-dsa.h` can use it instead of its own.

Define `SLHDSA_SHA256_CUSTOM` and provide a state type and three functions before including the header.

With libsodium, this is all you need:

```c
#include <sodium.h>

#define slhdsa_sha256_state  crypto_hash_sha256_state
#define slhdsa_sha256_init   crypto_hash_sha256_init
#define slhdsa_sha256_update crypto_hash_sha256_update
#define slhdsa_sha256_final  crypto_hash_sha256_final

#define SLHDSA_SHA256_CUSTOM
#define SLHDSA_IMPLEMENTATION
#include "slh-dsa.h"
```

With other libraries, write the functions yourself:

```c
typedef SHA256_CTX slhdsa_sha256_state;

static void slhdsa_sha256_init(slhdsa_sha256_state *st) { SHA256_Init(st); }
static void slhdsa_sha256_update(slhdsa_sha256_state *st, const uint8_t *in, size_t inlen) { SHA256_Update(st, in, inlen); }
static void slhdsa_sha256_final(slhdsa_sha256_state *st, uint8_t out[32]) { SHA256_Final(out, st); }
```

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
    /* Signing or fault check failed; sig has been wiped. */
}

if (slhdsa_verify_detached(sig, sizeof sig, msg, 32, pk) != 0) {
    /* Invalid signature. */
}
```

To bind signatures to a domain-separation context string of up to 255 bytes, use `slhdsa_sign_detached_ctx` and `slhdsa_verify_detached_ctx`.

## Fault detection

In stateless hash-based signatures, verifying a signature after signing is not sufficient to defend against hardware glitches.

A transient fault during an intermediate Merkle tree computation can alter a subtree root that the next hypertree layer then validly signs with its one-time WOTS+ key.

The resulting faulted signature still passes verification, but signing another message through that subtree later exposes the same WOTS+ key on a second root, and this is not great.

This is why both `slhdsa_sign_detached` and `slhdsa_sign_detached_ctx` run `slhdsa_PASSES_DEFAULT` (`2`) full passes over the same `rnd` (or `PK.seed` when `rnd` is `NULL`) and verify the final signature buffer before returning `0`.

Callers that need a custom pass count between `1` and `slhdsa_PASSES_MAX` (`16`) can call `slhdsa_sign_detached_passes`:

```c
if (slhdsa_sign_detached_passes(sig, msg, mlen, ctx, ctxlen, sk, rnd, 3) != 0) {
    /* Mismatch across passes or verification failure */
}
```

Keep the output `sig` buffer private until signing returns `0`.
