#pragma once
#include <JuceHeader.h>
#include "generated/Generated.h"

class FinderView : public jam::TerminalView
{
public:
    FinderView (jam::TerminalAppProcessor& processorToUse, jam::FinderIndex& indexToUse);
    ~FinderView() override = default;

    void resized() override;
    void focusGained (juce::Component::FocusChangeType cause) override;

private:
    jam::FinderComponent finder;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FinderView)
};
