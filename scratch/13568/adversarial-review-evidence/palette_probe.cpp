#include <catch2/catch.hpp>
#include "libslic3r/Model.hpp"
#include "slic3r/GUI/StudioClipboardPalette.hpp"

TEST_CASE("Undoing a paste retains a separately added palette slot", "[adversarial_palette]") {
    Slic3r::PresetBundle live;
    live.filament_presets = {live.filaments.default_preset().name};
    live.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour")->values = {"#111111"};
    Slic3r::PresetBundle staged(live);
    staged.insert_project_filament_slots(1, 1);
    staged.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour")->values.at(1) = "#222222";
    Slic3r::GUI::ClipboardPaletteChange paste(live, staged);
    Slic3r::DynamicPrintConfig cache;
    Slic3r::Model model;
    paste.apply(live, cache, true);
    live.set_num_filaments(3, "#333333");
    REQUIRE(live.filament_presets.size() == 3);
    REQUIRE(live.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour")->values.at(2) == "#333333");
    paste.replay(live, cache, model.plates_custom_gcodes, false);
    CHECK(live.filament_presets.size() == 2);
    const auto& colors = live.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour")->values;
    CHECK(std::find(colors.begin(), colors.end(), "#333333") != colors.end());
}
#include "slic3r/GUI/PartPlate.hpp"
TEST_CASE("An empty plate override still follows the project after clipboard palette growth", "[adversarial_plate]") {
    Slic3r::Model model;
    Slic3r::GUI::PartPlate plate(nullptr, Slic3r::Vec3d::Zero(), 256, 256, 256, nullptr, &model);
    Slic3r::DynamicPrintConfig project;
    project.set_key_value("filament_map", new Slic3r::ConfigOptionInts({2, 1}));
    plate.set_filament_maps({});
    bool inherited = false;
    REQUIRE(plate.get_real_filament_maps(project, &inherited).front() == 2);
    REQUIRE(inherited);
    plate.set_filament_count(2);
    CHECK(plate.get_real_filament_maps(project, &inherited).front() == 2);
    CHECK(inherited);
}
