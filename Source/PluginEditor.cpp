#include "PluginEditor.h"

StretchItEditor::StretchItEditor (StretchItProcessor& processor)
    : AudioProcessorEditor (&processor),
      generic (processor)
{
    addAndMakeVisible (generic);
    setResizable (true, true);
    setSize (720, 640);
}

void StretchItEditor::resized()
{
    generic.setBounds (getLocalBounds());
}
