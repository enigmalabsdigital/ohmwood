// Renders the Ohmwood panel to a PNG without opening a window or a host.
// Usage: OhmwoodSnapshot <out.png> [factory preset index] [scale]
#include <juce_gui_basics/juce_gui_basics.h>
#include "plugin/PluginProcessor.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s out.png [preset] [scale]\n", argv[0]);
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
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
