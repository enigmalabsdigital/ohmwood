// Developer tool, no host needed.
//   OhmwoodSnapshot <out.png> [factory preset index] [scale]   renders the panel to a PNG
//   OhmwoodSnapshot --check-presets                             checks every factory preset:
//       all ids exist and values are in range, then plays a chord and prints peak / RMS (flags clipping or a peak under -24 dB)
#include <juce_gui_basics/juce_gui_basics.h>
#include "plugin/PluginProcessor.h"
#include "plugin/Presets.h"

static int checkPresets() {
    OhmwoodProcessor proc;
    const double sr = 48000.0;
    const int block = 512;
    proc.setPlayConfigDetails(0, 2, sr, block);
    int problems = 0;
    const auto& presets = ohm::factoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        const auto& pr = presets[static_cast<size_t>(i)];
        for (const auto& [id, value] : pr.values) {
            auto* rp = proc.state.getParameter(id);
            if (rp == nullptr) { std::printf("  %s: unknown id %s\n", pr.name, id); ++problems; continue; }
            const auto range = rp->getNormalisableRange();
            if (value < range.start - 1e-4f || value > range.end + 1e-4f) {
                std::printf("  %s: %s = %g is outside %g..%g\n", pr.name, id, value, range.start, range.end);
                ++problems;
            }
        }
        proc.setCurrentProgram(i);
        proc.prepareToPlay(sr, block);
        juce::AudioBuffer<float> buf(2, block);
        juce::MidiBuffer midi;
        double sumSq = 0.0;
        float peak = 0.0f;
        long count = 0;
        const int total = static_cast<int>(sr * 3.0), noteOff = static_cast<int>(sr * 1.5);
        const int notes[] = {48, 52, 55, 60};
        for (int pos = 0; pos < total; pos += block) {
            midi.clear();
            if (pos == 0) for (int n : notes) midi.addEvent(juce::MidiMessage::noteOn(1, n, 0.8f), 0);
            if (pos <= noteOff && noteOff < pos + block)
                for (int n : notes) midi.addEvent(juce::MidiMessage::noteOff(1, n), noteOff - pos);
            proc.processBlock(buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < block; ++k) {
                    const float v = buf.getSample(c, k);
                    if (!std::isfinite(v)) { peak = 1e9f; break; }
                    peak = std::max(peak, std::abs(v));
                    if (pos < noteOff) { sumSq += v * v; ++count; }
                }
        }
        const double rmsDb = 10.0 * std::log10(sumSq / std::max(1L, count) + 1e-12);
        const double peakDb = 20.0 * std::log10(peak + 1e-9);
        const bool bad = peak > 1.0f || peakDb < -24.0; // clipping, or too quiet even at its loudest
        problems += bad ? 1 : 0;
        std::printf("%s %-16s %-18s peak %6.1f dB  rms %6.1f dB\n", bad ? "!!" : "  ", pr.category, pr.name, peakDb, rmsDb);
    }
    std::printf(problems ? "%d problem(s)\n" : "all presets ok\n", problems);
    return problems ? 1 : 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s out.png [preset] [scale] | --check-presets\n", argv[0]);
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    if (juce::String(argv[1]) == "--check-presets") return checkPresets();
    OhmwoodProcessor proc;
    if (argc > 2) proc.setCurrentProgram(std::atoi(argv[2]));
    const float scale = argc > 3 ? static_cast<float>(std::atof(argv[3])) : 2.0f;

    std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, scale);
    editor = nullptr;

    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    out.deleteFile();
    juce::FileOutputStream stream(out);
    if (!stream.openedOk() || !juce::PNGImageFormat().writeImageToStream(image, stream)) {
        std::fprintf(stderr, "could not write %s\n", argv[1]);
        return 1;
    }
    std::printf("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), image.getWidth(), image.getHeight());
    return 0;
}
