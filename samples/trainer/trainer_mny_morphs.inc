#pragma once
namespace mny_data {
struct Morph { const char* region; const char* name; unsigned hash; float mn, mx; };
inline const Morph kMorphs[] = {
    {"Bust / Chest", "Breasts Size", 0x70b0d600u, -1.0f, 1.5f},
    {"Bust / Chest", "Cleavage", 0x046fc973u, -1.0f, 1.5f},
    {"Glutes / Buttocks", "Buttocks Size", 0x6771d74bu, -1.0f, 1.5f},
    {"Glutes / Buttocks", "Buttocks Weight", 0x7d605fdcu, -1.0f, 1.5f},
    {"Glutes / Buttocks", "Buttocks Muscle", 0x1342f586u, -0.5f, 1.5f},
    {"Hips & Waist", "Hips Width", 0x15d0a4a8u, -1.0f, 1.5f},
    {"Hips & Waist", "Hips Muscle", 0x2bae83f2u, -0.5f, 1.5f},
    {"Hips & Waist", "Waist / Love Handles", 0xde96eab6u, -1.0f, 1.5f},
    {"Hips & Waist", "Waist / Obliques", 0x020fbae0u, -0.5f, 1.5f},
    {"Belly & Torso", "Belly / Stomach Size", 0x3ce443f0u, -1.0f, 1.5f},
    {"Belly & Torso", "Abs / Core Muscle", 0x9e38a73eu, -0.5f, 1.5f},
    {"Bust / Chest", "Chest Weight", 0x4c36e931u, -1.0f, 1.5f},
    {"Bust / Chest", "Chest / Pecs Muscle", 0xacc9e540u, -0.5f, 1.5f},
    {"Back & Shoulders", "Back Weight", 0x8d9f6acfu, -1.0f, 1.5f},
    {"Back & Shoulders", "Back / Lats Muscle", 0x9ce13ca4u, -0.5f, 1.5f},
    {"Back & Shoulders", "Shoulders Width", 0x4fa37eeau, -1.0f, 1.5f},
    {"Back & Shoulders", "Shoulders / Delts", 0xf4992b1fu, -0.5f, 1.5f},
    {"Neck", "Neck Thickness", 0x9cedfc34u, -1.0f, 1.5f},
    {"Neck", "Neck / Traps Muscle", 0xaf123d68u, -0.5f, 1.5f},
    {"Arms", "Upper Arms Weight", 0x488aafc9u, -1.0f, 1.5f},
    {"Arms", "Upper Arms / Biceps", 0x7f76781du, -0.5f, 1.5f},
    {"Arms", "Forearms Weight", 0xd58ef471u, -1.0f, 1.5f},
    {"Arms", "Forearms Muscle", 0x10e5dba7u, -0.5f, 1.5f},
    {"Legs", "Thighs Weight", 0x8ab16cdeu, -1.0f, 1.5f},
    {"Legs", "Thighs / Quads Muscle", 0x5e046bf7u, -0.5f, 1.5f},
    {"Legs", "Calves Weight", 0x04c1466fu, -1.0f, 1.5f},
    {"Legs", "Calves Muscle", 0x38e83680u, -0.5f, 1.5f},
};
}
