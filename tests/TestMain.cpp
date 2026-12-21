#include <string_view>
#include <iostream>

void localisationTest();
void automationTest();
void adarTest();
void engineTest();
void statisticsTest();
void colourTest();
void physicalControlTest();

int main(int argc, char** argv) {
  const std::string_view suite = argc > 1 ? argv[1] : "";
  bool ran = false;
  if (suite.empty() || suite == "localisation") { localisationTest(); ran = true; }
  if (suite.empty() || suite == "automation") { automationTest(); ran = true; }
  if (suite.empty() || suite == "adar") { adarTest(); ran = true; }
  if (suite.empty() || suite == "engine") { engineTest(); ran = true; }
  if (suite.empty() || suite == "statistics") { statisticsTest(); ran = true; }
  if (suite.empty() || suite == "colour") { colourTest(); ran = true; }
  if (suite.empty() || suite == "physicalControl") { physicalControlTest(); ran = true; }
  if (!ran) std::cerr << "Unknown test suite " << suite << '\n';
  return ran ? 0 : 1;
}
