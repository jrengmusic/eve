#include "TerminalMemoryTTY.h"

TerminalMemoryTTY::TerminalMemoryTTY (std::unique_ptr<jam::TerminalTTY> platformTTY, int recordCapacity)
    : tty { std::move (platformTTY) }
{
    fixture.prepare (recordCapacity);
}

TerminalMemoryTTY::~TerminalMemoryTTY()
{
    close();
    cancelPendingUpdate();
}

bool TerminalMemoryTTY::open (const jam::AsyncUpdater*, double maximumPeriodMilliseconds, jam::Cell::Rectangle dims, std::string_view shell,
                              std::string_view args, std::string_view workingDirectory,
                              const juce::StringPairArray& environment)
{
    assert (onBytesReady != nullptr and "TerminalMemoryTTY::open: the bytes callback is set");

    if (isOpen()) return true;

    tty->onBytesReady = [this] (int) { triggerAsyncUpdate(); };

    const auto isOpen { tty->open (getContext(), maximumPeriodMilliseconds, dims, shell, args, workingDirectory, environment) };
    assert (isOpen and "TerminalMemoryTTY::open: the platform TTY opens");

    const auto isRecorded { isOpen and recorded.wait (recordTimeoutMs) };
    assert (isRecorded and "TerminalMemoryTTY::open: the record completes");

    if (isRecorded)
    {
#if JAM_USING_PROFILER
        if (auto* profiler { jam::Profiler::getInstance() })
        {
            profiler->drain();
            profiler->clear();
        }
#endif
    }

    return isRecorded;
}

bool TerminalMemoryTTY::isOpen() const noexcept
{
    return recorded.wait (0);
}

int TerminalMemoryTTY::getDefaultBufferSize() const noexcept
{
    return tty->getDefaultBufferSize();
}

int TerminalMemoryTTY::close()
{
    const auto result { tty->close() };
    recorded.reset();
    return result;
}

int TerminalMemoryTTY::read (char* buf, int maxBytes)
{
    int result { -1 };

    fixture.applyPendingData ([buf, maxBytes, &result] (const char* data, int size)
    {
        result = jam::Math::min (size, maxBytes);
        std::memcpy (buf, data, static_cast<size_t> (result));

        return result;
    });

    return result;
}

int TerminalMemoryTTY::write (const char*, int len)
{
    return len;
}

void TerminalMemoryTTY::setWinsize (jam::TerminalWinsize)
{
}

void TerminalMemoryTTY::setCursor (jam::Cell::Point newCursor)
{
    tty->setCursor (newCursor);
}

void TerminalMemoryTTY::setPen (int64_t newPen)
{
    tty->setPen (newPen);
}

void TerminalMemoryTTY::handleAsyncUpdate()
{
    auto bytesRead { tty->read (fixture) };

    while (bytesRead > 0)
    {
        assert (fixture.getFreeSpace() > 0 and "TerminalMemoryTTY::handleAsyncUpdate: the fixture has free space");
        bytesRead = tty->read (fixture);
    }

    if (bytesRead < 0)
        recorded.signal();
}
