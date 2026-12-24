#include "../src/core/nexus/api.h"
#include <catch2/catch_test_macros.hpp>
#include <string>


TEST_CASE("Nxm URLs are parsed", "[nexus]")
{
  const std::string base_url =
    "nxm://skyrimspecialedition/mods/123/files/456?key=aB3-_x&expires=1700000000&user_id=789";
  for(const std::string suffix : { "", "&placement=requirements", "&a=1&key=other&user_id=1" })
  {
    const std::string url = base_url + suffix;
    CAPTURE(url);
    const auto match = nexus::Api::nxmUrlIsValid(url);
    REQUIRE(match);
    REQUIRE((*match)[1] == "skyrimspecialedition");
    REQUIRE((*match)[2] == "123");
    REQUIRE((*match)[3] == "456");
    REQUIRE((*match)[4] == "aB3-_x");
    REQUIRE((*match)[5] == "1700000000");
    REQUIRE((*match)[6] == "789");
    REQUIRE(nexus::Api::getNexusPageUrl(url) ==
            "https://www.nexusmods.com/skyrimspecialedition/mods/123");
  }
}

TEST_CASE("Invalid nxm URLs are rejected", "[nexus]")
{
  for(const std::string url :
      { "",
        "Started",
        "https://www.nexusmods.com/skyrimspecialedition/mods/123",
        "nxm://skyrimspecialedition/mods/123/files/456",
        "nxm://skyrimspecialedition/mods/123/files/456?key=a&expires=1700000000",
        "nxm://skyrimspecialedition/mods/123/files/456?key=a&expires=1700000000&user_id=78x" })
  {
    CAPTURE(url);
    REQUIRE_FALSE(nexus::Api::nxmUrlIsValid(url));
  }
}
