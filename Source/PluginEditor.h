#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GushLookAndFeel.h"

class GushAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GushAudioProcessorEditor (GushAudioProcessor& processor);
    ~GushAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Combo
    {
        std::unique_ptr<juce::ComboBox> box;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };
    struct Tog
    {
        std::unique_ptr<juce::ToggleButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };

    Knob& addKnob (const juce::String& paramId, const juce::String& label);
    Combo& addCombo (const juce::String& paramId, const juce::String& label);
    Tog& addToggle (const juce::String& paramId);
    juce::Label& addLabel (const juce::String& text, juce::Colour colour, float size = 12.0f, bool bold = false);

    void layoutKnobs (juce::Rectangle<int> area, const std::vector<Knob*>& knobs, int cols, int sliderSize = 40);
    void layoutKnobRow (juce::Rectangle<int> area, const std::vector<Knob*>& knobs, int sliderSize = 36);

    GushAudioProcessor& proc;
    GushLookAndFeel lookAndFeel;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Combo>> combos;
    std::vector<std::unique_ptr<Tog>> toggles;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::GroupComponent>> groups;
    juce::GroupComponent& addGroup (const juce::String& name);

    // section control lists (creation order)
    std::vector<Knob*> knobsA, knobsB, knobsSub, knobsFilt;
    std::vector<Knob*> envAmp, envFilt, envMod;
    std::vector<Knob*> lfo1Knobs, lfo2Knobs, voiceKnobs;
    Combo *comboATable = nullptr, *comboBTable = nullptr, *comboSubWave = nullptr, *comboNzType = nullptr,
          *comboFType = nullptr, *comboL1Shape = nullptr, *comboL2Shape = nullptr,
          *comboVMode = nullptr, *comboArpPat = nullptr;
    Tog *togAOn = nullptr, *togBOn = nullptr, *togSubOn = nullptr, *togNzOn = nullptr, *togArpOn = nullptr;

    struct FxModuleUi
    {
        juce::String name;
        Tog* tog = nullptr;
        std::vector<Knob*> knobs;
        juce::Label* nameLabel = nullptr;
    };
    std::vector<FxModuleUi> fxModules;
    Knob* masterKnob = nullptr;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "◀" }, nextButton { "▶" };
    std::vector<std::unique_ptr<juce::TextButton>> catButtons;
    int lastProgramShown = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GushAudioProcessorEditor)
};
