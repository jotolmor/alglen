#include "mini.h"

int main() {
    int total = 0, malas = 0;
    for (auto& c : mini::casos()) {
        int antes = mini::fallos();
        c.fn();
        ++total;
        bool ok = (mini::fallos() == antes);
        if (!ok) ++malas;
        std::printf("[%s] %s\n", ok ? " OK " : "FAIL", c.nombre);
    }
    std::printf("\n%d pruebas, %d fallidas\n", total, malas);
    return malas ? 1 : 0;
}
