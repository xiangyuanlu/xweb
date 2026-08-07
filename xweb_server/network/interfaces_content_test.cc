#include "interfaces_content.h"

#include <iostream>
#include <string>

namespace {

bool ExpectEqual(const std::string &name, const std::string &actual,
                 const std::string &expected) {
  if (actual == expected) {
    return true;
  }

  std::cerr << name << " failed\nexpected:\n"
            << expected << "\nactual:\n"
            << actual << std::endl;
  return false;
}

}  // namespace

int main() {
  bool passed = true;

  passed &= ExpectEqual(
      "removes normal directive",
      StripAllowHotplugDirectives(
          "auto eth0\nallow-hotplug eth0\niface eth0 inet static\n"),
      "auto eth0\niface eth0 inet static\n");

  passed &= ExpectEqual(
      "removes malformed directive",
      StripAllowHotplugDirectives(
          "auto eth0\nallow-hotplug\niface eth0 inet static\n"),
      "auto eth0\niface eth0 inet static\n");

  passed &= ExpectEqual(
      "removes indented and concatenated directive",
      StripAllowHotplugDirectives(
          "auto eth0\n  allow-hotplugeth0\niface eth0 inet static\n"),
      "auto eth0\niface eth0 inet static\n");

  passed &= ExpectEqual(
      "preserves comments and unrelated lines",
      StripAllowHotplugDirectives(
          "# allow-hotplug is disabled\nauto eth0\niface eth0 inet static\n"),
      "# allow-hotplug is disabled\nauto eth0\niface eth0 inet static\n");

  return passed ? 0 : 1;
}
