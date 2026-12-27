#pragma once
#include <JuceHeader.h>

namespace CyberLens
{
    struct FactoryPreset
    {
        juce::String name;
        float amount;
        float sensitivity;
        float attackMs;
        float releaseMs;
        float outputDb;
        int role;
        int mode;
    };

    class PresetManager
    {
    public:
        explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef);

        const juce::StringArray& getPresetNames() const noexcept { return presetNames; }
        int getCurrentPresetIndex() const noexcept { return currentIndex; }

        void loadPresetByIndex(int index);
        void loadNextPreset();
        void loadPreviousPreset();

        bool savePresetToFile(const juce::File& file);
        bool loadPresetFromFile(const juce::File& file);

    private:
        void initFactoryPresets();

        juce::AudioProcessorValueTreeState& apvts;
        juce::Array<FactoryPreset> factoryPresets;
        juce::StringArray presetNames;
        int currentIndex = 0;
    };
}
