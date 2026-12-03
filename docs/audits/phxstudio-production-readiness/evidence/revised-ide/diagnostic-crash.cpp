#include <cstdlib>
// Audit-only project crash: the schema dump must still be allowed to complete.
namespace {
struct CrashProbe {
    CrashProbe() {
        if (std::getenv("PHX_RELAY_CRASH") && !std::getenv("PHX_DUMP_COMPONENTS"))
            std::abort();
    }
} crash_probe;
}
