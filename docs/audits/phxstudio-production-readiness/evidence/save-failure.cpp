// Diagnostic only: simulate storage exhaustion through a process-local file-size limit.
// No actual disk is filled. The output is confined to a new audit file under /tmp.
#include "tools/phxstudio/textdoc.h"
#include <sys/resource.h>
#include <sys/stat.h>
#include <csignal>
#include <cstdio>
int main() {
    std::signal(SIGXFSZ, SIG_IGN);
    rlimit previous{};
    if (getrlimit(RLIMIT_FSIZE, &previous)) return 2;
    rlimit limit{32, previous.rlim_max};
    if (setrlimit(RLIMIT_FSIZE, &limit)) return 2;
    phxstudio::TextDoc doc;
    doc.set_text(std::string(256, 'x'));
    doc.dirty = true;
    std::string err;
    bool ok = doc.save_file("/tmp/phx-audit-save-failure.txt", &err);
    struct stat st{};
    stat("/tmp/phx-audit-save-failure.txt", &st);
    if (setrlimit(RLIMIT_FSIZE, &previous)) return 3;
    std::printf("expected bytes=256; persisted bytes=%lld; save_file returned=%s; dirty=%s; error='%s'\n",
                static_cast<long long>(st.st_size), ok ? "true" : "false", doc.dirty ? "true" : "false", err.c_str());
}
