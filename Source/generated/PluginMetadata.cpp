/*******************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
********************************************************************************/

jam::PluginMetadata jam::getPluginMetadata()
{
    jam::PluginMetadata metadata {};
    metadata.productName = "EVE";
    metadata.vendor = "JRENG";
    metadata.url = "https://jrengmusic.com";
    metadata.version = "0.0.1";
    metadata.bundleIdentifier = "com.jreng.EVE";
    metadata.pluginId = "com.jreng.EVE";
    metadata.vst3ClassId = "ABCDEF019182FAEB4A524E474556452E";
    metadata.category = "Fx";
    metadata.manufacturerCode = 0x4a524e47u;
    metadata.pluginCode = 0x4556452eu;
    metadata.isSynth = false;
    metadata.wantsMidiInput = false;
    metadata.producesMidiOutput = false;
    metadata.isMidiEffect = false;
    metadata.numInputChannels = 2;
    metadata.numOutputChannels = 2;
    return metadata;
}
