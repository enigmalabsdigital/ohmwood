#include "PluginEditor.h"
#include "Presets.h"
#include "BinaryData.h"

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

void LookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) {
    const auto r = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(0.5f);
    g.setColour(colours::knob);
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(box.hasKeyboardFocus(false) || box.isMouseOver(true) ? colours::accent.withAlpha(0.7f) : colours::border);
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) width - 14.0f, ay = (float) height * 0.5f;
    arrow.startNewSubPath(ax - 4.0f, ay - 2.0f);
    arrow.lineTo(ax, ay + 2.0f);
    arrow.lineTo(ax + 4.0f, ay - 2.0f);
    g.setColour(colours::accent);
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down) {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(down ? colours::accent.withAlpha(0.35f) : colours::knob);
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(highlighted ? colours::accent.withAlpha(0.7f) : colours::border);
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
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
    const auto r = getLocalBounds();
    const int d = juce::jmax(16, juce::jmin(diameter, r.getWidth() - 4, r.getHeight() - 31));
    const int total = 15 + d + 16;
    const int y = (r.getHeight() - total) / 2;
    label.setBounds(0, y, r.getWidth(), 15);
    const int w = juce::jmax(d, juce::jmin(r.getWidth(), 76));
    slider.setBounds((r.getWidth() - w) / 2, y + 15, w, d + 16);
}

Choice::Choice(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name) {
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) box.addItemList(p->choices, 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(s, id, box);
    addAndMakeVisible(box);
    styleLabel(label, name);
    addAndMakeVisible(label);
}

void Choice::resized() {
    auto r = getLocalBounds().withSizeKeepingCentre(getWidth(), juce::jmin(getHeight(), 41));
    label.setBounds(r.removeFromTop(15));
    r.removeFromTop(2);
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
constexpr int kCheek = 26, kTop = 54, kKeys = 84;
constexpr int kBig = 70, kKnob = 58;
} // namespace

// ---------------------------------------------------------------- editor (scales the panel)

OhmwoodEditor::OhmwoodEditor(OhmwoodProcessor& p) : AudioProcessorEditor(p), proc(p), panel(p) {
    setLookAndFeel(&lnf);
    addAndMakeVisible(panel);
    float s = juce::jlimit(0.5f, 2.0f, proc.uiScale); // read before the limits below resize us
    // Never open taller than ~75% of the screen (laptops), whatever size was saved.
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
        const float fit = 0.75f * (float) d->userArea.getHeight() / (float) OhmwoodPanel::kHeight;
        s = juce::jlimit(0.5f, 2.0f, juce::jmin(s, fit));
    }
    setResizable(true, true);
    setResizeLimits(OhmwoodPanel::kWidth / 2, OhmwoodPanel::kHeight / 2,
                    OhmwoodPanel::kWidth * 2, OhmwoodPanel::kHeight * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) OhmwoodPanel::kWidth / OhmwoodPanel::kHeight);
    setSize(juce::roundToInt(OhmwoodPanel::kWidth * s), juce::roundToInt(OhmwoodPanel::kHeight * s));
}

OhmwoodEditor::~OhmwoodEditor() { setLookAndFeel(nullptr); }

void OhmwoodEditor::resized() {
    const float s = (float) getWidth() / (float) OhmwoodPanel::kWidth;
    proc.uiScale = s;
    panel.setBounds(0, 0, OhmwoodPanel::kWidth, OhmwoodPanel::kHeight);
    panel.setTransform(juce::AffineTransform::scale(s));
}

// ---------------------------------------------------------------- panel

OhmwoodPanel::OhmwoodPanel(OhmwoodProcessor& p)
    : proc(p), keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
    logo = juce::Drawable::createFromImageData(BinaryData::logo_svg, BinaryData::logo_svgSize);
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
    knob(param::lfoRate, "Osc 3 Rate");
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

    choice(param::lfoShape, "Shape");
    toggle(param::lfoSync, "Sync to Tempo");
    knob(param::lfo2Rate, "Speed");
    choice(param::lfoDivision, "Speed");
    knob(param::lfoPitch, "Pitch");
    knob(param::lfoFilter, "Filter");
    knob(param::lfoAmp, "Volume");
    knob(param::lfoFade, "Fade In");

    knob(param::chorusRate, "Rate");
    knob(param::chorusDepth, "Depth");
    knob(param::chorusMix, "Mix");

    knob(param::delayTime, "Time");
    choice(param::delayDivision, "Time");
    knob(param::delayFeedback, "Feedback");
    knob(param::delayTone, "Tone");
    knob(param::delayMix, "Mix");
    toggle(param::delaySync, "Sync");
    toggle(param::delayPingPong, "Ping-Pong");

    knob(param::reverbSize, "Size");
    knob(param::reverbDamp, "Damping");
    knob(param::reverbMix, "Mix");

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
    updateSyncVisibility();
    startTimerHz(10);
}

void OhmwoodPanel::knob(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Knob>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

void OhmwoodPanel::choice(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Choice>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

void OhmwoodPanel::toggle(const char* id, const juce::String& name) {
    auto c = std::make_unique<ui::Switch>(proc.state, id, name);
    addAndMakeVisible(*c);
    controls[id] = std::move(c);
}

void OhmwoodPanel::place(const char* id, juce::Rectangle<int> r, int diameter) {
    auto it = controls.find(id);
    if (it == controls.end()) return;
    it->second->setBounds(r);
    if (auto* k = dynamic_cast<ui::Knob*>(it->second.get())) k->setDiameter(diameter);
}

// Spreads the given controls evenly across a row.
void OhmwoodPanel::placeRow(juce::Rectangle<int> area, std::initializer_list<const char*> ids, int diameter) {
    const int w = area.getWidth() / static_cast<int>(ids.size());
    for (const char* id : ids) place(id, area.removeFromLeft(w).reduced(2, 0), diameter);
}

bool OhmwoodPanel::isOn(const char* id) const {
    auto* v = proc.state.getRawParameterValue(id);
    return v != nullptr && v->load() > 0.5f;
}

// Synced LFO / delay show a note-length menu in place of the free-running knob.
void OhmwoodPanel::updateSyncVisibility() {
    const bool lfoSynced = isOn(param::lfoSync), delaySynced = isOn(param::delaySync);
    controls[param::lfo2Rate]->setVisible(!lfoSynced);
    controls[param::lfoDivision]->setVisible(lfoSynced);
    controls[param::delayTime]->setVisible(!delaySynced);
    controls[param::delayDivision]->setVisible(delaySynced);
}

void OhmwoodPanel::resized() {
    sections.clear();
    auto body = getLocalBounds().reduced(kCheek, 0);
    body.removeFromTop(kTop);
    keyboard.setBounds(body.removeFromBottom(kKeys).reduced(4, 0).withTrimmedBottom(6));
    keyboard.setKeyWidth(keyboard.getWidth() / 36.0f);
    body.reduce(8, 6);

    auto row1 = body.removeFromTop(276);
    body.removeFromTop(8);
    auto row2 = body.removeFromTop(196);
    body.removeFromTop(8);
    auto row3 = body;

    auto take = [](juce::Rectangle<int>& row, int w) {
        auto r = row.removeFromLeft(w);
        row.removeFromLeft(8);
        return r;
    };
    auto inner = [](juce::Rectangle<int> r) { return r.withTrimmedTop(26).reduced(8, 4); };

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
            place(param::oscRange[i], r.removeFromLeft(78).reduced(3, 0));
            place(param::oscWave[i], r.removeFromLeft(140).reduced(3, 0));
            place(param::oscDetune[i], r, 46);
        }
    }
    {
        auto a = inner(mix);
        auto top = a.removeFromTop(a.getHeight() / 2);
        placeRow(top, {param::oscLevel[0], param::oscLevel[1]}, kKnob);
        auto left = a.removeFromLeft(a.getWidth() / 2);
        place(param::oscLevel[2], left.reduced(2, 0), kKnob);
        place(param::noiseLevel, a.removeFromTop(a.getHeight() * 60 / 100), 42);
        place(param::noiseColor, a.reduced(4, 0));
    }
    {
        auto a = inner(flt);
        placeRow(a.removeFromTop(a.getHeight() / 2), {param::cutoff, param::resonance, param::drive}, kBig);
        placeRow(a, {param::filterEnvAmount, param::keyTrack, param::filterVelocity}, kKnob);
    }
    {
        auto a = inner(mod);
        placeRow(a.removeFromTop(a.getHeight() / 2), {param::modMix, param::modAmount, param::lfoRate}, kKnob);
        a.removeFromTop(6);
        for (const char* id : {param::osc3Lfo, param::modPitch, param::modFilter}) {
            place(id, a.removeFromTop(24).reduced(18, 0));
            a.removeFromTop(4);
        }
    }

    // Row 2: contours, voicing, output.
    auto fenv = take(row2, 300);
    auto aenv = take(row2, 360);
    auto voice = take(row2, 318);
    auto out = row2;
    sections.push_back({"FILTER CONTOUR", fenv});
    sections.push_back({"LOUDNESS CONTOUR", aenv});
    sections.push_back({"VOICING", voice});
    sections.push_back({"OUTPUT", out});
    placeRow(inner(fenv), {param::fAttack, param::fDecay, param::fSustain, param::fRelease}, kKnob);
    placeRow(inner(aenv), {param::aAttack, param::aDecay, param::aSustain, param::aRelease, param::ampVelocity}, kKnob);
    {
        auto a = inner(voice);
        auto left = a.removeFromLeft(96);
        place(param::mode, left.removeFromTop(left.getHeight() / 2).reduced(4, 0));
        place(param::voices, left, 50);
        placeRow(a.removeFromTop(a.getHeight() / 2), {param::glide, param::unisonDetune}, 50);
        placeRow(a, {param::drift, param::bendRange}, 50);
    }
    {
        auto a = inner(out);
        place(param::master, a.removeFromTop(a.getHeight() / 2), kKnob);
        place(param::tune, a, 44);
    }

    // Row 3: LFO and effects.
    auto lfo = take(row3, 404);
    auto cho = take(row3, 196);
    auto dly = take(row3, 290);
    auto rev = row3;
    sections.push_back({"LFO", lfo});
    sections.push_back({"CHORUS", cho});
    sections.push_back({"DELAY", dly});
    sections.push_back({"REVERB", rev});
    {
        auto a = inner(lfo);
        auto left = a.removeFromLeft(118);
        place(param::lfoShape, left.removeFromTop(left.getHeight() / 2).reduced(4, 0));
        place(param::lfoSync, left.withSizeKeepingCentre(left.getWidth() - 8, 24));
        const int w = a.getWidth() / 5;
        auto speed = a.removeFromLeft(w);
        place(param::lfo2Rate, speed.reduced(2, 0), kKnob);
        place(param::lfoDivision, speed.reduced(4, 0));
        placeRow(a, {param::lfoPitch, param::lfoFilter, param::lfoAmp, param::lfoFade}, kKnob);
    }
    placeRow(inner(cho), {param::chorusRate, param::chorusDepth, param::chorusMix}, kKnob);
    {
        auto a = inner(dly);
        auto toggles = a.removeFromBottom(24);
        const int w = a.getWidth() / 4;
        auto time = a.removeFromLeft(w);
        place(param::delayTime, time.reduced(2, 0), kKnob);
        place(param::delayDivision, time.reduced(3, 0));
        placeRow(a, {param::delayFeedback, param::delayTone, param::delayMix}, kKnob);
        place(param::delaySync, toggles.removeFromLeft(toggles.getWidth() / 2).reduced(10, 0));
        place(param::delayPingPong, toggles.reduced(10, 0));
    }
    placeRow(inner(rev), {param::reverbSize, param::reverbDamp, param::reverbMix}, kKnob);

    // Preset bar.
    auto bar = getLocalBounds().reduced(kCheek, 0).removeFromTop(kTop).reduced(10, 13);
    loadButton.setBounds(bar.removeFromRight(64));
    bar.removeFromRight(6);
    saveButton.setBounds(bar.removeFromRight(64));
    auto mid = bar.withSizeKeepingCentre(340, bar.getHeight());
    prevButton.setBounds(mid.removeFromLeft(30));
    nextButton.setBounds(mid.removeFromRight(30));
    presetBox.setBounds(mid.reduced(4, 0));
}

void OhmwoodPanel::paint(juce::Graphics& g) {
    using namespace ui;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff272b31), 0.0f, 0.0f, juce::Colour(0xff1d2024), 0.0f,
                                           (float) getHeight(), false));
    g.fillAll();

    // Wooden end cheeks.
    for (auto cheek : {getLocalBounds().removeFromLeft(kCheek), getLocalBounds().removeFromRight(kCheek)}) {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff7a4b2a), (float) cheek.getX(), 0.0f,
                                               juce::Colour(0xff4e2e18), (float) cheek.getRight(), 0.0f, false));
        g.fillRect(cheek);
        g.setColour(juce::Colour(0x22000000));
        for (int yy = 7; yy < cheek.getHeight(); yy += 11)
            g.drawLine((float) cheek.getX(), (float) yy, (float) cheek.getRight(), (float) yy + 5.0f, 1.0f);
        g.setColour(juce::Colour(0x33000000));
        g.drawVerticalLine(cheek.getX() == 0 ? cheek.getRight() - 1 : cheek.getX(), 0.0f, (float) getHeight());
    }

    // Name.
    auto bar = getLocalBounds().reduced(kCheek, 0).removeFromTop(kTop).reduced(18, 0);
    auto logoArea = bar.removeFromLeft(150).withSizeKeepingCentre(150, 32);
    if (logo != nullptr)
        logo->drawWithin(g, logoArea.toFloat(), juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
    bar.removeFromLeft(14);
    g.setColour(colours::dim);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("POLYPHONIC SYNTHESIZER", bar.removeFromLeft(170).withTrimmedTop(4), juce::Justification::centredLeft);

    for (const auto& [title, r] : sections) {
        const auto rf = r.toFloat();
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30353c), 0.0f, rf.getY(), colours::section, 0.0f,
                                               rf.getBottom(), false));
        g.fillRoundedRectangle(rf, 6.0f);
        g.setColour(juce::Colour(0x14ffffff));
        g.drawHorizontalLine(r.getY() + 1, rf.getX() + 6.0f, rf.getRight() - 6.0f);
        g.setColour(colours::border);
        g.drawRoundedRectangle(rf.reduced(0.5f), 6.0f, 1.0f);
        g.setColour(colours::accent);
        g.fillRoundedRectangle(rf.getX() + 10.0f, rf.getY() + 9.0f, 3.0f, 10.0f, 1.5f);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(title, r.withHeight(28).withTrimmedLeft(19), juce::Justification::centredLeft);
    }
}

// Keeps the preset name in sync when the host changes program or restores state,
// and swaps the synced/free controls.
void OhmwoodPanel::timerCallback() {
    if (shownPreset != proc.presetName) {
        shownPreset = proc.presetName;
        presetBox.setText(shownPreset, juce::dontSendNotification);
    }
    updateSyncVisibility();
}

juce::File OhmwoodPanel::presetFolder() {
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Ohmwood").getChildFile("Presets");
}

void OhmwoodPanel::refreshPresetList() {
    presetBox.clear(juce::dontSendNotification);
    const auto& factory = factoryPresets();
    juce::String heading;
    for (size_t i = 0; i < factory.size(); ++i) {
        if (heading != factory[i].category) {
            heading = factory[i].category;
            presetBox.addSectionHeading(heading);
        }
        presetBox.addItem(factory[i].name, static_cast<int>(i) + 1);
    }
    userPresets = presetFolder().findChildFiles(juce::File::findFiles, false, "*.ohmwood");
    userPresets.sort();
    if (!userPresets.isEmpty()) {
        presetBox.addSectionHeading("User");
        for (int i = 0; i < userPresets.size(); ++i) presetBox.addItem(userPresets[i].getFileNameWithoutExtension(), 1000 + i);
    }
    presetBox.setText(proc.presetName, juce::dontSendNotification);
    shownPreset = proc.presetName;
}

void OhmwoodPanel::choosePreset(int itemId) {
    if (itemId >= 1000) {
        if (itemId - 1000 < userPresets.size()) loadPresetFile(userPresets[itemId - 1000]);
    } else {
        proc.setCurrentProgram(itemId - 1);
    }
    presetBox.setText(proc.presetName, juce::dontSendNotification);
    shownPreset = proc.presetName;
}

void OhmwoodPanel::stepPreset(int delta) {
    const int count = static_cast<int>(factoryPresets().size()) + userPresets.size();
    int index = -1; // position in factory+user order
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText(i) == proc.presetName) { index = i; break; }
    index = ((index < 0 ? 0 : index + delta) % count + count) % count;
    choosePreset(presetBox.getItemId(index));
}

void OhmwoodPanel::savePreset() {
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

void OhmwoodPanel::loadPreset() {
    presetFolder().createDirectory();
    chooser = std::make_unique<juce::FileChooser>("Load preset", presetFolder(), "*.ohmwood");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                             if (fc.getResult() != juce::File()) loadPresetFile(fc.getResult());
                         });
}

void OhmwoodPanel::loadPresetFile(const juce::File& f) {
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
