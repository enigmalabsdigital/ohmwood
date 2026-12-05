#include "PluginEditor.h"
#include "Presets.h"

namespace ohm::ui {

LookAndFeel::LookAndFeel() {
    setColour(juce::Slider::textBoxTextColourId, colours::dim);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, colours::text);
    setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::outlineWhenEditingColourId, colours::accent);
    setColour(juce::ComboBox::backgroundColourId, colours::knob);
    setColour(juce::ComboBox::outlineColourId, colours::border);
    setColour(juce::ComboBox::textColourId, colours::text);
    setColour(juce::ComboBox::arrowColourId, colours::accent);
    setColour(juce::PopupMenu::backgroundColourId, colours::section);
    setColour(juce::PopupMenu::textColourId, colours::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colours::accent);
    setColour(juce::PopupMenu::highlightedTextColourId, colours::knob);
    setColour(juce::TextButton::buttonColourId, colours::knob);
    setColour(juce::TextButton::textColourOffId, colours::text);
    setColour(juce::ToggleButton::textColourId, colours::text);
}

void LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start,
                                   float end, juce::Slider&) {
    const auto bounds = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(4.0f);
    const float r = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path track, value;
    track.addCentredArc(c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, start, end, true);
    value.addCentredArc(c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, start, angle, true);
    g.setColour(colours::border);
    g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(colours::accent);
    g.strokePath(value, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = r - 7.0f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a3f45), c.x, c.y - br, colours::knob, c.x, c.y + br, false));
    g.fillEllipse(c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawEllipse(c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    const auto tip = c.getPointOnCircumference(br * 0.85f, angle);
    const auto from = c.getPointOnCircumference(br * 0.25f, angle);
    g.setColour(colours::text);
    g.drawLine({from, tip}, 2.2f);
}

void LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) {
    auto area = b.getLocalBounds().toFloat().reduced(1.0f);
    const auto led = area.removeFromLeft(area.getHeight()).reduced(area.getHeight() * 0.28f);
    g.setColour(b.getToggleState() ? colours::accent : colours::knob);
    g.fillEllipse(led);
    g.setColour(highlighted ? colours::text : colours::border);
    g.drawEllipse(led, 1.0f);
    g.setColour(colours::text);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText(b.getButtonText(), area.withTrimmedLeft(4.0f), juce::Justification::centredLeft);
}

static void styleLabel(juce::Label& l, const juce::String& text) {
    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    l.setColour(juce::Label::textColourId, colours::text);
    l.setInterceptsMouseClicks(false, false);
}

Knob::Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name)
    : attachment(s, id, slider) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 72, 14);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    if (auto* p = s.getParameter(id)) slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
    slider.setTooltip(name);
    addAndMakeVisible(slider);
    styleLabel(label, name);
    addAndMakeVisible(label);
}

void Knob::resized() {
    auto r = getLocalBounds();
    label.setBounds(r.removeFromTop(15));
    slider.setBounds(r);
}

Choice::Choice(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name) {
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) box.addItemList(p->choices, 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(s, id, box);
    addAndMakeVisible(box);
    styleLabel(label, name);
    addAndMakeVisible(label);
}

void Choice::resized() {
    auto r = getLocalBounds();
    label.setBounds(r.removeFromTop(15));
    box.setBounds(r.removeFromTop(24));
}

Switch::Switch(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name)
    : attachment(s, id, button) {
    button.setButtonText(name);
    addAndMakeVisible(button);
}

} // namespace ohm::ui

using namespace ohm;

namespace {
constexpr int kWidth = 1180, kHeight = 668, kCheek = 26, kTop = 52, kKeys = 84;
}

OhmwoodEditor::OhmwoodEditor(OhmwoodProcessor& p)
    : AudioProcessorEditor(p), proc(p), keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
    setLookAndFeel(&lnf);

    for (int i = 0; i < 3; ++i) {
        const juce::String n(i + 1);
        choice(param::oscRange[i], "Range");
        choice(param::oscWave[i], "Wave " + n);
        knob(param::oscDetune[i], "Detune");
        knob(param::oscLevel[i], "Osc " + n);
    }
    knob(param::noiseLevel, "Noise");
    choice(param::noiseColor, "Color");

    knob(param::cutoff, "Cutoff");
    knob(param::resonance, "Emphasis");
    knob(param::drive, "Drive");
    knob(param::filterEnvAmount, "Contour");
    knob(param::keyTrack, "Key Track");
    knob(param::filterVelocity, "Velocity");

    knob(param::fAttack, "Attack");
    knob(param::fDecay, "Decay");
    knob(param::fSustain, "Sustain");
    knob(param::fRelease, "Release");
    knob(param::aAttack, "Attack");
    knob(param::aDecay, "Decay");
    knob(param::aSustain, "Sustain");
    knob(param::aRelease, "Release");
    knob(param::ampVelocity, "Velocity");

    knob(param::modMix, "Osc3 / Noise");
    knob(param::modAmount, "Amount");
    knob(param::lfoRate, "LFO Rate");
    toggle(param::osc3Lfo, "Osc 3 as LFO");
    toggle(param::modPitch, "To Pitch");
    toggle(param::modFilter, "To Filter");

    choice(param::mode, "Mode");
    knob(param::voices, "Voices");
    knob(param::glide, "Glide");
    knob(param::unisonDetune, "Spread");
    knob(param::drift, "Drift");
    knob(param::bendRange, "Bend");
    knob(param::tune, "Tune");
    knob(param::master, "Volume");

    presetBox.setJustificationType(juce::Justification::centred);
    presetBox.setTextWhenNothingSelected("Init");
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) choosePreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);
    for (auto* b : {&prevButton, &nextButton, &saveButton, &loadButton}) addAndMakeVisible(*b);
    prevButton.onClick = [this] { stepPreset(-1); };
    nextButton.onClick = [this] { stepPreset(1); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    refreshPresetList();

    keyboard.setAvailableRange(36, 96);
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, ui::colours::accent);
    keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, ui::colours::accent.withAlpha(0.3f));
    keyboard.setLowestVisibleKey(36);
    keyboard.setOctaveForMiddleC(4);
    addAndMakeVisible(keyboard);

    setSize(kWidth, kHeight);
    startTimerHz(10);
}

OhmwoodEditor::~OhmwoodEditor() { setLookAndFeel(nullptr); }

void OhmwoodEditor::knob(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Knob>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

void OhmwoodEditor::choice(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Choice>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

void OhmwoodEditor::toggle(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Switch>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

// Spreads the given controls evenly across a row.
void OhmwoodEditor::placeRow(juce::Rectangle<int> area, std::initializer_list<const char*> ids) {
    const int w = area.getWidth() / static_cast<int>(ids.size());
    for (const char* id : ids) {
        auto cell = area.removeFromLeft(w);
        if (auto it = controls.find(id); it != controls.end()) it->second->setBounds(cell.reduced(3, 0));
    }
}

void OhmwoodEditor::resized() {
    sections.clear();
    auto body = getLocalBounds().reduced(kCheek, 0);
    body.removeFromTop(kTop);
    keyboard.setBounds(body.removeFromBottom(kKeys).reduced(4, 0).withTrimmedBottom(6));
    keyboard.setKeyWidth(keyboard.getWidth() / 36.0f);
    body.reduce(8, 8);

    auto row1 = body.removeFromTop(body.getHeight() * 56 / 100);
    body.removeFromTop(8);
    auto row2 = body;

    auto take = [](juce::Rectangle<int>& row, int w) {
        auto r = row.removeFromLeft(w);
        row.removeFromLeft(8);
        return r;
    };
    auto inner = [](juce::Rectangle<int> r) { return r.withTrimmedTop(24).reduced(8, 6); };

    // Row 1: oscillators, mixer, filter, modulation.
    auto osc = take(row1, 330);
    auto mix = take(row1, 190);
    auto flt = take(row1, 300);
    auto mod = row1;
    sections.push_back({"OSCILLATORS", osc});
    sections.push_back({"MIXER", mix});
    sections.push_back({"FILTER", flt});
    sections.push_back({"MODULATION", mod});

    {
        auto a = inner(osc);
        const int rh = a.getHeight() / 3;
        for (int i = 0; i < 3; ++i) {
            auto r = a.removeFromTop(rh);
            auto rangeCell = r.removeFromLeft(80);
            auto waveCell = r.removeFromLeft(150);
            controls[param::oscRange[i]]->setBounds(rangeCell.reduced(3, 0).withSizeKeepingCentre(rangeCell.getWidth() - 6, 40));
            controls[param::oscWave[i]]->setBounds(waveCell.reduced(3, 0).withSizeKeepingCentre(waveCell.getWidth() - 6, 40));
            controls[param::oscDetune[i]]->setBounds(r.reduced(3, 0));
        }
    }
    {
        auto a = inner(mix);
        auto top = a.removeFromTop(a.getHeight() / 2);
        placeRow(top, {param::oscLevel[0], param::oscLevel[1]});
        auto bottom = a;
        placeRow(bottom.removeFromLeft(bottom.getWidth() / 2), {param::oscLevel[2]});
        auto right = bottom;
        controls[param::noiseLevel]->setBounds(right.removeFromTop(right.getHeight() * 62 / 100).reduced(3, 0));
        controls[param::noiseColor]->setBounds(right.reduced(3, 0));
    }
    {
        auto a = inner(flt);
        placeRow(a.removeFromTop(a.getHeight() / 2), {param::cutoff, param::resonance, param::drive});
        placeRow(a, {param::filterEnvAmount, param::keyTrack, param::filterVelocity});
    }
    {
        auto a = inner(mod);
        placeRow(a.removeFromTop(a.getHeight() / 2), {param::modMix, param::modAmount, param::lfoRate});
        a.removeFromTop(8);
        const int h = 24;
        for (const char* id : {param::osc3Lfo, param::modPitch, param::modFilter}) {
            controls[id]->setBounds(a.removeFromTop(h).reduced(16, 0));
            a.removeFromTop(4);
        }
    }

    // Row 2: contours, voicing, output.
    auto fenv = take(row2, 290);
    auto aenv = take(row2, 340);
    auto voice = take(row2, 340);
    auto out = row2;
    sections.push_back({"FILTER CONTOUR", fenv});
    sections.push_back({"LOUDNESS CONTOUR", aenv});
    sections.push_back({"VOICING", voice});
    sections.push_back({"OUTPUT", out});
    placeRow(inner(fenv), {param::fAttack, param::fDecay, param::fSustain, param::fRelease});
    placeRow(inner(aenv), {param::aAttack, param::aDecay, param::aSustain, param::aRelease, param::ampVelocity});
    {
        auto a = inner(voice);
        auto left = a.removeFromLeft(96);
        controls[param::mode]->setBounds(left.withSizeKeepingCentre(90, 40));
        auto top = a.removeFromTop(a.getHeight() / 2);
        placeRow(top, {param::voices, param::glide, param::unisonDetune});
        placeRow(a, {param::drift, param::bendRange});
    }
    placeRow(inner(out), {param::tune, param::master});

    // Preset bar.
    auto bar = getLocalBounds().reduced(kCheek, 0).removeFromTop(kTop).reduced(10, 12);
    loadButton.setBounds(bar.removeFromRight(64));
    bar.removeFromRight(6);
    saveButton.setBounds(bar.removeFromRight(64));
    auto mid = bar.withSizeKeepingCentre(320, bar.getHeight());
    prevButton.setBounds(mid.removeFromLeft(30));
    nextButton.setBounds(mid.removeFromRight(30));
    presetBox.setBounds(mid.reduced(4, 0));
}

void OhmwoodEditor::paint(juce::Graphics& g) {
    using namespace ui;
    g.fillAll(colours::panel);

    // Wooden end cheeks.
    for (auto cheek : {getLocalBounds().removeFromLeft(kCheek), getLocalBounds().removeFromRight(kCheek)}) {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff7a4b2a), (float) cheek.getX(), 0.0f,
                                               juce::Colour(0xff4e2e18), (float) cheek.getRight(), 0.0f, false));
        g.fillRect(cheek);
        g.setColour(juce::Colour(0x22000000));
        for (int yy = 7; yy < cheek.getHeight(); yy += 11)
            g.drawLine((float) cheek.getX(), (float) yy, (float) cheek.getRight(), (float) yy + 5.0f, 1.0f);
    }

    // Name.
    auto bar = getLocalBounds().reduced(kCheek, 0).removeFromTop(kTop).reduced(18, 0);
    g.setColour(colours::text);
    g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
    g.drawText("OHMWOOD", bar.removeFromLeft(200), juce::Justification::centredLeft);
    g.setColour(colours::accent);
    g.fillRect(kCheek + 18, kTop - 8, 120, 2);

    for (const auto& [title, r] : sections) {
        g.setColour(colours::section);
        g.fillRoundedRectangle(r.toFloat(), 6.0f);
        g.setColour(colours::border);
        g.drawRoundedRectangle(r.toFloat().reduced(0.5f), 6.0f, 1.0f);
        g.setColour(colours::accent);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(title, r.withHeight(24).reduced(10, 0), juce::Justification::centredLeft);
    }
}

// Keeps the preset name in sync when the host changes program or restores state.
void OhmwoodEditor::timerCallback() {
    if (shownPreset != proc.presetName) {
        shownPreset = proc.presetName;
        presetBox.setText(shownPreset, juce::dontSendNotification);
    }
}

juce::File OhmwoodEditor::presetFolder() {
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Ohmwood").getChildFile("Presets");
}

void OhmwoodEditor::refreshPresetList() {
    presetBox.clear(juce::dontSendNotification);
    const auto& factory = factoryPresets();
    presetBox.addSectionHeading("Factory");
    for (size_t i = 0; i < factory.size(); ++i) presetBox.addItem(factory[i].name, static_cast<int>(i) + 1);
    userPresets = presetFolder().findChildFiles(juce::File::findFiles, false, "*.ohmwood");
    userPresets.sort();
    if (!userPresets.isEmpty()) {
        presetBox.addSectionHeading("User");
        for (int i = 0; i < userPresets.size(); ++i) presetBox.addItem(userPresets[i].getFileNameWithoutExtension(), 1000 + i);
    }
    presetBox.setText(proc.presetName, juce::dontSendNotification);
    shownPreset = proc.presetName;
}

void OhmwoodEditor::choosePreset(int itemId) {
    if (itemId >= 1000) {
        if (itemId - 1000 < userPresets.size()) loadPresetFile(userPresets[itemId - 1000]);
    } else {
        proc.setCurrentProgram(itemId - 1);
    }
    presetBox.setText(proc.presetName, juce::dontSendNotification);
    shownPreset = proc.presetName;
}

void OhmwoodEditor::stepPreset(int delta) {
    const int count = static_cast<int>(factoryPresets().size()) + userPresets.size();
    int index = -1; // position in factory+user order
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText(i) == proc.presetName) { index = i; break; }
    index = ((index < 0 ? 0 : index + delta) % count + count) % count;
    choosePreset(presetBox.getItemId(index));
}

void OhmwoodEditor::savePreset() {
    presetFolder().createDirectory();
    chooser = std::make_unique<juce::FileChooser>("Save preset", presetFolder().getChildFile(proc.presetName + ".ohmwood"), "*.ohmwood");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this](const juce::FileChooser& fc) {
                             auto f = fc.getResult();
                             if (f == juce::File()) return;
                             f = f.withFileExtension("ohmwood");
                             proc.presetName = f.getFileNameWithoutExtension();
                             auto s = proc.state.copyState();
                             s.setProperty("presetName", proc.presetName, nullptr);
                             if (auto xml = s.createXml()) xml->writeTo(f);
                             refreshPresetList();
                         });
}

void OhmwoodEditor::loadPreset() {
    presetFolder().createDirectory();
    chooser = std::make_unique<juce::FileChooser>("Load preset", presetFolder(), "*.ohmwood");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                             if (fc.getResult() != juce::File()) loadPresetFile(fc.getResult());
                         });
}

void OhmwoodEditor::loadPresetFile(const juce::File& f) {
    auto xml = juce::XmlDocument::parse(f);
    if (xml == nullptr || !xml->hasTagName(proc.state.state.getType())) {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Ohmwood",
                                               "That file isn't an Ohmwood preset.");
        return;
    }
    proc.state.replaceState(juce::ValueTree::fromXml(*xml));
    proc.presetName = f.getFileNameWithoutExtension();
    presetBox.setText(proc.presetName, juce::dontSendNotification);
    shownPreset = proc.presetName;
}
