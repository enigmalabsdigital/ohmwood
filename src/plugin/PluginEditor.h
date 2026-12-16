#pragma once

#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>

namespace ohm::ui {

namespace colours {
inline const juce::Colour panel{0xff23272c};
inline const juce::Colour section{0xff2b3036};
inline const juce::Colour border{0xff3d434a};
inline const juce::Colour text{0xffefe6d6};
inline const juce::Colour dim{0xffa49c8f};
inline const juce::Colour accent{0xff68ff00};
inline const juce::Colour knob{0xff15181b};
} // namespace colours

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
    LookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                          juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool down, int bx, int by, int bw, int bh,
                      juce::ComboBox&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
};

// Rotary knob with its name above and value below, attached to one parameter.
// The knob keeps a fixed diameter and the group sits centred in whatever cell it gets.
class Knob : public juce::Component {
public:
    Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name);
    void resized() override;
    void setDiameter(int d) { diameter = d; resized(); }

private:
    juce::Slider slider;
    juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    int diameter = 48;
};

class Choice : public juce::Component {
public:
    Choice(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name);
    void resized() override;

private:
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class Switch : public juce::Component {
public:
    Switch(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name);
    void resized() override { button.setBounds(getLocalBounds()); }

private:
    juce::ToggleButton button;
    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};

} // namespace ohm::ui

// The whole front panel, laid out at its native size. The editor scales it to the window.
class OhmwoodPanel : public juce::Component, private juce::Timer {
public:
    static constexpr int kWidth = 1180, kHeight = 878;

    explicit OhmwoodPanel(OhmwoodProcessor&);

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void knob(const char* id, const juce::String& name);
    void choice(const char* id, const juce::String& name);
    void toggle(const char* id, const juce::String& name);
    void placeRow(juce::Rectangle<int> area, std::initializer_list<const char*> ids, int diameter = 48);
    void place(const char* id, juce::Rectangle<int> r, int diameter = 48);
    void updateSyncVisibility();
    bool isOn(const char* id) const;

    void refreshPresetList();
    void choosePreset(int itemId);
    void stepPreset(int delta);
    void savePreset();
    void loadPreset();
    void loadPresetFile(const juce::File& f);
    static juce::File presetFolder();

    OhmwoodProcessor& proc;
    std::map<juce::String, std::unique_ptr<juce::Component>> controls;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> sections;
    std::unique_ptr<juce::Drawable> logo;

    juce::ComboBox presetBox;
    juce::TextButton prevButton{"<"}, nextButton{">"}, saveButton{"Save"}, loadButton{"Load"};
    juce::Array<juce::File> userPresets;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String shownPreset;

    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OhmwoodPanel)
};

class OhmwoodEditor : public juce::AudioProcessorEditor {
public:
    explicit OhmwoodEditor(OhmwoodProcessor&);
    ~OhmwoodEditor() override;

    void paint(juce::Graphics& g) override { g.fillAll(ohm::ui::colours::panel); }
    void resized() override;

private:
    OhmwoodProcessor& proc;
    ohm::ui::LookAndFeel lnf;
    OhmwoodPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OhmwoodEditor)
};
