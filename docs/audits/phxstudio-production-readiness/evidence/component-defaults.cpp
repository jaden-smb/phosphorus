// Read-only diagnostic: exercise the existing prefab inspector model with two records.
#include "tools/phxstudio/components.h"
#include <cstdio>
int main() {
    phxtool::BinDoc d;
    std::string err;
    if (!phxtool::BinDoc::load(R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"},{"name":"components","type":"str64"}],"records":[{"type":"old_enemy","components":"Patrol"},{"type":"new_enemy","components":""}]})", d, &err)) return 1;
    phxstudio::CompSchema::Comp patrol;
    patrol.name = "Patrol";
    patrol.fields = {{"speed", "scalar", 30}, {"range", "i16", 32}};
    std::printf("before: old_enemy has Patrol, no authored speed/range; runtime keeps defaults 30/32\n");
    if (!phxstudio::set_record_component(d, 1, patrol, true)) return 2;
    for (size_t f = 2; f < d.fields.size(); ++f)
        std::printf("after: %s old_enemy=%s new_enemy=%s\n", d.fields[f].name.c_str(), d.cell_text(0, f).c_str(), d.cell_text(1, f).c_str());
    std::puts("Level::attach_components now finds these columns for both records and applies the zeroes to old_enemy.");
}
