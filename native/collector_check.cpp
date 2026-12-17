// Exercise the disk reader on both owned builds without starting a capture.
#include "code_range_collector.hpp"
#include <iostream>
#include <stdexcept>

static void check_ranges(const OwnedCollector &file) {
  const auto &ranges = file.ranges();
#ifdef SURGE_EXTRA_RANGE
  require(ranges.size() == 3, "Expected three declared ranges");
  require(ranges[2].name == "LabCodeTertiary" && ranges[2].expected.size() == 9,
          "Unexpected tertiary range");
#else
  require(ranges.size() == 2, "Expected only the two declared ranges");
#endif
  require(ranges[0].name == "LabCodeProbe" && ranges[0].expected.size() == 9,
          "Unexpected probe range");
  require(ranges[1].name == "LabCodeSecondary" && ranges[1].expected.size() == 6,
          "Unexpected secondary range");
  // Building the manifest also checks that measured and excluded spans add up.
  require(!file.integrity_manifest().empty(), "Missing integrity manifest");
}

int main() {
  try {
    const OwnedCollector first(L"v1"), second(L"v2");
    check_ranges(first);
    check_ranges(second);
    require(first.ranges()[0].expected != second.ranges()[0].expected,
            "The two probe implementations should differ");
    require(first.ranges()[1].expected == second.ranges()[1].expected,
            "The secondary code should be identical");
    require(!GetModuleHandleW(L"lab_module.dll") && !GetModuleHandleW(L"lab_module_v2.dll"),
            "Unexpected lab DLL in the process");
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
