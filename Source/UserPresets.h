#pragma once
// Drop-in user preset banks for GUSH.
//
// GUSH scans a Presets folder at startup and appends every .json preset it
// finds to the preset browser, after the factory bank. A "sound bank" is
// just a folder of these files — drop it in, restart the plugin, done.
//
// Folder (created automatically on first run):
//   Windows:  Documents\GUSH\Presets
//   macOS:    ~/Documents/GUSH/Presets
//   Linux:    ~/Documents/GUSH/Presets
// The GUSH_PRESET_DIR environment variable overrides the location
// (used by the headless test; handy for portable installs too).
//
// Preset file format (sparse — anything omitted keeps its default):
//   {
//     "name": "GLASS BELL",
//     "category": "PLUCK",
//     "params": { "a_table": "FM METAL", "a_morph": 8, "f_cut": 9000,
//                 "fx_reverb": 1, "rv_mix": 0.25 }
//   }
// Choice parameters (a_table, b_table, sub_wave, nz_type, f_type,
// l1_shape, l2_shape, v_mode, arp_pat) take their string names; every
// other parameter takes a number. Banks may nest in subfolders — the
// scan is recursive. A user preset whose name matches a factory preset
// (or an earlier user preset) is skipped, so a bank can never duplicate
// or shadow the built-in sounds.

#include <JuceHeader.h>
#include <array>
#include <cstdlib>
#include <vector>
#include "GeneratedParams.h"
#include "GeneratedPresets.h"

namespace gushuser
{

struct RuntimePreset
{
    juce::String name;
    juce::String category;
    std::array<float, gushgen::kNumParams> v {};
};

inline juce::File presetRoot()
{
    if (const char* env = std::getenv ("GUSH_PRESET_DIR"))
        if (*env != '\0')
            return juce::File (juce::String (env));

    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("GUSH")
                   .getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

template <size_t N>
static bool matchChoice (const juce::String& value,
                         const std::array<const char*, N>& opts,
                         float& out)
{
    for (size_t i = 0; i < N; ++i)
        if (value.equalsIgnoreCase (opts[i]))
        {
            out = (float) i;
            return true;
        }
    return false;
}

inline bool choiceValue (const juce::String& paramId, const juce::String& value, float& out)
{
    using namespace gushgen;
    if (paramId == "a_table")  return matchChoice (value, kOpts_a_table, out);
    if (paramId == "b_table")  return matchChoice (value, kOpts_b_table, out);
    if (paramId == "sub_wave") return matchChoice (value, kOpts_sub_wave, out);
    if (paramId == "nz_type")  return matchChoice (value, kOpts_nz_type, out);
    if (paramId == "f_type")   return matchChoice (value, kOpts_f_type, out);
    if (paramId == "l1_shape") return matchChoice (value, kOpts_l1_shape, out);
    if (paramId == "l2_shape") return matchChoice (value, kOpts_l2_shape, out);
    if (paramId == "v_mode")   return matchChoice (value, kOpts_v_mode, out);
    if (paramId == "arp_pat")  return matchChoice (value, kOpts_arp_pat, out);
    return false;
}

inline std::vector<RuntimePreset> loadUserPresets()
{
    std::vector<RuntimePreset> result;

    juce::Array<juce::File> files;
    presetRoot().findChildFiles (files, juce::File::findFiles, true, "*.json");
    std::sort (files.begin(), files.end(),
               [] (const juce::File& a, const juce::File& b)
               { return a.getFullPathName().compareIgnoreCase (b.getFullPathName()) < 0; });

    for (const auto& file : files)
    {
        auto rootVar = juce::JSON::parse (file.loadFileAsString());
        auto* obj = rootVar.getDynamicObject();
        if (obj == nullptr)
            continue;

        RuntimePreset preset;
        preset.v = gushgen::kDefaults;

        preset.name = obj->hasProperty ("name")
                          ? obj->getProperty ("name").toString()
                          : file.getFileNameWithoutExtension();
        if (preset.name.isEmpty())
            continue;

        preset.category = obj->hasProperty ("category")
                              ? obj->getProperty ("category").toString().toUpperCase()
                              : juce::String ("USER");

        if (auto* params = obj->getProperty ("params").getDynamicObject())
        {
            for (int i = 0; i < gushgen::kNumParams; ++i)
            {
                const juce::String id (gushgen::kParamIds[(size_t) i]);
                if (! params->hasProperty (id))
                    continue;
                const auto& val = params->getProperty (id);
                if (val.isString())
                {
                    float idx = 0.0f;
                    if (choiceValue (id, val.toString(), idx))
                        preset.v[(size_t) i] = idx;
                }
                else if (val.isDouble() || val.isInt() || val.isInt64() || val.isBool())
                {
                    preset.v[(size_t) i] = (float) (double) val;
                }
            }
        }

        result.push_back (std::move (preset));
    }

    return result;
}

} // namespace gushuser
