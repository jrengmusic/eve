#pragma once

#include "Runtime.h"

/**
 * @brief Runs one shell in a pseudo terminal, and relays its bytes and window sizes to the host.
 *
 * The constructor starts a thread. The thread opens the shell, copies the output of the shell to the standard output,
 * and stops the message loop when the output ends. Host input goes to the master of the pseudo terminal.
 */
class Session : private jam::AsyncUpdater
{
public:
    /**
     * @brief Starts the thread that opens the shell and relays its output.
     *
     * @param sessionRuntime  Loaded runtime. The session refers to it, so the runtime must outlive the session.
     * @param sizeHandle      Size pipe from the host. The session takes ownership and closes it.
     * @param packedWinsize   Start size, packed the way jam::TerminalWinsize::pack gives it.
     * @param newBufferSize   Capacity in bytes of the size ring and of the stdio rings. The host passes it on the command line.
     * @param shellArguments  Shell program, followed by its arguments.
     */
    Session (const Runtime& sessionRuntime, HANDLE sizeHandle, int64_t packedWinsize, int newBufferSize, jam::Strings shellArguments);

    /** @brief Waits for the reader thread to end, then closes the master descriptor. */
    ~Session() override;

private:
    /**
     * @brief Writes the host input to the master, then applies the window sizes.
     *
     * Runs after triggerAsyncUpdate().
     */
    void handleAsyncUpdate() override;

    /**
     * @brief Opens the shell and the relays, then copies the master output to the standard output.
     *
     * The call stops the message loop when it returns.
     * When the shell does not open, the call stops the message loop at once.
     * The call sets the master non-blocking before it opens the relays.
     * When the relays do not open, the call hangs up the shell and still copies the master output.
     * The copy loop waits for the master to become readable, with no timeout.
     * Each wake makes one writeFromDevice call on the stdio server. The server flushes once per call.
     * The read callback makes one runtime read per pass. When the runtime read returns bytes and the ring has space, the callback reads the pipe once with jam::ByteFIFO::read. It repeats until a runtime read returns 0 or less, or the ring is full.
     * The callback returns the bytes read. With no bytes read, it returns 0 when the master would block, and -1 otherwise.
     * An interrupted poll (EINTR) polls again.
     * The loop ends when writeFromDevice returns -1. That -1 results from end of the master, a read error, or a flush that leaves no free space.
     * Any other poll failure also ends the loop.
     * The call gets the Windows handle of the master pipe from the runtime before the loop. The runtime read comes first in each pass, so the runtime keeps echo, held input and slave end. With more than 256 bytes of echo waiting, echo and pipe output interleave once per 256 bytes of echo. Under discard mode, a discard between the runtime read and the pipe read does not discard the pipe bytes.
     */
    void run();

    /**
     * @brief Opens a pseudo terminal with the start size, and starts the shell on its slave.
     *
     * The call makes the slave the controlling terminal of the shell. It ignores the background-terminal signals,
     * puts the shell in its own process group, and makes that group the foreground group. It opens a handle that waits for the shell to end.
     *
     * @return  `true` when the shell starts.
     */
    bool openShell();

    /**
     * @brief Starts the shell with the slave on the standard descriptors, then restores the descriptors.
     *
     * A descriptor that could not be saved is closed, and its Windows standard handle is set again.
     *
     * @param slave  Slave descriptor of the pseudo terminal.
     * @return       Process id of the shell. A value that is not positive means the spawn failed.
     */
    int spawnShell (int slave) const;

    /**
     * @brief Opens the stdio server, the size reader and the shell exit source, and arms the exit source.
     *
     * Host input triggers handleAsyncUpdate(). A stdio end hangs up the shell. Size bytes go to the size ring.
     * The end of the shell calls releaseTerminal().
     *
     * @return  `true` when all three sources open.
     */
    bool openRelays();

    /**
     * @brief Applies each complete packed size in the size ring to the window size of the master.
     *
     * The call sets each size on the master via `ioctl`.
     * When the call consumes at least one record, it sends `SIGWINCH` (`windowChangeSignal`) to `shell`.
     * A partial record stays in the ring for the next call.
     */
    void setWinsize();

    /** @brief Number of the POSIX hangup signal. It ends the shell when the host closes the standard streams or the relays do not open. */
    static constexpr int hangupSignal { 1 };
    /** @brief Number of the POSIX `EAGAIN` error in the cygwin runtime. A non-blocking read gives it when no data waits. */
    static constexpr int wouldBlock { 11 };
    /** @brief Number of the POSIX `EINTR` error in the cygwin runtime. A call gives it when a signal interrupts the call. */
    static constexpr int interruptedCall { 4 };

    /**
     * @brief Runs when the shell exits. Moves the helper into the process group of the shell, then creates a new session.
     */
    void releaseTerminal();

    /**
     * @brief Unpacks a window size from its packed form.
     *
     * @param packed  Packed window size.
     * @return        Window size in the layout of the pseudo terminal.
     */
    static Winsize getWinsize (int64_t packed);

    /**
     * @brief Capacity in bytes of the size ring and of both rings of the stdio server.
     *
     * The host passes the value on the command line, and the constructor stores it.
     * The master read fills the output ring of the stdio server. The stdio reader and the size reader give the same value to their readiness clocks.
     */
    const int bufferSize;

    /** @brief Runtime that the session calls. The session does not own it. */
    const Runtime& runtime;
    /** @brief Size pipe from the host. The session closes it. */
    const std::unique_ptr<void, decltype (&CloseHandle)> sizePipe;
    /** @brief Shell program and its arguments, as passed to the constructor. */
    const jam::Strings arguments;
    /** @brief Window size of the pseudo terminal at its creation. */
    const Winsize startSize;
    /** @brief Master descriptor of the pseudo terminal. openShell() sets it. -1 until then. */
    int master { -1 };
    /** @brief Process id of the shell. openShell() sets it. Not positive until then. */
    int shell { -1 };
    /** @brief Ring of packed window sizes from the size pipe. setWinsize() reads it. */
    jam::ByteFIFO sizes;
    /** @brief Standard streams of the helper. Host input goes to the master, and master output goes to the standard output. */
    jam::StdioServer stdio;
    /** @brief Readiness source of the size pipe. */
    jam::AsyncOutputStream sizeReader;
    /** @brief Handle of the reader thread that the constructor starts. The destructor joins it. */
    void* masterReader { nullptr };
    /** @brief Handle of the shell process, opened with SYNCHRONIZE access. */
    std::unique_ptr<void, decltype (&CloseHandle)> shellProcess { nullptr, &CloseHandle };
    /** @brief Readiness source of the shell process. Its callback releases the terminal. */
    jam::SerialContext::Source shellExit;
};
