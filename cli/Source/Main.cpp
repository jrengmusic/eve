#include <JuceHeader.h>
#include "generated/Generated.h"
#include "FinderProcessor.h"

class Application : public jam::TerminalApp
{
public:
    Application()
        : jam::TerminalApp (BinaryData::fetcher)
    {
    }

    const juce::String getApplicationName() override { return ProjectInfo::projectName; }
    const juce::String getApplicationVersion() override { return ProjectInfo::versionString; }

protected:
    std::unique_ptr<jam::TerminalAppProcessor> createProcessor() override
    {
        return std::make_unique<FinderProcessor> (getCommandLineParameterArray(), isTerminalInput());
    }

    bool shouldRunWindow (const juce::StringArray&) const override
    {
        return true;
    }

    int runCommandLine (const juce::StringArray&) override
    {
        jassertfalse;
        return EXIT_FAILURE;
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Application)
};

START_JUCE_APPLICATION (Application)
