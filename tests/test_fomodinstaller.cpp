#include "../src/core/fomod/fomodinstaller.h"
#include "test_utils.h"
#include <catch2/catch_test_macros.hpp>
#include <fstream>

using Selection = std::vector<std::vector<bool>>;

namespace
{
// Creates a fomod with one step containing one group.
fomod::FomodInstaller makeInstaller(const std::string& group_type,
                                    const std::vector<std::pair<std::string, std::string>>& plugins)
{
  const auto config_path = DATA_DIR / "staging" / "fomod" / "ModuleConfig.xml";
  sfs::create_directories(config_path.parent_path());
  std::ofstream file(config_path);
  file << R"(<config><moduleName>Test</moduleName><installSteps order="Explicit">)"
       << R"(<installStep name="Step"><optionalFileGroups order="Explicit">)"
       << R"(<group name="Group" type=")" << group_type << R"("><plugins order="Explicit">)";
  for(const auto& [name, type] : plugins)
    file << R"(<plugin name=")" << name << R"("><typeDescriptor><type name=")" << type
         << R"("/></typeDescriptor></plugin>)";
  file << "</plugins></group></optionalFileGroups></installStep></installSteps></config>";
  file.close();
  fomod::FomodInstaller installer;
  installer.init(config_path);
  installer.step();
  return installer;
}
}

TEST_CASE("Required files are detected", "[fomod]")
{
  fomod::FomodInstaller installer;
  installer.init(DATA_DIR / "source" / "fomod" / "fomod" / "simple.xml");
  REQUIRE(installer.hasNoSteps());
  auto files = installer.getInstallationFiles({});
  REQUIRE(files.size() == 2);
  REQUIRE(files[0].first == "example.plugin");
  std::vector<std::pair<std::filesystem::path, std::filesystem::path>> target = {
    { "example.plugin", "example.plugin" }, { "another_example.plugin", "another_example.plugin" }
  };
  REQUIRE_THAT(files, Catch::Matchers::Equals(target));
}

TEST_CASE("Steps are executed", "[fomod]")
{
  fomod::FomodInstaller installer;
  installer.init(DATA_DIR / "source" / "fomod" / "fomod" / "steps.xml");
  REQUIRE(!installer.hasNoSteps());
  auto step = installer.step();
  REQUIRE(step);
  REQUIRE(step->groups.size() == 1);
  REQUIRE(step->groups[0].plugins.size() == 2);
  REQUIRE(step->groups[0].plugins[0].name == "Option A");
  REQUIRE(step->groups[0].plugins[1].name == "Option B");
  REQUIRE(installer.hasNextStep({ { false, true } }));
  step = installer.step({ { false, true } });
  REQUIRE(step);
  REQUIRE(step->groups[0].name == "Select a texture:");
  REQUIRE(step->groups[0].type == fomod::PluginGroup::exactly_one);
  REQUIRE(step->groups[0].plugins[0].name == "Texture Blue");
  REQUIRE(!installer.hasNextStep({ { true, false } }));
  step = installer.step({ { false, true } });
  REQUIRE(!step);
  auto result = installer.getInstallationFiles();
  REQUIRE(result.size() == 2);
  std::vector<std::pair<std::filesystem::path, std::filesystem::path>> target = {
    { "option_b", "option_b" }, { "texture_red_b", "texture_red_b" }
  };
  REQUIRE_THAT(result, Catch::Matchers::Equals(target));
}

TEST_CASE("Installation matrix is parsed", "[fomod]")
{
  fomod::FomodInstaller installer;
  installer.init(DATA_DIR / "source" / "fomod" / "fomod" / "matrix.xml");
  installer.step();
  installer.step({ { false, true }, { false, true } });
  auto result = installer.getInstallationFiles();
  REQUIRE(result.size() == 2);
  std::vector<std::pair<std::filesystem::path, std::filesystem::path>> target = {
    { "option_b", "option_b" }, { "texture_red_b", "texture_red_b" }
  };
  REQUIRE_THAT(result, Catch::Matchers::UnorderedEquals(target));
}

TEST_CASE("Previous choices are restored", "[fomod]")
{
  const auto config_path = DATA_DIR / "source" / "fomod" / "fomod" / "steps.xml";
  fomod::FomodInstaller installer;
  installer.init(config_path);
  installer.step();
  installer.step({ { false, true } });
  const fomod::Choices choices(installer.getChoices({ { false, true } }).toJson());
  REQUIRE(choices.module_name == "Example Mod");
  REQUIRE(choices.steps.size() == 2);

  installer.init(config_path);
  REQUIRE(installer.getPreviousSelection(choices).empty());
  installer.step();
  REQUIRE(installer.getPreviousSelection({}).empty());
  REQUIRE(installer.getPreviousSelection(choices) == Selection{ { false, true } });

  SECTION("Same path")
  {
    installer.step({ { false, true } });
    REQUIRE(installer.getPreviousSelection(choices) == Selection{ { false, true } });
  }
  SECTION("Different step with the same name")
  {
    installer.step({ { true, false } });
    REQUIRE(installer.getPreviousSelection(choices).empty());
  }
  SECTION("Undone choices are not stored")
  {
    installer.step({ { false, true } });
    installer.stepBack();
    installer.step({ { true, false } });
    const auto new_choices = installer.getChoices({ { true, false } });
    REQUIRE(new_choices.steps.size() == 2);
    REQUIRE(new_choices.steps[0].groups[0].plugins[0] == std::pair<std::string, bool>("Option A", true));
    REQUIRE(new_choices.steps[1].occurrence == 0);
    REQUIRE(choices.steps[1].occurrence == 1);
  }
}

TEST_CASE("Previous choices are applied to updated fomods", "[fomod]")
{
  resetStagingDir();
  SECTION("Multiple choice")
  {
    const auto choices = makeInstaller("SelectAny",
                                       { { "kept", "Optional" },
                                         { "rejected", "Recommended" },
                                         { "removed", "Optional" },
                                         { "now required", "Optional" },
                                         { "now unusable", "Optional" } })
                           .getChoices({ { true, false, true, false, true } });
    REQUIRE(makeInstaller("SelectAny",
                          { { "new", "Optional" },
                            { "new recommended", "Recommended" },
                            { "now unusable", "NotUsable" },
                            { "now required", "Required" },
                            { "rejected", "Recommended" },
                            { "kept", "Optional" } })
              .getPreviousSelection(choices) == Selection{ { false, true, false, true, false, true } });
  }
  SECTION("Single choice")
  {
    const auto choices =
      makeInstaller("SelectExactlyOne", { { "a", "Recommended" }, { "b", "Optional" } })
        .getChoices({ { false, true } });
    REQUIRE(makeInstaller("SelectExactlyOne",
                          { { "b", "Optional" }, { "new", "Recommended" }, { "a", "Optional" } })
              .getPreviousSelection(choices) == Selection{ { true, false, false } });
    // The old choice is not possible anymore
    REQUIRE(makeInstaller("SelectExactlyOne", { { "a", "Optional" }, { "new", "Recommended" } })
              .getPreviousSelection(choices) == Selection{ { false, true } });
    REQUIRE(makeInstaller("SelectExactlyOne", { { "a", "Recommended" }, { "b", "NotUsable" } })
              .getPreviousSelection(choices) == Selection{ { true, false } });
    REQUIRE(makeInstaller("SelectExactlyOne", { { "a", "Required" }, { "b", "Optional" } })
              .getPreviousSelection(choices) == Selection{ { true, false } });
  }
  SECTION("None was selected")
  {
    const auto choices =
      makeInstaller("SelectAtMostOne", { { "a", "Recommended" }, { "b", "Optional" } })
        .getChoices({ { false, false } });
    REQUIRE(makeInstaller("SelectAtMostOne", { { "a", "Recommended" }, { "b", "Optional" } })
              .getPreviousSelection(choices) == Selection{ { false, false } });
  }
  SECTION("Plugins with the same name")
  {
    const auto choices = makeInstaller("SelectAny", { { "a", "Optional" }, { "a", "Optional" } })
                           .getChoices({ { false, true } });
    REQUIRE(makeInstaller("SelectAny", { { "a", "Optional" }, { "a", "Optional" } })
              .getPreviousSelection(choices) == Selection{ { false, true } });
  }
}
