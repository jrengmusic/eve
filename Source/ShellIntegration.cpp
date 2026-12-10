#include "ShellIntegration.h"

static constexpr std::string_view zshDirectory { "zsh" };
static constexpr std::string_view zshIntegrationFile { "eve-integration" };
static constexpr std::string_view zshEnvironmentFile { ".zshenv" };
static constexpr char homePrefix { '~' };
static constexpr std::string_view pathSeparators { "/\\" };

bool ShellIntegration::isShellIntegrated()
{
    const auto text { jam::ParameterManager::getInstance()->getDefaultValueForSettings (jam::String::toTag (Id::shellIntegration), jam::Strings::getView (Id::tokenTrue.toString())) };

    return jam::Identifier { text } == Id::tokenTrue;
}

juce::File ShellIntegration::getStartDirectory()
{
    const auto homeDirectory { juce::File::getSpecialLocation (juce::File::userHomeDirectory) };
    const auto startDirectory { jam::ParameterManager::getInstance()->getDefaultValueForSettings (jam::String::toTag (Id::startDirectory), jam::String { homeDirectory.getFullPathName() }) };

    if (startDirectory.startsWith (homePrefix))
    {
        const auto trimmed { std::string_view { startDirectory }.substr (1) };
        const auto firstNonSep { trimmed.find_first_not_of (pathSeparators) };
        return homeDirectory.getChildFile (jam::String { firstNonSep == std::string_view::npos ? std::string_view {} : trimmed.substr (firstNonSep) }.toJuceString());
    }

    return homeDirectory.getChildFile (startDirectory.toJuceString());
}

void ShellIntegration::addShellScripts (const juce::File& directory)
{
    directory.createDirectory();

    if (isShellIntegrated())
    {
        const auto zshFolder { directory.getChildFile (juce::String { zshDirectory.data() }) };
        const BinaryData::Raw zshEnvironment { files::zshEnvironment };
        const BinaryData::Raw zshIntegration { files::zshIntegration };
        const BinaryData::Raw bashIntegration { files::bashIntegration };
        const BinaryData::Raw powershellIntegration { files::powershellIntegration };
        const BinaryData::Raw shellCommand { files::shellCommand };

        zshFolder.createDirectory();
        zshFolder.getChildFile (juce::String { zshEnvironmentFile.data() }).replaceWithData (zshEnvironment.data, static_cast<size_t> (zshEnvironment.size));
        zshFolder.getChildFile (juce::String { zshIntegrationFile.data() }).replaceWithData (zshIntegration.data, static_cast<size_t> (zshIntegration.size));
        directory.getChildFile (files::bashIntegration.toString().toJuceString()).replaceWithData (bashIntegration.data, static_cast<size_t> (bashIntegration.size));
        directory.getChildFile (files::powershellIntegration.toString().toJuceString()).replaceWithData (powershellIntegration.data, static_cast<size_t> (powershellIntegration.size));

        const auto commandFile { directory.getChildFile (files::shellCommand.toString().toJuceString()) };

        commandFile.replaceWithData (shellCommand.data, static_cast<size_t> (shellCommand.size));
        commandFile.setExecutePermission (true);
    }
}

#if JUCE_WINDOWS
juce::File ShellIntegration::getOrCreateCygwinPty (const juce::File& directory)
{
    static const jam::String cygwinPtyHash { CAST_CYGWIN_PTY_HASH };

    const auto stamp { directory.getChildFile (files::cygwinPtyStamp.toString().toJuceString()) };
    const auto isOffloaded { jam::String { stamp.loadFileAsString() }.compare (cygwinPtyHash) == 0 };
    juce::File cygwinPty;

    for (int resourceIndex { 0 }; resourceIndex < BinaryData::namedResourceListSize; ++resourceIndex)
    {
        const char* resourceName { BinaryData::namedResourceList[resourceIndex] };

        if (juce::File::createFileWithoutCheckingPath (BinaryData::getNamedResourceOriginalFilename (resourceName)).hasFileExtension (files::archiveExtension.toString().toJuceString()))
            cygwinPty = getOrCreateCygwinPty (resourceName, directory, isOffloaded);
    }

    if (not isOffloaded and cygwinPty.exists())
    {
        [[maybe_unused]] const bool isStamped { stamp.replaceWithText (cygwinPtyHash.toJuceString()) };
        assert (isStamped and "ShellIntegration::getOrCreateCygwinPty: the directory is stamped");
    }

    return cygwinPty;
}

juce::File ShellIntegration::getOrCreateCygwinPty (const char* resourceName, const juce::File& directory, bool isOffloaded)
{
    int resourceSize { 0 };
    const char* resourceData { BinaryData::getNamedResource (resourceName, resourceSize) };
    juce::MemoryInputStream stream { resourceData, static_cast<size_t> (resourceSize), false };
    juce::ZipFile zip { stream };
    const auto cygwinPty { directory.getChildFile (zip.getEntry (0)->filename) };

    if (isOffloaded and cygwinPty.exists())
        return cygwinPty;

    const auto unpacked { zip.uncompressTo (directory, true) };
    assert (unpacked.wasOk() and "ShellIntegration::getOrCreateCygwinPty: the resource unpacks");

    return unpacked.wasOk() ? cygwinPty : juce::File {};
}
#endif

juce::StringPairArray ShellIntegration::getShellEnvironment (std::string_view shell, const juce::File& directory)
{
    static const auto shellEnvironments ([] {
        jam::Function::Map<jam::String, jam::Function::pointerCapacity, juce::StringPairArray (const juce::File&)> shellEnvironments;

        shellEnvironments.add ("zsh",
            [] (const jam::String&, const juce::File& directory)
            {
                juce::StringPairArray environment;
                const auto parentZdotdir { juce::SystemStats::getEnvironmentVariable ("ZDOTDIR", {}) };

                if (parentZdotdir.isNotEmpty())
                    environment.set ("EVE_ORIG_ZDOTDIR", parentZdotdir);

                environment.set ("ZDOTDIR", directory.getChildFile (juce::String { zshDirectory.data() }).getFullPathName());
                return environment;
            });
        shellEnvironments.add ("bash",
            [] (const jam::String&, const juce::File& directory)
            {
                juce::StringPairArray environment;

                environment.set ("ENV", directory.getChildFile (files::bashIntegration.toString().toJuceString()).getFullPathName());
                environment.set ("EVE_BASH_INJECT", "1");
                environment.set ("EVE_BASH_UNEXPORT_HISTFILE", "1");
                return environment;
            });
        return shellEnvironments;
    }());

    if (isShellIntegrated())
    {
        const auto key { jam::String { juce::File (jam::String { shell }.toJuceString()).getFileNameWithoutExtension() } };
        auto environment { shellEnvironments.contains (key) ? shellEnvironments.get (key, directory) : juce::StringPairArray {} };

        environment.set ("CHERE_INVOKING", "1");
        return environment;
    }

    return {};
}

jam::String ShellIntegration::getShellArguments (std::string_view shell, const juce::File& directory)
{
    static const auto shellArguments ([] {
        jam::Function::Map<jam::String, jam::Function::pointerCapacity, jam::String (const juce::File&)> shellArguments;
        const auto getPowershellArguments { [] (const jam::String&, const juce::File& directory)
                                         {
                                             return "-NoLogo -NoProfile -NoExit -Command \". '" + jam::String { directory.getChildFile (files::powershellIntegration.toString().toJuceString()).getFullPathName() } + "'\"";
                                         } };

        shellArguments.add ("bash", [] (const jam::String&, const juce::File&) { return jam::String { "--posix" }; });
        shellArguments.add ("powershell", getPowershellArguments);
        shellArguments.add ("pwsh", getPowershellArguments);
        return shellArguments;
    }());

    const auto key { jam::String { juce::File (jam::String { shell }.toJuceString()).getFileNameWithoutExtension() } };

    if (isShellIntegrated() and shellArguments.contains (key)) return shellArguments.get (key, directory);

    return {};
}

void ShellIntegration::appendPath (jam::String& output, std::string_view shell, std::string_view path)
{
    static constexpr std::string_view posixEscapedQuote { "'\\''" };
    static constexpr std::string_view powershellEscapedQuote { "''" };

    static const auto quotedPaths ([] {
        jam::Function::Map<jam::String, jam::Function::pointerCapacity, void (jam::String&, std::string_view)> quotedPaths;
        const auto appendPowershellPath { [] (const jam::String&, jam::String& output, std::string_view path)
                                          {
                                              jam::String::appendQuoted (output, path, static_cast<char> (Chars::singleQuote), powershellEscapedQuote);
                                          } };

        quotedPaths.add ("powershell", appendPowershellPath);
        quotedPaths.add ("pwsh", appendPowershellPath);
        return quotedPaths;
    }());

    const auto key { jam::String { juce::File (jam::String { shell }.toJuceString()).getFileNameWithoutExtension() } };

    if (quotedPaths.contains (key)) quotedPaths.get (key, output, path);
    else jam::String::appendQuoted (output, path, static_cast<char> (Chars::singleQuote), posixEscapedQuote);
}

bool ShellIntegration::hasControlByte (std::string_view path)
{
    return std::any_of (path.begin(), path.end(), [] (char byte) { return std::iscntrl (static_cast<unsigned char> (byte)) != 0; });
}
