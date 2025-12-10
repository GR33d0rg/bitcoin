#ifndef BITCOIN_MOBILE_BITCOIN_MOBILE_H
#define BITCOIN_MOBILE_BITCOIN_MOBILE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

/**
 * Opaque error structure.
 */
typedef struct bitcoin_mobile_error bitcoin_mobile_error;

/**
 * Initialize the Bitcoin node.
 *
 * @param datadir Path to the data directory.
 * @param args_json JSON string containing configuration arguments (e.g. {"testnet": true, "prune": 550}).
 *                  Can be NULL.
 * @param out_error Pointer to a pointer that will be set to an error object if initialization fails.
 *                  The caller must free this error object using bitcoin_mobile_error_free.
 * @return 1 on success, 0 on failure.
 */
int bitcoin_mobile_init(const char* datadir, const char* args_json, bitcoin_mobile_error** out_error);

/**
 * Shut down the Bitcoin node.
 *
 * Blocks until shutdown is complete.
 *
 * @return 1 on success, 0 on failure.
 */
int bitcoin_mobile_shutdown(void);

/**
 * Execute a JSON-RPC method.
 *
 * @param method The name of the RPC method (e.g. "getblockchaininfo").
 * @param params_json JSON string containing the parameters for the method (e.g. "[]" or "[10]").
 *                    Can be NULL or empty string for no parameters.
 * @param out_result_json Pointer to a char pointer that will be set to the JSON result string.
 *                        The caller must free this string using bitcoin_mobile_free_string.
 * @param out_error Pointer to a pointer that will be set to an error object if the call fails.
 *                  The caller must free this error object using bitcoin_mobile_error_free.
 * @return 1 on success, 0 on failure.
 */
int bitcoin_mobile_call(const char* method, const char* params_json, char** out_result_json, bitcoin_mobile_error** out_error);

/**
 * Get the error message from an error object.
 *
 * @param error The error object.
 * @return The error message string. The string is owned by the error object and should not be freed.
 */
const char* bitcoin_mobile_error_message(const bitcoin_mobile_error* error);

/**
 * Free an error object.
 *
 * @param error The error object to free.
 */
void bitcoin_mobile_error_free(bitcoin_mobile_error* error);

/**
 * Free a string returned by the API.
 *
 * @param str The string to free.
 */
void bitcoin_mobile_free_string(char* str);

#ifdef __cplusplus
}
#endif

#endif // BITCOIN_MOBILE_BITCOIN_MOBILE_H
