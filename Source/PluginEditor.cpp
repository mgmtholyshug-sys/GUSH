#include "PluginEditor.h"
#include "GeneratedPresets.h"

namespace
{
    constexpr int kW = 960, kH = 648;
}

GushAudioProcessorEditor::GushAudioProcessorEditor (GushAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lookAndFeel);
    auto& apvts = proc.apvts;

    // ---------- OSC A ----------
    addGroup ("OSC_A.WAV");
    comboATable = &addCombo ("a_table", "TABLE");
    togAOn = &addToggle ("a_on");
    knobsA = { &addKnob ("a_morph", "MORPH"), &addKnob ("a_oct", "OCT"), &addKnob ("a_semi", "SEMI"),
               &addKnob ("a_fine", "FINE"), &addKnob ("a_unison", "UNISON"), &addKnob ("a_udet", "U-DET"),
               &addKnob ("a_ublend", "U-BLEND"), &addKnob ("a_level", "LEVEL"), &addKnob ("a_pan", "PAN") };
    // ---------- OSC B ----------
    addGroup ("OSC_B.WAV");
    comboBTable = &addCombo ("b_table", "TABLE");
    togBOn = &addToggle ("b_on");
    knobsB = { &addKnob ("b_morph", "MORPH"), &addKnob ("b_oct", "OCT"), &addKnob ("b_semi", "SEMI"),
               &addKnob ("b_fine", "FINE"), &addKnob ("b_unison", "UNISON"), &addKnob ("b_udet", "U-DET"),
               &addKnob ("b_ublend", "U-BLEND"), &addKnob ("b_level", "LEVEL"), &addKnob ("b_pan", "PAN") };
    // ---------- SUB + NOISE ----------
    addGroup ("SUB+NOISE");
    togSubOn = &addToggle ("sub_on");
    comboSubWave = &addCombo ("sub_wave", "SUB WAVE");
    togNzOn = &addToggle ("nz_on");
    comboNzType = &addCombo ("nz_type", "NZ TYPE");
    knobsSub = { &addKnob ("sub_oct", "SUB OCT"), &addKnob ("sub_level", "SUB LVL"), &addKnob ("nz_level", "NZ LVL") };
    // ---------- FILTER ----------
    addGroup ("FILTER.SYS");
    comboFType = &addCombo ("f_type", "TYPE");
    knobsFilt = { &addKnob ("f_cut", "CUTOFF"), &addKnob ("f_res", "RESO"), &addKnob ("f_drive", "DRIVE"),
                  &addKnob ("f_env", "ENV AMT"), &addKnob ("f_key", "KEYTRK") };
    // ---------- ENVELOPES ----------
    addGroup ("ENVELOPES");
    envAmp  = { &addKnob ("e_a", "ATK"), &addKnob ("e_d", "DEC"), &addKnob ("e_s", "SUS"), &addKnob ("e_r", "REL") };
    envFilt = { &addKnob ("fe_a", "ATK"), &addKnob ("fe_d", "DEC"), &addKnob ("fe_s", "SUS"), &addKnob ("fe_r", "REL") };
    envMod  = { &addKnob ("me_a", "ATK"), &addKnob ("me_d", "DEC"), &addKnob ("me_s", "SUS"), &addKnob ("me_r", "REL"),
                &addKnob ("mod_pitch", "→PITCH") };
    addLabel ("AMP", gushcolours::cyan); addLabel ("FILT", gushcolours::cyan); addLabel ("MOD", gushcolours::cyan);
    // ---------- LFO ----------
    addGroup ("LFO_1+2");
    comboL1Shape = &addCombo ("l1_shape", "SHAPE");
    lfo1Knobs = { &addKnob ("l1_rate", "RATE"), &addKnob ("l1_cut", "→CUT"), &addKnob ("l1_pitch", "→PITCH"), &addKnob ("l1_pan", "→PAN") };
    comboL2Shape = &addCombo ("l2_shape", "SHAPE");
    lfo2Knobs = { &addKnob ("l2_rate", "RATE"), &addKnob ("l2_cut", "→CUT"), &addKnob ("l2_pitch", "→PITCH"), &addKnob ("l2_pan", "→PAN") };
    addLabel ("LFO 1", gushcolours::cyan); addLabel ("LFO 2", gushcolours::cyan);
    // ---------- VOICE / ARP ----------
    addGroup ("VOICE / ARP");
    comboVMode = &addCombo ("v_mode", "MODE");
    togArpOn = &addToggle ("arp_on");
    comboArpPat = &addCombo ("arp_pat", "PATTERN");
    voiceKnobs = { &addKnob ("v_glide", "GLIDE"), &addKnob ("v_tune", "TUNE"),
                   &addKnob ("arp_rate", "ARP RATE"), &addKnob ("arp_oct", "ARP OCT") };
    // ---------- FX RACK ----------
    addGroup ("FX_RACK.DLL — DISTORTION ▸ CRUSH ▸ CHORUS ▸ DELAY ▸ REVERB ▸ SQUASH");
    auto addFx = [this] (const juce::String& name, const juce::String& togId,
                         std::vector<std::pair<juce::String, juce::String>> ks)
    {
        FxModuleUi m;
        m.name = name;
        m.nameLabel = &addLabel (name, gushcolours::ink, 13.0f, true);
        m.tog = &addToggle (togId);
        for (auto& kv : ks) m.knobs.push_back (&addKnob (kv.first, kv.second));
        fxModules.push_back (std::move (m));
    };
    addFx ("DISTORTION", "fx_dist",   { { "d_drive", "DRIVE" }, { "d_mix", "MIX" } });
    addFx ("CRUSH", "fx_crush",       { { "c_amt", "BITS" }, { "c_tone", "TONE" } });
    addFx ("CHORUS", "fx_chorus",     { { "ch_rate", "RATE" }, { "ch_mix", "MIX" } });
    addFx ("DELAY", "fx_delay",       { { "dl_time", "TIME" }, { "dl_fb", "FDBK" }, { "dl_mix", "MIX" } });
    addFx ("REVERB", "fx_reverb",     { { "rv_size", "SIZE" }, { "rv_mix", "MIX" } });
    addFx ("SQUASH", "fx_squash",     { { "sq_amt", "AMOUNT" } });

    masterKnob = &addKnob ("m_vol", "MASTER");

    // ---------- preset browser ----------
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    lastProgramShown = proc.getCurrentProgram();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) { proc.setCurrentProgram (id - 1); lastProgramShown = id - 1; }
    };
    addAndMakeVisible (presetBox);
    prevButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + proc.getNumPrograms() - 1) % proc.getNumPrograms()); };
    nextButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    for (auto* catName : gushgen::kCategories)
    {
        auto btn = std::make_unique<juce::TextButton> (juce::String (catName));
        int firstIdx = -1;
        for (int i = 0; i < (int) gushgen::kPresets.size(); ++i)
            if (juce::String (gushgen::kPresets[(size_t) i].category) == juce::String (catName)) { firstIdx = i; break; }
        btn->onClick = [this, firstIdx] { if (firstIdx >= 0) proc.setCurrentProgram (firstIdx); };
        addAndMakeVisible (*btn);
        catButtons.push_back (std::move (btn));
    }

    juce::ignoreUnused (apvts);
    setSize (kW, kH);
    startTimerHz (4);
}

GushAudioProcessorEditor::~GushAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void GushAudioProcessorEditor::timerCallback()
{
    const int cp = proc.getCurrentProgram();
    if (cp != lastProgramShown)
    {
        lastProgramShown = cp;
        presetBox.setSelectedId (cp + 1, juce::dontSendNotification);
    }
}

// ---------- control factories ----------
GushAudioProcessorEditor::Knob& GushAudioProcessorEditor::addKnob (const juce::String& paramId, const juce::String& label)
{
    auto k = std::make_unique<Knob>();
    k->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
    k->label = std::make_unique<juce::Label> (paramId + "_lab", label);
    k->label->setJustificationType (juce::Justification::centred);
    k->label->setColour (juce::Label::textColourId, gushcolours::dim);
    addAndMakeVisible (*k->slider);
    addAndMakeVisible (*k->label);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, *k->slider);
    auto& ref = *k;
    knobs.push_back (std::move (k));
    return ref;
}

GushAudioProcessorEditor::Combo& GushAudioProcessorEditor::addCombo (const juce::String& paramId, const juce::String& label)
{
    auto c = std::make_unique<Combo>();
    c->box = std::make_unique<juce::ComboBox>();
    if (auto* param = proc.apvts.getParameter (paramId))
        c->box->addItemList (param->getAllValueStrings(), 1);
    c->label = std::make_unique<juce::Label> (paramId + "_lab", label);
    c->label->setJustificationType (juce::Justification::centred);
    c->label->setColour (juce::Label::textColourId, gushcolours::dim);
    addAndMakeVisible (*c->box);
    addAndMakeVisible (*c->label);
    c->att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramId, *c->box);
    auto& ref = *c;
    combos.push_back (std::move (c));
    return ref;
}

GushAudioProcessorEditor::Tog& GushAudioProcessorEditor::addToggle (const juce::String& paramId)
{
    auto t = std::make_unique<Tog>();
    t->button = std::make_unique<juce::ToggleButton>();
    addAndMakeVisible (*t->button);
    t->att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, *t->button);
    auto& ref = *t;
    toggles.push_back (std::move (t));
    return ref;
}

juce::Label& GushAudioProcessorEditor::addLabel (const juce::String& text, juce::Colour colour, float size, bool bold)
{
    auto l = std::make_unique<juce::Label> ("", text);
    l->setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    l->setColour (juce::Label::textColourId, colour);
    addAndMakeVisible (*l);
    auto& ref = *l;
    labels.push_back (std::move (l));
    return ref;
}

juce::GroupComponent& GushAudioProcessorEditor::addGroup (const juce::String& name)
{
    auto g = std::make_unique<juce::GroupComponent> (name, name);
    addAndMakeVisible (*g);
    auto& ref = *g;
    groups.push_back (std::move (g));
    return ref;
}

// ---------- layout helpers ----------
void GushAudioProcessorEditor::layoutKnobs (juce::Rectangle<int> area, const std::vector<Knob*>& ks, int cols, int sliderSize)
{
    if (ks.empty() || cols <= 0) return;
    const int rows = ((int) ks.size() + cols - 1) / cols;
    const int cellW = area.getWidth() / cols;
    const int cellH = area.getHeight() / rows;
    for (size_t i = 0; i < ks.size(); ++i)
    {
        const int cx = area.getX() + (int) (i % (size_t) cols) * cellW;
        const int cy = area.getY() + (int) (i / (size_t) cols) * cellH;
        ks[i]->slider->setBounds (cx + (cellW - sliderSize) / 2, cy, sliderSize, sliderSize);
        ks[i]->label->setBounds (cx, cy + sliderSize, cellW, 14);
    }
}

void GushAudioProcessorEditor::layoutKnobRow (juce::Rectangle<int> area, const std::vector<Knob*>& ks, int sliderSize)
{
    layoutKnobs (area, ks, (int) ks.size(), sliderSize);
}

// ---------- paint / layout ----------
void GushAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (gushcolours::bg);
    // header band
    g.setColour (gushcolours::panel);
    g.fillRect (0, 0, kW, 86);
    g.setColour (gushcolours::line);
    g.drawLine (0.0f, 86.0f, (float) kW, 86.0f, 1.0f);
    // chrome GUSH wordmark
    {
        juce::ColourGradient grad (juce::Colour (0xfffdfdff), 0.0f, 4.0f, juce::Colour (0xff7d94b8), 0.0f, 58.0f, false);
        grad.addColour (0.28, juce::Colour (0xffc9d4e6));
        grad.addColour (0.47, juce::Colour (0xff5f7ea6));
        grad.addColour (0.52, juce::Colour (0xffeaf6ff));
        grad.addColour (0.60, juce::Colour (0xff8fb8d8));
        grad.addColour (0.78, juce::Colour (0xfff4fbff));
        g.setGradientFill (grad);
        g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 52.0f, juce::Font::bold));
        g.drawText ("GUSH", 14, 2, 190, 56, juce::Justification::centredLeft);
    }
    g.setColour (gushcolours::acid);
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 13.5f, juce::Font::plain));
    g.drawText ("HYPERPOP WAVETABLE WEAPON", 16, 60, 280, 16, juce::Justification::centredLeft);
    // footer
    g.setColour (gushcolours::dim);
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    g.drawText ("GUSH v0.1 — FREE IN THE DISCORD #vst-chat ★ SHUGBEATS.COM ★ EST. 3AM",
                0, kH - 20, kW, 16, juce::Justification::centred);
    // subtle scanlines
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    for (int y = 0; y < kH; y += 3) g.fillRect (0, y, kW, 1);
}

void GushAudioProcessorEditor::resized()
{
    // header: preset browser + master
    prevButton.setBounds (288, 12, 32, 30);
    presetBox.setBounds (326, 12, 386, 30);
    nextButton.setBounds (718, 12, 32, 30);
    {
        int x = 326;
        for (auto& b : catButtons) { b->setBounds (x, 50, 58, 22); x += 62; }
    }
    masterKnob->slider->setBounds (880, 4, 54, 54);
    masterKnob->label->setBounds (868, 60, 78, 14);

    // groups in creation order: 0 OSC A, 1 OSC B, 2 SUB, 3 FILTER, 4 ENV, 5 LFO, 6 VOICE, 7 FX
    auto setGroup = [this] (int idx, juce::Rectangle<int> r) { groups[(size_t) idx]->setBounds (r); };
    setGroup (0, { 6, 94, 232, 212 });
    setGroup (1, { 244, 94, 232, 212 });
    setGroup (2, { 482, 94, 232, 212 });
    setGroup (3, { 720, 94, 234, 212 });
    setGroup (4, { 6, 314, 380, 168 });
    setGroup (5, { 392, 314, 300, 168 });
    setGroup (6, { 698, 314, 256, 168 });
    setGroup (7, { 6, 490, 948, 128 });

    auto comboWithLabel = [] (Combo* c, juce::Rectangle<int> r)
    {
        c->box->setBounds (r);
        c->label->setBounds (r.getX(), r.getBottom(), r.getWidth(), 13);
    };

    // OSC A / B
    comboWithLabel (comboATable, { 16, 118, 148, 22 });
    togAOn->button->setBounds (172, 118, 40, 22);
    layoutKnobs ({ 10, 152, 224, 148 }, knobsA, 3, 38);
    comboWithLabel (comboBTable, { 254, 118, 148, 22 });
    togBOn->button->setBounds (410, 118, 40, 22);
    layoutKnobs ({ 248, 152, 224, 148 }, knobsB, 3, 38);

    // SUB + NOISE
    togSubOn->button->setBounds (492, 118, 40, 22);
    comboWithLabel (comboSubWave, { 540, 118, 150, 22 });
    togNzOn->button->setBounds (492, 152, 40, 22);
    comboWithLabel (comboNzType, { 540, 152, 150, 22 });
    layoutKnobs ({ 488, 196, 220, 96 }, knobsSub, 3, 42);

    // FILTER
    comboWithLabel (comboFType, { 730, 118, 150, 22 });
    layoutKnobs ({ 726, 152, 222, 148 }, knobsFilt, 3, 38);

    // ENVELOPES (labels vector order: AMP, FILT, MOD are labels[0..2])
    labels[0]->setBounds (12, 344, 36, 40);
    layoutKnobRow ({ 48, 336, 330, 48 }, envAmp, 34);
    labels[1]->setBounds (12, 392, 36, 40);
    layoutKnobRow ({ 48, 384, 330, 48 }, envFilt, 34);
    labels[2]->setBounds (12, 440, 36, 40);
    layoutKnobRow ({ 48, 432, 330, 48 }, envMod, 34);

    // LFO (labels[3], labels[4])
    labels[3]->setBounds (400, 338, 44, 16);
    comboWithLabel (comboL1Shape, { 446, 336, 130, 20 });
    layoutKnobRow ({ 400, 362, 284, 48 }, lfo1Knobs, 34);
    labels[4]->setBounds (400, 420, 44, 16);
    comboWithLabel (comboL2Shape, { 446, 418, 130, 20 });
    layoutKnobRow ({ 400, 444, 284, 34 }, lfo2Knobs, 30);

    // VOICE / ARP
    comboWithLabel (comboVMode, { 708, 338, 128, 22 });
    togArpOn->button->setBounds (848, 338, 40, 22);
    comboWithLabel (comboArpPat, { 708, 376, 128, 22 });
    layoutKnobs ({ 706, 410, 240, 64 }, voiceKnobs, 4, 36);

    // FX modules
    {
        const int modW = 948 / 6;
        for (size_t i = 0; i < fxModules.size(); ++i)
        {
            auto& m = fxModules[i];
            const int x = 6 + (int) i * modW;
            m.nameLabel->setBounds (x + 8, 514, 100, 16);
            m.tog->button->setBounds (x + modW - 48, 512, 40, 20);
            layoutKnobRow ({ x + 4, 540, modW - 8, 62 }, m.knobs, 38);
        }
    }
}
