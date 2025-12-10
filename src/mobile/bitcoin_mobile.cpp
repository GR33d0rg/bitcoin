#include "bitcoin_mobile.h"

#include <chainparams.h>
#include <common/args.h>
#include <common/system.h>
#include <init.h>
#include <interfaces/init.h>
#include <interfaces/node.h>
#include <kernel/context.h>
#include <node/context.h>
#include <node/warnings.h>
#include <rpc/server.h>
#include <rpc/request.h>
#include <rpc/util.h>
#include <univalue.h>
#include <util/strencodings.h>
#include <util/translation.h>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include <interfaces/chain.h>
#include <interfaces/echo.h>
#include <interfaces/mining.h>
#include <interfaces/wallet.h>
#include <util/check.h>

// Global node context
static std::unique_ptr<node::NodeContext> g_node_context;
static std::unique_ptr<interfaces::Init> g_init_interface;
static std::atomic<bool> g_is_initialized{false};

// Define G_TRANSLATION_FUN
const TranslateFn G_TRANSLATION_FUN{nullptr};

namespace init {
namespace {
const char* EXE_NAME = "bitcoin-mobile";

class MobileInit : public interfaces::Init
{
public:
    MobileInit(node::NodeContext& node) : m_node(node)
    {
        InitContext(m_node);
        m_node.init = this;
    }
    std::unique_ptr<interfaces::Node> makeNode() override { return interfaces::MakeNode(m_node); }
    std::unique_ptr<interfaces::Chain> makeChain() override { return interfaces::MakeChain(m_node); }
    std::unique_ptr<interfaces::Mining> makeMining() override { return interfaces::MakeMining(m_node); }
    std::unique_ptr<interfaces::WalletLoader> makeWalletLoader(interfaces::Chain& chain) override
    {
        return MakeWalletLoader(chain, *Assert(m_node.args));
    }
    std::unique_ptr<interfaces::Echo> makeEcho() override { return interfaces::MakeEcho(); }
    const char* exeName() override { return EXE_NAME; }
    node::NodeContext& m_node;
};
} // namespace
} // namespace init

namespace interfaces {
std::unique_ptr<Init> MakeNodeInit(node::NodeContext& node, int argc, char* argv[], int& exit_status)
{
    return std::make_unique<init::MobileInit>(node);
}
} // namespace interfaces

struct bitcoin_mobile_error {
    std::string message;
};

static bitcoin_mobile_error* create_error(const std::string& msg) {
    return new bitcoin_mobile_error{msg};
}

extern "C" {

int bitcoin_mobile_init(const char* datadir, const char* args_json, bitcoin_mobile_error** out_error) {
    if (g_is_initialized) {
        if (out_error) *out_error = create_error("Already initialized");
        return 0;
    }

    try {
        // Setup arguments
        ArgsManager& args = gArgs;
        args.ClearArgs();

        // Set data directory
        if (datadir) {
            printf("Setting datadir: %s\n", datadir);
            args.ForceSetArg("-datadir", datadir);
        } else {
            printf("No datadir provided\n");
        }

        // Parse JSON args if provided
        if (args_json && *args_json) {
            UniValue val;
            if (!val.read(args_json) || !val.isObject()) {
                if (out_error) *out_error = create_error("Invalid JSON args");
                return 0;
            }

            const std::vector<std::string>& keys = val.getKeys();
            for (const std::string& key : keys) {
                const UniValue& v = val[key];
                std::string arg = "-" + key;
                if (v.isBool()) {
                    if (v.get_bool()) args.ForceSetArg(arg, "");
                    else args.ForceSetArg(arg, "0");
                } else if (v.isStr()) {
                    args.ForceSetArg(arg, v.get_str());
                } else if (v.isNum()) {
                    args.ForceSetArg(arg, v.getValStr());
                }
            }
        }

        // Initialize node context
        g_node_context = std::make_unique<node::NodeContext>();
        // We need to set the args pointer in the node context
        g_node_context->args = &args;

        // Initialize interface
        int exit_status;
        g_init_interface = interfaces::MakeNodeInit(*g_node_context, 0, nullptr, exit_status);

        // Mirroring AppInit sequence from bitcoind.cpp

        // 1. SetupServerArgs
        SetupServerArgs(args);

        // 2. Read config files (sets m_config_path, must be done before GetConfigFilePath() is called)
        std::string error;
        if (!args.ReadConfigFiles(error, true)) {
            if (out_error) *out_error = create_error("Error reading configuration file: " + error);
            return 0;
        }

        // 3. Select chain params (must be done before any code accesses BaseParams() or Params())
        SelectParams(args.GetChainType());

        // 4. InitLogging
        InitLogging(args);

        // 5. InitParameterInteraction
        InitParameterInteraction(args);

        // 6. AppInitBasicSetup
        if (!AppInitBasicSetup(args, g_node_context->exit_status)) {
             if (out_error) *out_error = create_error("AppInitBasicSetup failed");
             return 0;
        }

        // 7. AppInitParameterInteraction
        if (!AppInitParameterInteraction(args)) {
             if (out_error) *out_error = create_error("AppInitParameterInteraction failed");
             return 0;
        }

        // 8. AppInitSanityChecks
        g_node_context->warnings = std::make_unique<node::Warnings>();
        g_node_context->kernel = std::make_unique<kernel::Context>();
        g_node_context->ecc_context = std::make_unique<ECC_Context>();
        if (!AppInitSanityChecks(*g_node_context->kernel)) {
             if (out_error) *out_error = create_error("AppInitSanityChecks failed");
             return 0;
        }

        // 9. AppInitLockDirectories
        if (!AppInitLockDirectories()) {
             if (out_error) *out_error = create_error("AppInitLockDirectories failed");
             return 0;
        }

        // 10. AppInitInterfaces
        if (!AppInitInterfaces(*g_node_context)) {
             if (out_error) *out_error = create_error("AppInitInterfaces failed");
             return 0;
        }

        // 11. AppInitMain
        if (!AppInitMain(*g_node_context)) {
             if (out_error) *out_error = create_error("AppInitMain failed");
             return 0;
        }

        g_is_initialized = true;
        return 1;

    } catch (const std::exception& e) {
        if (out_error) *out_error = create_error(e.what());
        return 0;
    } catch (...) {
        if (out_error) *out_error = create_error("Unknown error during initialization");
        return 0;
    }
}

int bitcoin_mobile_shutdown(void) {
    if (!g_is_initialized) return 1;

    try {
        // Trigger shutdown
        if (g_node_context) {
            Interrupt(*g_node_context);
            Shutdown(*g_node_context);
            g_node_context.reset();
        }
        g_init_interface.reset();
        g_is_initialized = false;
        return 1;
    } catch (...) {
        return 0;
    }
}

int bitcoin_mobile_call(const char* method, const char* params_json, char** out_result_json, bitcoin_mobile_error** out_error) {
    if (!g_is_initialized) {
        if (out_error) *out_error = create_error("Not initialized");
        return 0;
    }

    try {
        std::string method_name = method;
        UniValue params;
        if (params_json && *params_json) {
            if (!params.read(params_json)) {
                if (out_error) *out_error = create_error("Invalid JSON params");
                return 0;
            }
        } else {
            params.setArray();
        }

        JSONRPCRequest request;
        request.strMethod = method_name;
        request.params = params;
        request.mode = JSONRPCRequest::EXECUTE;
        request.context = g_node_context.get();

        UniValue result = tableRPC.execute(request);

        std::string result_str = result.write();
        *out_result_json = strdup(result_str.c_str());

        return 1;

    } catch (const UniValue& objError) {
        if (out_error) *out_error = create_error(objError.write());
        return 0;
    } catch (const std::exception& e) {
        if (out_error) *out_error = create_error(e.what());
        return 0;
    } catch (...) {
        if (out_error) *out_error = create_error("Unknown error during RPC call");
        return 0;
    }
}

const char* bitcoin_mobile_error_message(const bitcoin_mobile_error* error) {
    return error ? error->message.c_str() : "";
}

void bitcoin_mobile_error_free(bitcoin_mobile_error* error) {
    delete error;
}

void bitcoin_mobile_free_string(char* str) {
    free(str);
}

} // extern "C"
