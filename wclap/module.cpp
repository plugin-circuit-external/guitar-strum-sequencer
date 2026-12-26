/*
    Guitar Strum Sequencer as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. GUITAR_STRUM_HEADLESS
    leaves out the editor, which is ui.wasm (editor.cpp).
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include <optional>

namespace
{
struct Page final : wclap_juce::PageExtension
{
    void opened() override { sent.reset(); }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        const auto status = WebDisplay::read (static_cast<GuitarStrumSequencerProcessor&> (processor));
        if (sent && std::memcmp (&status, &*sent, sizeof (status)) == 0)
            return;

        sent = status;
        send (kStatus, &status, sizeof (status));
    }

private:
    std::optional<Status> sent;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, nullptr };

    static const PluginInfo info {
        "com.guitartools.strumsequencer", // the original's bundle id, it has no CLAP
        "Guitar Strum Sequencer",
        "GuitarTools",
        "https://github.com/allenloves/GuitarStrumSequencer",
        JucePlugin_VersionString,
        "Turns held chords into guitar strumming patterns",
        features,
        "/ui/index.html",
        700,
        584
    };

    return info;
}
