#pragma once
#include <JuceHeader.h>
#include "generated/Generated.h"

class FinderProcessor
    : public jam::TerminalAppProcessor
    , private juce::ValueTree::Listener
{
public:
    FinderProcessor (const juce::StringArray& arguments, bool hasTerminalInput);
    ~FinderProcessor() override;

    jam::Model& getModel() noexcept override;
    std::unique_ptr<juce::Component> createView() override;

private:
    static juce::ValueTree getRequestState (const juce::StringArray& arguments, bool hasTerminalInput);

    void valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property) override;

    jam::Model model;
    jam::FinderIndex index { model, Id::cacheName };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FinderProcessor)
};
