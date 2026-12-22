#include "Session.h"

class RuntimePadding
{
public:
    RuntimePadding()
    {
        SecureZeroMemory (padding.data(), padding.size());
    }

private:
    static constexpr int paddingSize { 32768 };
    std::array<char, paddingSize> padding;
};

extern "C" DWORD mainCRTStartup (LPVOID environmentBlock);

extern "C" DWORD cygwinPTYCRTStartup (LPVOID environmentBlock)
{
    RuntimePadding runtimePadding;
    return mainCRTStartup (environmentBlock);
}

int main()
{
    static constexpr int firstShellArgument { 5 };
    auto arguments (jam::ChildProcess::getArguments (jam::Codec::Utf16::fromWideString (GetCommandLineW())));
    EXPECT (arguments.size() > firstShellArgument);
    const jam::File file { arguments.getView (1) };
    const Runtime runtime { file };
    EXPECT (runtime.isLoaded());

    if (runtime.isLoaded())
    {
        jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, void()> messageLoop { [&runtime, &arguments]
        {
            const auto sizeHandle { reinterpret_cast<HANDLE> (static_cast<uintptr_t> (jam::String { arguments.getView (2) }.getLargeIntValue())) };
            const auto packedWinsize { jam::String { arguments.getView (3) }.getLargeIntValue() };
            const auto newBufferSize { jam::String { arguments.getView (4) }.getIntValue() };
            arguments.removeRange (0, firstShellArgument);

            auto* messageManager { jam::MessageManager::getInstance() };

            {
                Session session { runtime, sizeHandle, packedWinsize, newBufferSize, std::move (arguments) };
                messageManager->runDispatchLoop();
            }

            jam::Timer::deleteInstance();
            jam::DeletedAtShutdown::deleteAll();
            jam::MessageManager::deleteInstance();
        } };
        void* messageThread { nullptr };
        const auto isCreated { runtime.pthreadCreate (&messageThread, nullptr, [] (void* loop) -> void*
        {
            (*static_cast<decltype (messageLoop)*> (loop)) ();
            return nullptr;
        }, &messageLoop) == 0 };
        EXPECT (isCreated);

        if (isCreated)
        {
            runtime.pthreadJoin (messageThread, nullptr);
            return EXIT_SUCCESS;
        }
    }

    return EXIT_FAILURE;
}
