// tests/iso/test.cpp IMAGE [command]: opens the image as the launcher does, prints its folder and runs the command with that folder in $ISO; then closes it and checks that nothing is left.
#include "../../runtime/src/iso.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
void kz_log(const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); fflush(stdout); }
int main(int argc, char** argv) {
    static const char* const names[] = { "game", "encrypted", "incomplete", "other" }; const IsoLook l = iso_look(argv[1]); printf("look: %s, PARAM.SFO %zu bytes\n", names[(int)l.state], l.sfo.size());
    std::string why; const auto at = iso_open(argv[1], why); if (at.empty()) { printf("not opened: %s\n", why.c_str()); return 1; } printf("opened: %s\n", at.c_str()); fflush(stdout);
    if (argc > 3 && std::string(argv[2]) == "--crash") { setenv("ISO", at.c_str(), 1); if (system(argv[3])) {} abort(); }
    setenv("ISO", at.c_str(), 1); const int r = argc > 2 ? system(argv[2]) : 0; if (iso_open(argv[1], why) != at) { puts("opening it again gave another folder"); return 2; }
    iso_close(); std::error_code ec; const bool left = std::filesystem::exists(at, ec); printf("closed, folder %s, command %d\n", left ? "STILL THERE" : "gone", r); return left || r ? 3 : 0;
}
