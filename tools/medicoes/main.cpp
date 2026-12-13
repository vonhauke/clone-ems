// Writes the factory-target table (docs/medicoes.md) from the engine's measurements.
// Usage: monza_medicoes [output.md]   (stdout if no file)
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "measure.h"
#include "monza/version.h"

int main(int argc, char** argv) {
  const auto rows = monza::measure::factoryTable();
  std::ostringstream o;
  o << "# Medições — alvos de fábrica × plugin\n\n";
  o << "Gerado por `tools/medicoes` (motor " << monza::engineVersion()
    << "). Não editar à mão: o CI regenera este arquivo.\n\n";
  o << "| Bloco | Medição | Alvo | Fonte do alvo | Medido | Passou |\n|---|---|---|---|---|---|\n";
  int fails = 0;
  for (const auto& r : rows) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3g %s", r.value, r.unit.c_str());
    o << "| " << r.block << " | " << r.item << " | " << r.target << " | " << r.source << " | " << buf
      << " | " << (r.pass() ? "sim" : "**não**") << " |\n";
    if (!r.pass()) ++fails;
  }
  o << "\n" << rows.size() - fails << " de " << rows.size() << " dentro do alvo.\n";
  if (argc > 1) {
    std::ofstream f(argv[1], std::ios::binary);
    f << o.str();
  }
  std::cout << o.str();
  return 0;
}
