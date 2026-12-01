// SPDX-License-Identifier: MIT
// Minimal PSA SHA-256 bridge backed by mbedTLS SHA-256 for eh_agent when
// SecTrustKey provides its custom EdDSA-enabled mbedTLS component without
// full PSA Crypto enabled.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "psa/crypto.h"
#include "mbedtls/sha256.h"

static mbedtls_sha256_context *get_ctx(psa_hash_operation_t *operation)
{
    _Static_assert(sizeof(uintptr_t) <= sizeof(operation->MBEDTLS_PRIVATE(id)),
                   "pointer must fit in psa_hash_operation_t::id");
    return (mbedtls_sha256_context *)(uintptr_t)operation->MBEDTLS_PRIVATE(id);
}

psa_status_t psa_crypto_init(void)
{
    return PSA_SUCCESS;
}

psa_status_t psa_hash_setup(psa_hash_operation_t *operation, psa_algorithm_t alg)
{
    if (!operation || alg != PSA_ALG_SHA_256) {
        return PSA_ERROR_NOT_SUPPORTED;
    }
    if (operation->MBEDTLS_PRIVATE(id) != 0) {
        return PSA_ERROR_BAD_STATE;
    }
    mbedtls_sha256_context *ctx = (mbedtls_sha256_context *)calloc(1, sizeof(*ctx));
    if (!ctx) {
        return PSA_ERROR_INSUFFICIENT_MEMORY;
    }
    mbedtls_sha256_init(ctx);
    if (mbedtls_sha256_starts(ctx, 0) != 0) {
        mbedtls_sha256_free(ctx);
        free(ctx);
        return PSA_ERROR_HARDWARE_FAILURE;
    }
    operation->MBEDTLS_PRIVATE(id) = (unsigned int)(uintptr_t)ctx;
    return PSA_SUCCESS;
}

psa_status_t psa_hash_update(psa_hash_operation_t *operation,
                             const uint8_t *input,
                             size_t input_length)
{
    if (!operation) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }
    mbedtls_sha256_context *ctx = get_ctx(operation);
    if (!ctx) {
        return PSA_ERROR_BAD_STATE;
    }
    if (input_length == 0) {
        return PSA_SUCCESS;
    }
    if (!input) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }
    return mbedtls_sha256_update(ctx, input, input_length) == 0
               ? PSA_SUCCESS
               : PSA_ERROR_HARDWARE_FAILURE;
}

psa_status_t psa_hash_finish(psa_hash_operation_t *operation,
                             uint8_t *hash,
                             size_t hash_size,
                             size_t *hash_length)
{
    if (!operation) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }
    mbedtls_sha256_context *ctx = get_ctx(operation);
    if (!ctx) {
        return PSA_ERROR_BAD_STATE;
    }
    if (!hash || !hash_length || hash_size < 32) {
        return PSA_ERROR_BUFFER_TOO_SMALL;
    }
    int rc = mbedtls_sha256_finish(ctx, hash);
    mbedtls_sha256_free(ctx);
    free(ctx);
    operation->MBEDTLS_PRIVATE(id) = 0;
    if (rc != 0) {
        return PSA_ERROR_HARDWARE_FAILURE;
    }
    *hash_length = 32;
    return PSA_SUCCESS;
}

psa_status_t psa_hash_abort(psa_hash_operation_t *operation)
{
    if (!operation) {
        return PSA_SUCCESS;
    }
    mbedtls_sha256_context *ctx = get_ctx(operation);
    if (ctx) {
        mbedtls_sha256_free(ctx);
        free(ctx);
        operation->MBEDTLS_PRIVATE(id) = 0;
    }
    return PSA_SUCCESS;
}
