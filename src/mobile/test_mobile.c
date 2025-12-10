#include "bitcoin_mobile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    printf("Initializing Bitcoin Mobile Node...\n");

    bitcoin_mobile_error* error = NULL;
    // Use default datadir (pass NULL to let Bitcoin Core use its default)
    const char* datadir = NULL;
    const char* args = "{\"regtest\": true, \"printtoconsole\": true}";

    if (!bitcoin_mobile_init(datadir, args, &error)) {
        printf("Initialization failed: %s\n", bitcoin_mobile_error_message(error));
        bitcoin_mobile_error_free(error);
        return 1;
    }

    printf("Node initialized.\n");

    // Call getblockchaininfo
    printf("Calling getblockchaininfo...\n");
    char* result = NULL;
    if (!bitcoin_mobile_call("getblockchaininfo", "[]", &result, &error)) {
        printf("RPC call failed: %s\n", bitcoin_mobile_error_message(error));
        bitcoin_mobile_error_free(error);
        bitcoin_mobile_shutdown();
        return 1;
    }

    printf("Result: %s\n", result);
    bitcoin_mobile_free_string(result);

    // Shutdown
    printf("Shutting down...\n");
    if (!bitcoin_mobile_shutdown()) {
        printf("Shutdown failed.\n");
        return 1;
    }

    printf("Done.\n");
    return 0;
}
