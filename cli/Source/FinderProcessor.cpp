#include "FinderProcessor.h"
#include "FinderView.h"

FinderProcessor::FinderProcessor (const juce::StringArray& arguments, bool hasTerminalInput)
    : model { getRequestState (arguments, hasTerminalInput) }
{
    model.state.addListener (this);
}

FinderProcessor::~FinderProcessor()
{
    model.state.removeListener (this);

    const auto finder { model.state.getChildWithName (jam::Format::toType (Id::finder)) };

    if (static_cast<int> (finder.getProperty (Id::status, jam::FinderComponent::interruptStatus)) == jam::FinderComponent::okStatus)
    {
        std::string result;

        if (finder.hasProperty (Id::expect))
        {
            result.append (jam::Strings::getView (finder.getProperty (Id::key).toString()));
            jam::Format::appendUtf8 (result, Chars::newline);
        }

        result.append (jam::Strings::getView (finder.getProperty (Id::selection).toString()));
        fwrite (result.data(), sizeof (char), result.size(), stdout);
    }
}

jam::Model& FinderProcessor::getModel() noexcept
{
    return model;
}

std::unique_ptr<juce::Component> FinderProcessor::createView()
{
    return std::make_unique<FinderView> (*this, index);
}

juce::ValueTree FinderProcessor::getRequestState (const juce::StringArray& arguments, bool hasTerminalInput)
{
    static constexpr const char* inputCommand { "cat" };
    static constexpr const char* defaultCommandVariable { "FZF_DEFAULT_COMMAND" };

    juce::ValueTree state { juce::Identifier { ProjectInfo::projectName } };
    auto finder { state.getOrCreateChildWithName (jam::Format::toType (Id::finder), nullptr) };

    for (const auto& [requestKey, row] : jam::FinderComponent::getRequestRows())
    {
        const auto prefix { jam::Strings::fromView (requestKey) + juce::String::charToString (Chars::equals) };

        for (const auto& argument : arguments)
        {
            if (argument.startsWith (prefix))
                finder.setProperty (row, argument.fromFirstOccurrenceOf (prefix, false, false), nullptr);
        }
    }

    if (not finder.hasProperty (Id::source))
    {
        const auto defaultCommand { juce::SystemStats::getEnvironmentVariable (defaultCommandVariable, {}) };

        if (not hasTerminalInput)
            finder.setProperty (Id::source, inputCommand, nullptr);
        else if (defaultCommand.isNotEmpty())
            finder.setProperty (Id::source, defaultCommand, nullptr);
    }

    const auto directory { juce::File::getCurrentWorkingDirectory().getChildFile (finder.getProperty (Id::directory).toString()) };
    const auto* layout { jam::ConfigDocument::getOrCreate (juce::Identifier { files::viewLayout }) };

    jassert (layout != nullptr);

    finder.setProperty (Id::directory, directory.getFullPathName(), nullptr);
    state.setProperty (Id::cwd, juce::URL { directory }.toString (false), nullptr);
    state.appendChild (layout->getValueTree (jam::Format::toType (Id::settings)).getChildWithName (jam::Format::toType (Id::keys)).createCopy(), nullptr);

    return state;
}

void FinderProcessor::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree.hasType (jam::Format::toType (Id::finder)) and property == Id::status and tree.hasProperty (Id::status))
    {
        if (auto* application { juce::JUCEApplicationBase::getInstance() }; application != nullptr)
        {
            application->setApplicationReturnValue (static_cast<int> (tree.getProperty (Id::status)));
            application->quit();
        }
    }
}
