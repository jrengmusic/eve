#include "FinderView.h"

FinderView::FinderView (jam::TerminalAppProcessor& processorToUse, jam::FinderIndex& indexToUse)
    : jam::TerminalView (processorToUse)
    , finder { processorToUse.getModel(), indexToUse, *lookAndFeel }
{
    addAndMakeVisible (finder);
    commandManager->registerAllCommandsForTarget (&finder);
    setKeys();
}

void FinderView::resized()
{
    finder.setBounds (getLocalBounds());
}

void FinderView::focusGained (juce::Component::FocusChangeType)
{
    finder.grabKeyboardFocus();
}
