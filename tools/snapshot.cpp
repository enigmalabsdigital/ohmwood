// Developer tool, no host needed.
//   OhmwoodSnapshot <out.png> [factory preset index] [scale]   renders the panel to a PNG
//   OhmwoodSnapshot --check-presets                             checks every factory preset:
//       all ids exist and values are in range, then plays a chord and prints peak / RMS (flags clipping or a peak under -24 dB)
//   OhmwoodSnapshot --render "<preset name>" <out.flac|wav> <bass|lead|chords|arp>
//       plays a short phrase through a factory preset at 120 BPM and writes it, normalised to -1 dBFS
#include <juce_audio_formats/juce_audio_formats.h>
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

namespace {
struct NoteEvent { double start, length; int note; float velocity; };

std::vector<NoteEvent> phrase(const juce::String& kind) {
    std::vector<NoteEvent> ev;
    const double beat = 0.5; // 120 BPM
    if (kind == "bass") {
        const int riff[] = {36, 36, 48, 36, 39, 36, 31, 34};
        for (int bar = 0; bar < 2; ++bar)
            for (int i = 0; i < 8; ++i) ev.push_back({(bar * 8 + i) * beat * 0.5, beat * 0.42, riff[i], i % 2 ? 0.7f : 0.95f});
    } else if (kind == "lead") {
        const std::pair<int, double> mel[] = {{67, 1}, {70, 1}, {72, 2}, {75, 1}, {74, 1}, {72, 1.5}, {70, 0.5}, {72, 3}};
        double t = 0.0;
        for (auto [n, len] : mel) { ev.push_back({t * beat, len * beat * 0.95, n, 0.85f}); t += len; }
    } else if (kind == "chords") {
        const int chords[3][4] = {{48, 51, 55, 58}, {44, 48, 51, 55}, {46, 50, 53, 57}};
        for (int c = 0; c < 3; ++c)
            for (int n : chords[c]) ev.push_back({c * 4 * beat, 3.8 * beat, n, 0.8f});
    } else { // arp
        const int chords[2][4] = {{48, 51, 55, 60}, {44, 48, 51, 56}};
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 16; ++i)
                ev.push_back({(c * 16 + i) * beat * 0.25, beat * 0.22, chords[c][i % 4] + (i / 4 % 2) * 12, i % 4 ? 0.7f : 0.9f});
    }
    return ev;
}
} // namespace

static int renderDemo(const juce::String& presetName, const juce::String& outPath, const juce::String& kind) {
    OhmwoodProcessor proc;
    const auto& presets = ohm::factoryPresets();
    int index = -1;
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        if (presetName == presets[static_cast<size_t>(i)].name) index = i;
    if (index < 0) { std::fprintf(stderr, "no preset named %s\n", presetName.toRawUTF8()); return 1; }

    const double sr = 44100.0;
    const int block = 256;
    proc.setPlayConfigDetails(0, 2, sr, block);
    proc.setCurrentProgram(index);
    proc.prepareToPlay(sr, block);

    const auto ev = phrase(kind);
    double end = 0.0;
    for (const auto& e : ev) end = std::max(end, e.start + e.length);
    const int total = static_cast<int>((end + 2.5) * sr);
    juce::AudioBuffer<float> out(2, total);
    juce::AudioBuffer<float> buf(2, block);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block) {
        const int n = std::min(block, total - pos);
        midi.clear();
        for (const auto& e : ev) {
            const int on = static_cast<int>(e.start * sr), off = static_cast<int>((e.start + e.length) * sr);
            if (on >= pos && on < pos + n) midi.addEvent(juce::MidiMessage::noteOn(1, e.note, e.velocity), on - pos);
            if (off >= pos && off < pos + n) midi.addEvent(juce::MidiMessage::noteOff(1, e.note), off - pos);
        }
        buf.setSize(2, n, false, false, true);
        proc.processBlock(buf, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom(c, pos, buf, c, 0, n);
    }
    const float peak = out.getMagnitude(0, total);
    if (peak > 0.0f) out.applyGain(juce::Decibels::decibelsToGain(-1.0f) / peak);
    // Short fade at the end so the file doesn't stop abruptly.
    const int fade = static_cast<int>(sr * 0.4);
    out.applyGainRamp(total - fade, fade, 1.0f, 0.0f);

    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(outPath);
    f.deleteFile();
    std::unique_ptr<juce::AudioFormat> format;
    if (f.hasFileExtension("flac")) format = std::make_unique<juce::FlacAudioFormat>();
    else format = std::make_unique<juce::WavAudioFormat>();
    auto stream = std::make_unique<juce::FileOutputStream>(f);
    if (!stream->openedOk()) { std::fprintf(stderr, "can't write %s\n", outPath.toRawUTF8()); return 1; }
    std::unique_ptr<juce::AudioFormatWriter> writer(format->createWriterFor(stream.get(), sr, 2, 16, {}, 0));
    if (writer == nullptr) { std::fprintf(stderr, "no writer for %s\n", outPath.toRawUTF8()); return 1; }
    stream.release(); // the writer owns it now
    writer->writeFromAudioSampleBuffer(out, 0, total);
    writer.reset();
    std::printf("wrote %s (%.1f s, %s, peak was %.1f dB)\n", f.getFullPathName().toRawUTF8(), total / sr,
                presetName.toRawUTF8(), juce::Decibels::gainToDecibels(peak));
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s out.png [preset] [scale] | --check-presets\n", argv[0]);
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    if (juce::String(argv[1]) == "--check-presets") return checkPresets();
    if (juce::String(argv[1]) == "--render") {
        if (argc < 5) { std::fprintf(stderr, "usage: %s --render \"preset\" out.flac bass|lead|chords|arp\n", argv[0]); return 1; }
        return renderDemo(argv[2], argv[3], argv[4]);
    }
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
