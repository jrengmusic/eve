# PLAN: Message-thread state and TERMINAL prefix keys

**RFC:** none — objective from ARCHITECT prompt
**Date:** 2026-12-22
**BLESSED Compliance:** verified

## Overview

This plan has three parts.

1. **State.** `jam::Properties` stays a drop-in replacement for `juce::ValueTree`: message thread only. The plugin wrapper moves each host save and load to the message thread.
2. **Errors.** Two open errors end: the ImageIO error at launch, and the input bytes that stay in the cygwin helper after a short write.
3. **Keys.** In TERMINAL mode, `ctrl+v` goes to the program. The prefix layer opens NORMAL, VISUAL, V-LINE and V-BLOCK. The keys come from one jam table, and `display.md` can override each one.

**Status:** locked. ARCHITECT approved this plan on 2026-12-22.

**Pre-plan audit:** @Auditor reviews this file before Step 1. CONDUCTOR corrects the plan from the validated findings and reports each change. No code changes before that.

### ARCHITECT's words

- *"Properties are drop in replacement for juce::ValueTree, why asking for contract deviations?"*
- *"why leave error unresolved?"*
- *"ctrl+v in nvim still enter TextEditor visual mode, not vim. to make it consistent for jam::TextEditor, at TERMINAL mode, with prefix (`) - prefix + esc NORMAL - prefix + ctrl +v V-BLOCK - prefix + V V-LINE - prefix + v VISUAL so we are using tmux pattern with prefix + vim default keyboard shortcut for parity (at TERMINAL mode). note that this is default, generated with table to config, that user can override"*
- *"Properties designed as thread safe/real-time IIRC althought the contract is identical Value(parameter) is message thread only, while the raw value (atomic), can be from any thread"*
- *"read juce as comparison, and synthesize design by /contract adherence to achieve our goals"*
- `SPEC.md:493-495`: *"can be as mode parameter no? message thread still use Value, other thread can use raw atomic. event driven always. no manual state management. it's state update"*

### Paths

`jam/` is `/Users/jreng/Documents/Poems/dev/jam/`. `eve/` is `/Users/jreng/Documents/Poems/dev/eve/`. `JUCE/` is `/Users/jreng/Documents/Poems/JUCE/`. `cast/` alone is `/Users/jreng/Documents/Poems/dev/cast/`.

## Framework Inventory

### 1. API

| Need | Module | API | Source | Step |
|---|---|---|---|---|
| Queue a function for the message thread | `jam_events` | `MessageManager::callAsync` | `jam_events/messages/jam_MessageManager.h:73`, `.cpp:100-114` | 1 |
| Run a function on the message thread and get its result | `jam_events` | `MessageManager::callSync` | `jam_events/messages/jam_MessageManager.h:84-95`, `.cpp:438-460` | 2, 3 |
| Know that the caller is the message thread, with no new instance | `jam_events` | `MessageManager::existsAndIsCurrentThread` | `jam_MessageManager.h:101`, `.cpp:462-468` | 2 |
| Run an update again on the message thread | `jam_events` | `AsyncUpdater::triggerAsyncUpdate` | `jam_events/broadcasters/jam_AsyncUpdater.cpp:15-24` | 7 |
| One value for each thread | `jam_core` | `ThreadLocalValue<Type>::get` | `jam_core/threads/jam_ThreadLocalValue.h:33-52` | 5 |
| Find the image format of a byte stream | `jam_graphics` | `ImageFileFormat::findImageFormatForStream` | `jam_graphics/images/jam_ImageFileFormat.cpp:156-167` | 6 |
| Read memory as a stream, with no copy | `jam_core` | `MemoryInputStream (const void*, size_t, bool)` | `jam_core/streams/jam_MemoryInputStream.h:28` | 6 |
| Table row by index, table size | `jam_core` | `LookupTable::operator[]`, `LookupTable::capacity` | `jam_core/containers/jam_LookupTable.h:86,160-163` | 8, 9 |
| Bind key rows to commands | `jam_gui_basics` | `CommandManager::setKeyPresses` | `jam_gui_basics/commands/jam_CommandManager.cpp:336-348` | 10, 11, 12 |
| Split mode text into tokens and join it | `jam_core` | `Strings::fromTokens`, `Strings::contains`, `Strings::joinIntoString` | use in `jam_tui/view/jam_TerminalView.cpp:86-106` | 10 |

### 2. Pattern usage

| Pattern | Exemplar | Use sites | Step |
|---|---|---|---|
| `callAsync` gives true only when the message thread will run the function | `JUCE/modules/juce_events/messages/juce_MessageManager.h:109-128`, `.cpp:81-92` | `MessageManager` | 1 |
| `callSync` gives `bool` for a void function and `std::optional` for others | `juce_MessageManager.h:58-61,165-189` | `MessageManager`, `PluginWrapper` | 2, 3 |
| `callFunctionOnMessageThread` is one `callSync (…).value_or (nullptr)` | `juce_MessageManager.cpp:164-167` | `MessageManager` | 2 |
| The state tree updates on the message thread | `juce_AudioProcessorValueTreeState.h:379-404` | `AudioModel` | 4 |
| `GetChunkSize` saves one time for its thread; `GetChunk` copies that block | `JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_AAX.cpp:872-902` | `AaxWrapper` | 5 |
| The wrapper names its chunk to the host after the control chunk of the SDK | `juce_audio_plugin_client_AAX.cpp:799,856-870` | `AaxWrapper` | 5 |
| A column address feeds an inline `:::[list]:::` | `cast/SPEC.md:827-828,848-853`; `jam/cast/spell.md:3602-3604,3796-3798` | `jam/cast/spell.md` | 8 |
| Default rows that the config row does not cover, per mode | `jam_tui/view/jam_TerminalView.cpp:82-142` | `CommandManager`, `TerminalView`, `EVEView` | 10, 11, 12 |
| The config table of the product lists each prefix-layer row, with a `layer` column | `end/Source/config/keys.md:17-85` | `eve/Source/layout/default-eve.md` | 13 |

### 3. Names

| Family | Members | Intent | Step |
|---|---|---|---|
| JUCE `MessageManager` result types | `CallSyncResult`, `transformResult` (`juce_MessageManager.h:59,171`) | The same names in the same class | 2 |
| `textEditor*` tables in `jam/cast/gui_basics.md` | `textEditorKeys`, `textEditorModes`, `textEditorLayers`, `textEditorShapes`, `textEditorBlockSteps` | New: `textEditorCommands`, the command of each key row | 8, 9 |
| `@textEditor*` type aliases in `jam/cast/spell.md:187-191` | `@textEditorKey`, `@textEditorMode`, `@textEditorLayer` | New: `@textEditorCommand` | 8 |
| `*-entry` fences in `jam/cast/code.cast` | `entry`, `value-entry`, `map-entry`, `union-entry` | New: `column-entry`, one column value as a bare entry; `mac-entry` and `windows-entry`, the named column of each platform slot | 8 |
| `CommandManager` setters | `setKeyPresses` | New overload with the default keys and the config keys | 10 |
| Key-row helper | `getRemainingDefaultKey` (`jam_TerminalView.cpp:82`) | Moves to `jam_CommandManager.cpp` | 10 |
| Row readers in `jam_CommandManager.cpp` | `getKey`, `getCommandForName` | New static `getKeyLayer`, the layer tag of a row, extracted from `:86-87` | 10 |
| `CommandManager` removers | `removeCommand` (`jam_CommandManager.h`) | New static `removeLayer`, which removes the rows of one layer and the row that opens it | 10, 12 |
| AAX constants in `jam_AaxWrapper.h:201-206` | `stateChunkId`, `defaultBlockSize` | New: `invalidThreadError`, the SDK name in `juce_audio_plugin_client_AAX.cpp:895` | 5 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| Tree and `Value` on the message thread; atomics on any thread | The wrapper calls `callSync`; only bytes cross threads | `jam/PLAN-jam-clean-room-juce.md:136-140,156`; `eve/SPEC.md:95-99,493-495` |
| A thread boundary copy is one bounded copy into a block that the consumer owns | `MemoryBlock` result of `callSync` | MANIFESTO **E**, permitted copies 1 and 2 |
| Text columns are `LookupTable<int, const char*, N>` | Parallel generated arrays from one authored table | `jam/cast/spell.md:187-189` |
| A branch-free binding list is data | One table row for each binding; no C++ tuple | MANIFESTO **L**, **S** (SSOT) |
| One config row for each command name | `getDuplicateKeyFailures` reports a second row | `jam_markdown/document/jam_ConfigValidator.cpp:387-408` |
| A user row must have the key of a default row | `getUnknownKeyFailures` rejects a key that is not in the same table of `default-eve.md` | `jam_markdown/document/jam_ConfigValidator.cpp:559-586` |
| A config row wins over a default row on the same key | `CommandManager::getKey` gives the first match | `jam_gui_basics/commands/jam_CommandManager.cpp:469-479` |

### 5. Extend / Extract

| Need | Owner Module | Existing Abstraction | Proposed Extension/Extraction | Step |
|---|---|---|---|---|
| A caller that knows if the function will run | `jam_events` | `MessageManager::callAsync`, `callSync` | Extend the return types | 1, 2 |
| The merge of default keys and config keys | `jam_gui_basics` | `getRemainingDefaultKey` and the loop of `TerminalView::setKeys` in `jam_tui` | Extract to `CommandManager::setKeyPresses (defaultKeys, configKeys, modes)`, with the layer | 10 |
| One authored table for all key bindings | `jam/cast` | Four parallel tables and the C++ tuple `additionalKeys` (`jam_TextEditor.cpp:282-313`) | Extract to one table with five columns | 8, 9 |

### 6. Absence

| Need | Query | Result |
|---|---|---|
| A fence that renders one column as a bare entry | Full read of `jam/cast/code.cast` | `entry` adds braces; `value-entry` reads only the column `value`. No fence fits, so `column-entry` is new |
| A `callSync` user outside `callFunctionOnMessageThread` | Read of all `callSync` text in `jam/` | None. The `SyncCallback` type has no other user |
| A write-ready event for the pty master | Cygwin `select.cc` `pipe_data_available`, read earlier in this session | `poll` for write always reports ready. A repeat of the update is the event |

## Validation Gate
Each step is validated by CONDUCTOR before proceeding to the next — against
MANIFESTO.md (BLESSED), NAMES.md, ~/.carol/CODING.md, and the locked PLAN decisions
(no deviation, no scope drift). @Auditor runs ONCE — never per step — after ARCHITECT's
runtime report (or after the final code step and one verification build, under explicit `no gate`).

## Steps

### Step 1: `callAsync` tells if the function will run
**Scope:** `jam/jam_events/messages/jam_MessageManager.h`, `.cpp`
**Action:**
1. Change the return type of `callAsync` to `bool`.
2. With an active instance: read `quitMessagePosted` first, then add the function to the queue and wake the loop as now. Return `not` that value.
3. With no active instance: return `false`.
4. Keep the add after a quit. Three callers give a component to the queue, and an early delete is a use-after-free: `jam_Popup.cpp:62`, `jam_Label.cpp:244`, `jam_ModalSheet_mac.mm:156`.

**Inventory:** API row 1. Pattern row 1.
**Validation:** `dispatchPendingMessages` (`.cpp:229-251`) runs no function after a quit, so `false` is true to the behavior. The add under `queueLock` does not change. No caller needs a change.

### Step 2: `callSync` gives a result and never waits for a lost function
**Scope:** `jam/jam_events/messages/jam_MessageManager.h`, `.cpp`; `jam/jam_core/jam_core.h:71-108`
**Action:**
1. Delete `syncCallbackCapacity`, `SyncCallback`, and both `callSync` functions.
2. Add the private alias `CallSyncResult<FunctionResult>`: `bool` for `void`, `std::optional<FunctionResult>` for other types.
3. Add the private static template `transformResult`: it calls the function and gives `true`, or the result as an optional.
4. Add the public static template `callSync (Function&& function) -> CallSyncResult<decltype (function())>` in the header:
   - `existsAndIsCurrentThread()` → return `transformResult (std::forward<Function> (function))`.
   - Other threads, when `getInstanceWithoutCreating()` is not `nullptr` → make a `std::shared_ptr` of `std::promise`, get its future, and move the pointer into the `callAsync` lambda. The lambda takes the function by reference, because the caller waits. When `callAsync` gives `true`, return `future.get()`.
   - Else → `EXPECT_FALSE;` then `return {};`.
5. Make `callFunctionOnMessageThread` one result: with a callback, `callSync ([callback, userData] { return callback (userData); }).value_or (nullptr)`; with `nullptr`, `nullptr`.
6. `jam_core.h`: add `#include <future>` to the include list. A submodule file has no include (CODING, Header Discipline).

**Inventory:** API rows 2, 3. Pattern rows 2, 3. Names row 1.
**Validation:** Keep `existsAndIsCurrentThread()`. `getInstance()` makes the calling host thread the message thread. `callAsync` creates an instance when none exists (`.cpp:66-80,104`), and the caller would then wait on its own queue; the instance test prevents this. The header holds the template, the `.cpp` holds `callFunctionOnMessageThread`. `indefiniteWaitMs` stays, because `.cpp:195,387` use it.

### Step 3: Host save and load run on the message thread
**Scope:** `jam/jam_plugin_client/shared/jam_PluginWrapper.cpp:172-181`
**Action:**
1. `saveState`: return `MessageManager::callSync ([this] { return processor->getStateInformation(); }).value_or (MemoryBlock {})`.
2. `loadState`: keep the `EXPECT`. Call `processor->setStateInformation (data, sizeInBytes)` in `MessageManager::callSync`.

**Inventory:** API row 2. Synthesis rows 1, 2.
**Validation:** This is the one place for all formats: AAX, CLAP, AU, standalone, VST2 and VST3 call these two functions. `createPluginFilterOfType` (`:5-14`) makes the `MessageManager` before the processor. `EVEProcessor.cpp:146-187`, `jam::Properties` and `jam::Model` do not change.

### Step 4: `AudioModel` holds no lock and no notification flag
**Scope:** `jam/jam_audio_processors/utilities/jam_AudioModel.h`, `.cpp`
**Action:**
1. `setState` (`.cpp:529-537`): after `replaceState`, call `onSetState()` when it is set, then `refreshEvaluationStatus (true)` when `manager.has_value()`. Delete the flag write and the `triggerAsyncUpdate` call. The manager is optional (`.h:717`), and `getUserLicenseTree` reads it with no test (`.cpp:736`).
2. `handleAsyncUpdate` (`.cpp:380-394`): delete the `pendingSetStateNotification` block. Keep the rest.
3. Delete `pendingSetStateNotification` (`.h:711`).
4. Delete `stateLock` (`.h:709`) and its four locks (`.cpp:271,300,326,344`).

**Inventory:** Pattern row 4. Synthesis row 1.
**Validation:** `AsyncUpdater` stays, because `ParameterAdapter::parameterValueChanged` triggers it (`.cpp:104`). `onSetState` is set and cleared by `jam_PluginEditor.cpp:59,212-219`, on the message thread. No use of `stateLock` or the flag remains.

### Step 5: AAX chunk: one saved block for each thread
**Scope:** `jam/jam_plugin_client/aax/jam_AaxWrapper.h`, `.cpp:102-128`
**Action:**
1. Change `mutable MemoryBlock lastChunk {}` to `ThreadLocalValue<MemoryBlock> lastChunk {}`.
2. Add `static constexpr AAX_Result invalidThreadError { 20700 };` with the other constants.
3. `GetChunkSize`: write `wrapper.saveState()` into `lastChunk.get()`, then give its size.
4. `GetChunk`: read `lastChunk.get()`. An empty block → `return invalidThreadError;`. Else set `fSize`, copy the bytes, reset the block, and return `AAX_SUCCESS`. Never save here.
5. Add the override `GetNumberOfChunks (int32_t* numChunks) const`: the count of the base class, plus one.
6. Add the override `GetChunkIDFromIndex (int32_t index, AAX_CTypeID* chunkId) const`: when `index` equals the count of the base class, give `stateChunkId` and `AAX_SUCCESS`; else the result of the base class.

**Inventory:** API row 5. Pattern rows 5, 6. Names row 9.
**Validation:** Pro Tools allocates the buffer from the size that `GetChunkSize` gives (`AAX.h:458`). A second save can be larger than that buffer. Without the two overrides the SDK gives one chunk, `CONTROLS_CHUNK_ID` (`AAX_CEffectParameters.cpp:542-559`), so the host never asks for the state chunk. EVE does not build AAX, so no EVE build compiles this file.

### Step 6: Decode only image resources at launch
**Scope:** `jam/jam_graphics/image_formats/jam_ImageLoader.cpp:752-763`
**Action:** In the `forEachResource` function, make `MemoryInputStream stream { data, static_cast<size_t> (size) }`. Add the decode job only when `ImageFileFormat::findImageFormatForStream (stream)` is not `nullptr`.
**Inventory:** API rows 6, 7.
**Validation:** SVG, CSS, fonts and markdown do not go to `loadImageNative` (`:794-800`). An image that has no built-in format still decodes on its first use through `getOrRasterize`.

### Step 7: The cygwin helper writes all pending input
**Scope:** `eve/cygwinPTY/Source/Session.h`, `Session.cpp:24-33,197-206`
**Action:**
1. Move `static constexpr int wouldBlock { 11 };` and `static constexpr int interruptedCall { 4 };` from `Session::run` to the private constants of `Session`, beside `hangupSignal`. Two members use them.
2. In the `applyPendingData` function of `handleAsyncUpdate`, after the write:
   - `error` is `*runtime.errorNumber()` when `numWritten < 0`, else 0.
   - `isBlocked` is `error == wouldBlock or error == interruptedCall`.
   - `isPartial` is `numWritten >= 0 and numWritten < size`.
   - `isBlocked or isPartial` → `triggerAsyncUpdate()`.
3. The return value does not change.

**Inventory:** API row 4. Absence row 3.
**Validation:** `AsyncUpdater` clears its pending state before `handleAsyncUpdate` (`jam_AsyncUpdater.cpp:31-35`), so the new trigger runs in the next pass. Another write error does not repeat, so an ended terminal does not spin. The runtime waits inside a write to a full pipe (Cygwin `termios.cc:652-663`), and this wait paces the repeat.

### Step 8: One table for all text editor key bindings
**Scope:** `jam/cast/gui_basics.md`, `jam/cast/code.cast`, `jam/cast/spell.md`; generated `jam/generated/jam_GuiBasics.h`
**Action:**
1. `code.cast`: add the fences `column-entry` (`:::[list]:::,`), `mac-entry` (`:::mac:::,`) and `windows-entry` (`:::windows:::,`) after `value-entry`.
2. `gui_basics.md`: delete `## textEditorKeys mac`, `## textEditorKeys windows`, `## textEditorModes` and `## textEditorLayers`. Add one table `## textEditorKeys` with the columns `command`, `mac`, `windows`, `mode`, `layer` and the 55 rows of the list below. Keep the documentation fence of the old `## textEditorKeys mac`. Put a border between all rows.
3. Cell forms: `command` is plain, `map::TextEditorCommandId::<name>`. The other cells are backtick spans. An empty value is plain `""`. The prefix key is the plain cell `"\`"` in `mac` and `windows`: the row scanner of cast reads two fenced cells in one row as one code span.
4. `spell.md:187-189`: change the capacity `46` to `55` for `@textEditorKey`, `@textEditorMode` and `@textEditorLayer`. Add `@textEditorCommand` = `jam::LookupTable<int, int, 55>`.
5. `spell.md:1153-1177`: make four expansions from `@gui_basics:textEditorKeys`. A one-column expansion uses `@code:column-entry`, with the column address on the next list line at the same `>` count:
   - `textEditorCommands`: `static-value-lookup-table`, column `command`.
   - `textEditorKeys`: `platform-value-lookup-table`, two sources with no column address, item shapes `@code:mac-entry` then `@code:windows-entry`. Cast pairs the second item shape with list ordinal 1 (`cast/Source/Shapes.cpp:350-354`), so a column address there takes the place of the second source.
   - `textEditorModes`: `static-value-lookup-table`, column `mode`.
   - `textEditorLayers`: `static-value-lookup-table`, column `layer`.
   - Amendment (2026-12-22, audit F46): `@textEditorKey`, `@textEditorMode` and `@textEditorLayer` name one type. Only `@textEditorKey` stays, and the three expansions use it.
6. CONDUCTOR regenerates through Instrumentalist: `cast cast/spell.md` in `jam/`. That manifest has no `## toolchain`, so the run only generates.

`textEditorShapes` and `textEditorBlockSteps` do not change. They stay ordinal by `TextEditorCommandId`, 46 rows.

**The 55 rows, in order** (`mac` = `windows` when one key is shown; `KEY` = the prefix key):

| # | command | mac | windows | mode | layer |
|---|---|---|---|---|---|
| 1 | left | h | h | normal visual | |
| 2 | down | j | j | normal visual | |
| 3 | up | k | k | normal visual | |
| 4 | right | l | l | normal visual | |
| 5 | wordForward | w | w | normal visual | |
| 6 | wordBackward | b | b | normal visual | |
| 7 | wordEnd | e | e | normal visual | |
| 8 | lineStart | 0 | 0 | normal visual | |
| 9 | lineEnd | $ | $ | normal visual | |
| 10 | documentStart | gg | gg | normal visual | |
| 11 | documentEnd | G | G | normal visual | |
| 12 | halfPageUp | ctrl+u | ctrl+u | normal visual | |
| 13 | halfPageDown | ctrl+d | ctrl+d | normal visual | |
| 14 | normal | escape | escape | terminal | prefix |
| 15 | visualCharacter | v | v | reader normal visual | |
| 16 | visualCharacter | v | v | terminal | prefix |
| 17 | visualLine | V | V | reader normal visual | |
| 18 | visualLine | V | V | terminal | prefix |
| 19 | visualBlock | ctrl+v | ctrl+v | reader normal visual | |
| 20 | visualBlock | ctrl+v | ctrl+v | terminal | prefix |
| 21 | yank | y | y | normal visual | |
| 22 | defaultMode | escape i a I A o O | escape i a I A o O | normal visual | |
| 23 | copy | cmd+c | ctrl+shift+c | normal visual | |
| 24 | paste | cmd+v | ctrl+shift+v | terminal | |
| 25 | prefix | KEY | KEY | terminal | |
| 26 | newline | shift+return | shift+return | terminal | |
| 27 | scrollDown | j | j | reader | |
| 28 | scrollUp | k | k | reader | |
| 29 | scrollDocumentStart | gg | gg | reader | |
| 30 | scrollDocumentEnd | G | G | reader | |
| 31 | scrollHalfPageUp | ctrl+u | ctrl+u | reader | |
| 32 | scrollHalfPageDown | ctrl+d | ctrl+d | reader | |
| 33 | leaveMode | escape | escape | insert | |
| 34 | splitLine | return | return | insert | |
| 35 | deleteBackward | backspace | backspace | insert prompt | |
| 36 | left | "cursor left" | "cursor left" | insert normal visual | |
| 37 | down | "cursor down" | "cursor down" | insert normal visual | |
| 38 | up | "cursor up" | "cursor up" | insert normal visual | |
| 39 | right | "cursor right" | "cursor right" | insert normal visual | |
| 40 | left | "cursor left" | "cursor left" | prompt | |
| 41 | right | "cursor right" | "cursor right" | prompt | |
| 42 | lineStart | home | home | insert normal visual prompt | |
| 43 | lineEnd | end | end | insert normal visual prompt | |
| 44 | paste | cmd+v | cmd+v | insert visual prompt | |
| 45 | deleteCharacter | delete | delete | insert prompt | |
| 46 | halfPageUp | "page up" | "page up" | insert normal visual | |
| 47 | halfPageDown | "page down" | "page down" | insert normal visual | |
| 48 | wordBackward | "alt+cursor left" | "ctrl+cursor left" | insert prompt | |
| 49 | wordForward | "alt+cursor right" | "ctrl+cursor right" | insert prompt | |
| 50 | lineStart | "cmd+cursor left" ctrl+a | (empty) | insert prompt | |
| 51 | lineEnd | "cmd+cursor right" ctrl+e | (empty) | insert prompt | |
| 52 | documentStart | "cmd+cursor up" | ctrl+home | insert | |
| 53 | documentEnd | "cmd+cursor down" | ctrl+end | insert | |
| 54 | undo | cmd+z | ctrl+z | insert prompt | |
| 55 | redo | cmd+shift+z | ctrl+shift+z ctrl+y | insert prompt | |

**Amendment (2026-12-22, audit F43):** the `windows` cell of row 44 is `cmd+v ctrl+shift+v`. On Windows `cmd` is `ctrl`, and `ctrl+v` in `visual` belongs to `visualBlock` (row 19). Without the second key, a paste over a selection has no key.
**Inventory:** API row 8. Pattern row 7. Names rows 2, 3, 4. Synthesis rows 3, 4. Extend row 3. Absence row 1.
**Validation:** Rows 14, 16, 18 and 20 are the new prefix rows, and row 19 has no `terminal`. All other rows come verbatim from `gui_basics.md:505-821` and `jam_TextEditor.cpp:284-311`. The 13 commands with an empty key on both platforms have no row, because `appendKeyTokens` makes no binding from an empty value (`jam_CommandManager.cpp:89-102`). Read the generated arrays: 55 values each, quotes escaped, the prefix key equal to the old value.

### Step 9: `TextEditor::getDefaultKeys` reads only the table
**Scope:** `jam/jam_gui_basics/widgets/jam_TextEditor.cpp:265-320`
**Action:** Delete the first loop, the `additionalKeys` tuple and its loop. Write one loop from `0` to `map::textEditorCommands.capacity`. Each pass appends one row: the type is `commandId->get (map::textEditorCommands[index])`, and `value`, `mode` and `layer` come from `textEditorKeys`, `textEditorModes` and `textEditorLayers`.
**Inventory:** API row 8. Synthesis row 4.
**Validation:** No `#if JAM_MAC` and no key text remain in the function. The five users (`TextEditor.cpp:54`, `TerminalView.cpp:121`, `EVEView.cpp:754`, `ENDView.cpp:40`, `CastModel.cpp:43`) get the same row shape.

### Step 10: `CommandManager` merges default keys and config keys
**Scope:** `jam/jam_gui_basics/commands/jam_CommandManager.h`, `.cpp`
**Action:**
1. Extract the layer read of `appendKeyTokens` (`:86-87`) to `static String getKeyLayer (const Properties& row)`. `appendKeyTokens` uses it.
2. Move `getRemainingDefaultKey` from `jam_TerminalView.cpp:82-112` to this file, as `static Properties getRemainingDefaultKey (const Properties& defaultKey, const Properties& configKeys)`. It gives:
   - a copy of the default row, when no config row has its name, or the config row has another layer;
   - no row, when the config row has an empty mode;
   - a copy with only the modes that the config row does not name, when modes remain;
   - no row, when no mode remains.
3. Add the public overload `void setKeyPresses (const Properties& defaultKeys, const Properties& configKeys, const Bimap<int>& modes)`. It builds one `Properties` of the type `defaultKeys.getType()`: a copy of each config row first, then the remaining default rows. It then calls the present overload.
4. Add the public static function `void removeLayer (Properties& keys, const Identifier& layer)`. It walks the children from the last index to the first. It removes each row whose `getKeyLayer` is the tag of `layer`, and each row whose type names `layer`.

**Inventory:** API rows 9, 10. Pattern row 8. Names rows 5, 6, 7, 8. Synthesis row 7. Extend row 2.
**Validation:** Names compare in their `toType` form, as `TerminalView.cpp:124` does. An invalid `configKeys` gives all default rows. The config rows come first, because `getKey` gives the first match: a config row then wins over a default row of another command on the same key. The present overload stays for `TextEditor.cpp:54`, END and cast. The `sequenceTimeout` config row passes through, because it is read by name (`.cpp:340`).

### Step 11: `TerminalView` uses the merge of its owner
**Scope:** `jam/jam_tui/view/jam_TerminalView.cpp:82-142`
**Action:** Delete `getRemainingDefaultKey`. `setKeys` becomes one call: `commandManager->setKeyPresses (TextEditor::getDefaultKeys(), getProperties().getChildWithName (Identifier::toType (Id::keys)), *editorMode)`.
**Inventory:** API row 9. Extend row 2.
**Validation:** TIT keeps its merge per mode. The layer is now part of the merge.

### Step 12: `EVEView` uses the merge, and END owns the full prefix layer
**Scope:** `eve/Source/EVEView.cpp:752-770,806-827`
**Action:**
1. `getViewDefaultKeys`: delete the `isEND()` block. The function gives all default rows.
2. `addCommands`: delete the local `keys` tree and both loops. Make `defaultKeys` from `getViewDefaultKeys()` and `configKeys` as a copy of `config`. When `jam::PluginHostType().isEND()`, call `jam::CommandManager::removeLayer` with `Id::prefix` on both. Then call `commandManager->setKeyPresses (defaultKeys, configKeys, *editorMode)` at the position of the present call.

**Amendment (2026-12-22, audit F33, F39 and F44):** `getViewDefaultKeys` is deleted. Its four rows (`open`, `list down`, `list up`, `default mode`) are rows of `## keys` in `default-eve.md`, and `addCommands` takes the defaults from `jam::TextEditor::getDefaultKeys()`. The copy of the config is made only under END, where `removeLayer` changes it.

**Inventory:** API row 9. Pattern row 8. Names row 8.
**Validation:** Outside END the prefix rows stay. Under END no `prefix` key and no prefix-layer row stays, from the defaults or from `display.md`. `end/SPEC.md:320-328`: *"when EVE (with its TextEditor) hosted in END, it SHOULD NOT register any keyboard shortcut for any state-command"*.

### Step 13: `display.md` lists the prefix rows, and the user overrides them
**Scope:** `eve/Source/layout/default-eve.md:37-95`
**Action:**
1. Add the column `layer` between `mode` and `description` of `## keys`. All present rows have an empty cell.
2. Add five rows, type `string`, before the `sequence timeout` row:
   - `prefix`, value `` \` ``, mode `terminal`, no layer: enter the prefix layer; press it twice to send it to the shell.
   - `normal`, value `escape`, mode `terminal`, layer `prefix`: enter normal mode.
   - `visual character`, value `v`, mode `terminal`, layer `prefix`: enter visual mode.
   - `visual line`, value `V`, mode `terminal`, layer `prefix`: enter visual line mode.
   - `visual block`, value `ctrl+v`, mode `terminal`, layer `prefix`: enter visual block mode.
3. Change the text at `:39-45`: a row replaces the default row of its command name in the same mode and layer; an empty mode is every mode; a row with the layer `prefix` works after the prefix key; under END, END owns the prefix layer.
4. Do not change the front-matter version. `SPEC.md:1200`: agents never change a version.

**Amendment (2026-12-22, audit F33 and F41):** `## keys` also has the four rows of EVE's own commands. The text of the section names the two other keys of the terminal mode, paste and newline.

**Inventory:** Pattern row 9. Synthesis rows 5, 6.
**Validation:** ARCHITECT: *"this is default, generated with table to config, that user can override"*. The validator accepts a user row only when `default-eve.md` has its key, so the five rows make the override possible. This is the form of `end/Source/config/keys.md:79-85`. Example that must work: the user changes the `visual block` value to `b`; prefix then `b` enters V-BLOCK, and row 19 stays. One command has one config row, so one row overrides one set of modes in one layer.

### Step 14: Documents
**Scope:** `eve/SPEC.md`, `eve/PLAN-eve-juce-free.md`. CONDUCTOR writes them.
**Action:**
1. `SPEC.md:591-604`: the prefix key then `escape` enters NORMAL. Add ARCHITECT's words of this plan. The quote *"` + ], TERMINAL modal mode is TextEditor NORMAL"* is superseded for the key.
2. `SPEC.md:605-610`: `ctrl+v` enters V-BLOCK from NORMAL and VISUAL. From TERMINAL it is the prefix key then `ctrl+v`, so a program in the terminal receives `ctrl+v`. The quote *"Enter V-BLOCK"* is superseded.
3. `SPEC.md:1134-1137`: update the TERMINAL column of the four rows.
4. `SPEC.md:1162-1177`: the override rule is per mode and layer, and a config row wins on the same key; `escape` replaces `]`; `display.md` lists the five prefix rows; the hosted EVE drops the prefix key and all prefix-layer rows.
5. `SPEC.md:1082-1085`: the copy of the state runs on the message thread; the wrapper moves a host call there.
6. `PLAN-eve-juce-free.md:314-321,370`: add an amendment. The save is not a lock-free call from any thread; it runs on the message thread.

**Inventory:** none.
**Validation:** Each changed line agrees with the code of Steps 1 to 13.

## Tests

| Test | Expected result | Step |
|---|---|---|
| `nvim` in EVE, `ctrl+v` | nvim enters its own V-BLOCK | 8, 9 |
| Shell, prefix then `escape`, `v`, `V`, `ctrl+v` | NORMAL, VISUAL, V-LINE, V-BLOCK | 8–12 |
| Shell, prefix two times | One prefix character in the shell | 8 |
| NORMAL, then `v`, `V`, `ctrl+v`, `y` | No change from today | 8, 9 |
| `display.md` row `visual block`, value `b` | Prefix then `b` enters V-BLOCK; `ctrl+v` in NORMAL still works | 10, 12, 13 |
| Launch, read the log | No ImageIO error | 6 |
| Save and load a session in a DAW and in standalone | Same state | 2, 3, 4 |
| Windows: paste a large text into a program that reads slowly | All bytes arrive with no more keys | 7 |

ARCHITECT runs these after the implementation. The Doxygen pass after the audit covers the changed blocks: `MessageManager`, `PluginWrapper`, `AudioModel` (`.h:272-313,331-334,432-441`), `AaxWrapper`, `CommandManager`, `EVEView`, `Session::handleAsyncUpdate`, and the documentation text of the tables `textEditorKeys` and `TextEditorCommandId`.

## BLESSED Alignment
- **B — Bound:** One thread owns the state tree. The wrapper is the one boundary. Each AAX thread owns its block.
- **L — Lean:** One loop replaces two loops, a tuple and a platform branch. One merge replaces two.
- **E — Explicit:** `callAsync` and `callSync` tell the caller when a function cannot run at the time of the call. Risk 4 gives the two limits that stay.
- **S — SSOT:** One table holds all default bindings. One function holds the merge.
- **S — Stateless:** `pendingSetStateNotification` and `stateLock` are gone.
- **E — Encapsulation:** `CommandManager` owns the merge. jam holds no EVE or END rule. No key logic is in the `TextEditor` code.
- **D — Deterministic:** The save is one read of the tree on its thread. The size and the bytes of an AAX chunk come from one save.

## Risks / Open Questions

Decided by the approval of this plan:

1. **AAX (Step 5)** is not in ARCHITECT's words [1], [2] and [3]. The approval of this plan put it in scope. The pre-plan audit added the two chunk overrides, because the state chunk does not reach the host without them.
2. **`display.md` version.** The disk copy `~/.config/end/eve/display.md` has no `layer` column and has the version `0.0.1`. The header check rejects the complete file (`jam_ConfigValidator.cpp:368-385`, `jam_PluginEditorLayout.cpp:729-766`). EVE then uses the defaults of all tables, also `display`, `open with`, `settings` and `window`, and shows a message. This stays until ARCHITECT increases the version in `default-eve.md` or deletes the disk copy.

Facts, no decision:

3. **Under END**, `ctrl+v` in TERMINAL reaches the program. END's own `keys.md` holds the prefix layer (`]` for NORMAL), and it has no VISUAL rows. `ENDView::getKeys` (`end/Source/ui/ENDView.cpp:37-53`) also appends the three new visual prefix rows of jam. END is not in this scope.
4. **Limits of `callSync`.** A host that saves from another thread while its message thread waits can deadlock. This is the documented limit in JUCE (`juce_MessageManager.h:138-140`). A quit that comes after the queue add also leaves the caller in wait, until the manager is deleted.

## Pre-plan Audit

One @Auditor reviewed this file after ARCHITECT's approval and before Step 1. CONDUCTOR read each cited source.

| Finding | Result |
|---|---|
| F1: the validator rejects a user row for a text editor command | Corrected, Step 13: five rows in `default-eve.md`, the form of END. The `any` row of the finding is rejected: a wrong command name would give no message |
| F1, second effect: config prefix rows reach the hosted EVE | Corrected, Steps 10 and 12: `removeLayer` on both trees |
| F2: no `<future>` include | Corrected, Step 2 |
| F3: `callSync` with no instance waits on its own queue | Corrected, Step 2 |
| F4: a quit after the queue add | Corrected text, Risk 4 |
| F5: a config key loses to a default key | Corrected, Step 10: config rows first |
| F6: the header check rejects the complete file | Corrected text, Risk 2 |
| F7: the host never asks for the AAX state chunk | Corrected, Step 5 |
| F8: a failed save looks like a good save | Rejected. `createPluginFilterOfType` makes the manager before the wrapper (`jam_PluginWrapper.cpp:5-14`), and `callSync` asserts at its owner. A second check in each format doubts that invariant (MANIFESTO **D**) |
| F9: the documentation text of the tables becomes false | Already in the plan: the pass after the audit writes it (section Tests) |
| F10: the text does not name the commands | Corrected by the rows of Step 13 |
| F11: SPEC quote and END text | Corrected, Step 14. `end/ARCHITECTURE.md:801,859-863` and `end/SPEC.md:323-325` are END files, and END is not in this scope |
| F12: END receives the visual rows | Corrected text, Risk 3 |
| F13: an interrupted write does not repeat | Corrected, Step 7 |
| F14: `indefiniteWaitMs`, type of the merged tree | Corrected, Steps 2 and 10 |
| Open point: `refreshEvaluationStatus` with no `ParameterManager` | Corrected, Step 4 |
