# PLAN: EVE JUCE-Free Cutover

**RFC:** none — objective from ARCHITECT prompt and `~/Documents/Poems/dev/jam/PLAN-jam-clean-room-juce.md` (Stage 8, Steps 45–46)
**Date:** 2026-12-20
**BLESSED Compliance:** verified

## Overview

This plan removes every JUCE dependency from `eve` and its `cygwinPTY` Windows helper.
All manifests, CMake templates, and C++ sources move to clean-room JAM modules and `jam.cast`.
The cutover preserves saved JUCE DAW sessions, drains `DEBT-20261210T105612` in `eve`, and removes `MessageManagerLock` from state saves.

### Origin

- **Grand Scheme stage:** Stage 8 (`eve`), Steps 45 and 46 (`jam/PLAN-jam-clean-room-juce.md:1428-1446`, `jam/TODO-jam-clean-room-juce.md:196-200,268`).
- **Prerequisite status:** Block 1 Parts A–K and Block 2 (`jam` Sprints 220–221) exist on macOS.
- **Manifest alias ordering:** Stage 6 Step 36.1 has not run (`jam/TODO-jam-clean-room-juce.md:188`). Keep `@user-module`, `userModulePath`, and `CAST_USER_MODULE_PATH` (`jam/cast/jam.cast:39,44,358,405,558,560`).
- **Table P rows:** P1 (`jam::Array`), P2 (`jam::Owner`), P3 (`jam::HashMap`, `jam::HashSet`), P5 (`jam::Bimap`), P6 (`jam::Function::Map`, `jam::FixedSizeFunction`), P9 (`jam::SharedInstance`), P10 (`jam::MemoryBlock`, `jam::Span`, `std::string_view`), P11 (`jam::FIFO`, `jam::ByteFIFO`, `jam::Parameters`), P12 (`jam::SerialContext`, `jam::WaitableEvent`, `jam::CriticalSection`), P13 (`jam::String`, `jam::Strings`, `jam::Identifier`, `jam::UnicodeProperty`, `jam::Codec::Utf8`, `jam::Codec::Base64`).
- **Table T rows:** T1 (`getStateInformation() const` value return), T3 (`std::unique_ptr` from `createEditor()` and `createPluginFilter()`), T4 (reference `AudioIODeviceCallback&` and `AudioIODevice&`), T7 (delete dead ARA and `JucePlugin_*` branches), T9 (`jam::Properties` and `jam::PropertiesFile`).
- **Table D and R rows:** Table D audio-thread contract on `EVEProcessor::processBlock`; Table R rows R13 (`AudioIODevice` references), R16/R18 (`Model::flush()` private, `DEBT-20261210T105612`), R20 (header hygiene), R21 (`FixedSizeFunction`).

### Difference

1. **Current JUCE surface in `eve` and `cygwinPTY`:**
   - Build manifests in `eve/` and `eve/cygwinPTY/` still call `juce.cast`, `juce_add_plugin`, `juce_add_console_app`, `juce_add_binary_data`, and `JuceHeader.h`.
   - `eve/project-info.md` still lists `jam_plugin_bootstrap` (`:341`), `## juce module` (`:362`), and 11 `JUCE_*` macro rows (`:415-462`).
   - `eve/project-info.md:425` defines `JAM_USE_CUSTOM_STANDALONE_APP=1`, whereas `jam_AudioStandaloneApp.cpp:141` checks `JAM_USE_CUSTOM_PLUGIN_STANDALONE_APP`.
   - `eve/Source/` contains 187 `juce::` lines across 10 files.
   - `eve/cygwinPTY/Source/` uses JUCE types plus `std::function<void()>` (`Main.cpp:33,42`) and `std::vector<const char*>` (`Session.cpp:76`).
   - `eve/Source/TerminalMemoryTTY.cpp:40-43` omits an opening `{` inside `#if JAM_USING_PROFILER`.
   - `eve/Source/EVETerminalProcessor.cpp:435,642,646,670,711,715` passes codepoint count `.length()` instead of UTF-8 byte count `.size()`.
2. **Clean-room JAM capabilities ready in Layer 1:**
   - `jam_plugin_client` supplies `PluginMetadata`, `PluginFactory`, format wrappers, and `AudioStandaloneApp`.
   - `jam_audio_processors` supplies `AudioProcessor`, `AudioProcessorEditor`, `PluginEditor`, and `AudioModel`.
   - `jam_audio_devices` supplies reference-based `AudioIODeviceCallback` and `VirtualDevice`.
   - `jam_data_structures` supplies `Properties`, `Parameters`, `Model`, and `PropertiesFile`.
   - `jam_gui_basics` supplies `StyleSheet` (already wired in `EVEView.cpp:181-190`), `Window`, `ComponentBoundsConstrainer`, `FileDragAndDropTarget`, `CommandTarget`, `CommandManager`, `PopupMenu`, and `SystemClipboard`.
   - `jam_events` and `jam_core` supply `ApplicationBase`, `MessageManager`, `AsyncUpdater`, `File`, `MemoryMappedFile`, `ZipFile`, `DynamicLibrary`, `URL`, and codecs.
3. **Framework gap requiring Layer 5 extension (`jam/` Gap Rule):**
   - `jam::AudioProcessor::getStateInformation() const` (`jam_AudioProcessor.h:436`) is `const`.
   - `EVEProcessor` owns `jam::AudioModel model` (`EVEProcessor.h:144`) and `jam::Model terminalModel` (`EVETerminalProcessor.h:373`).
   - Both `jam::Model::copyState()` (`jam_Model.h:47`) and `jam::AudioModel::copyState()` (`jam_AudioModel.h:226`) are non-`const` mutating flushes.
   - Step 1 adds `const` state snapshot methods in `jam_data_structures` and `jam_audio_processors` (ARCHITECT scope ruling: `"Ok"`, 2026-12-21).

### Fresh Reads

- **Contract:** `CAROL.md:1-380`, `MANIFESTO.md:1-415`, `CODING.md:1-715`, `NAMES.md:1-395`, `output-styles.md:1-125`.
- **Grand Scheme & Playbook:** `jam/PLAN-jam-clean-room-juce.md:100-190,1396-1525`, `jam/TODO-jam-clean-room-juce.md:145-275`, `~/.carol/playbook/jam.md`, `jam/index.md` (targeted excerpts).
- **Build & Sibling Exemplars:** `jam/cast/jam.cast:1-589`, `jam/cast/code.cast:180-670`, `archetype/plugin/init.cast:1-260,420-1060`, `archetype/plugin/cast/cmake.cast:1-330`, `cast/test/bundle/{project-info.md,cast/spell.md}`, `tit/Source/TITView.h:70-110`, `tit/{project-info.md,cast/spell.md}`, `/Library/Audio/Plug-Ins/VST3/EVE.vst3/Contents/Resources/moduleinfo.json:1-46`, `/Library/Audio/Plug-Ins/Components/EVE.component/Contents/Info.plist:1-55`.
- **JAM Owners:** `jam_core/files/{jam_File.h:1-1421,jam_MemoryMappedFile.h:1-60}`, `jam_core/text/{jam_String.h:1-360,jam_Strings.h:240-410,jam_Strings.cpp:1-120}`, `jam_events/messages/jam_ApplicationBase.h:1-65`, `jam_data_structures/model/{jam_Model.h:1-95,jam_Model.cpp:1-90,jam_Parameters.h:1-210,jam_Parameters.cpp:120-365}`, `jam_gui_basics/{jam_gui_basics.h:1-60,windows/jam_Window.h:1-282,windows/jam_Window.cpp:1-666,commands/jam_CommandTarget.h:1-144,commands/jam_CommandManager.h:1-295,widgets/jam_TextEditor.h:1-165,250-420,620-740,native/jam_ComponentPeer_mac.mm:230-310,750-840}`, `jam_terminal/tty/jam_TerminalTTY.h:1-90`, `jam_audio_formats/jam_audio_formats.h:1-40`, `jam_audio_processors/{jam_audio_processors.h:1-112,processors/jam_AudioProcessor.h:210-255,420-470,processors/jam_AudioProcessorEditor.h:1-150,utilities/jam_AudioModel.h:180-618,utilities/jam_AudioModel.cpp:1-130,235-315,view/jam_PluginEditor.h:145-275}`, `jam_plugin_client/{jam_plugin_client.h:1-65,shared/jam_PluginMetadata.h:1-85,vst3/jam_Vst3Wrapper.cpp:1-90,au/jam_AudioUnitWrapper.h:1-90,standalone/jam_AudioStandaloneApp.cpp:1-143}`.
- **Project Targets:** `eve/DEBT.md:1-25`, `eve/docs/xml/index.xml` (`ling_*` fails on frozen `eve` per Ruling 25), `eve/project-info.md:1-503`, `eve/cast/{spell.md:1-160,cmake.cast:1-636,source.cast:1-6,files.md:1-55,identifiers.md:110-144}`, `eve/Source/{ShellIntegration.h:1-114,ShellIntegration.cpp:1-191,TerminalMemoryTTY.h:1-110,TerminalMemoryTTY.cpp:1-113,EVETerminalProcessor.h:1-402,EVETerminalProcessor.cpp:1-830,EVEProcessor.h:1-166,EVEProcessor.cpp:1-287,EVEView.h:1-472,EVEView.cpp:1-1123,EVEStandaloneApp.h:1-48,EVEStandaloneApp.cpp:1-107}`, `eve/cygwinPTY/{project-info.md:1-250,cast/spell.md:1-58,cast/cmake.cast:1-257,Source/Main.cpp:1-50,Source/Runtime.h:1-82,Source/Runtime.cpp:1-42,Source/Session.h:1-144,Source/Session.cpp:1-236}`.

## Framework Inventory

### 1. API

| Need | Module | API | Source | Step |
|---|---|---|---|---|
| Plugin CMake build, format targets, binary assets, Vulkan shaders, app bundle | `jam/cast` | `@jam:module`, `@jam:module-link`, `@jam:source-flag`, `@jam:module-libraries`, `@jam:module-library`, `@jam:plugin-shared`, `@jam:framework-header`, `@jam:plugin`, `@jam:bundle`, `@jam:console-app`, `@jam:vulkan-sdk`, `@jam:vulkan-shaders`, `@jam:binary-data` | `jam/cast/jam.cast:1-589` | Steps 2, 4 |
| Generated plugin descriptor, VST3 `moduleinfo.json`, AU/App `Info.plist`, `.rc` | `jam/cast` | `@code:plugin-metadata`, `@code:vst3-module-info`, `@code:[xml]property-list`, `@code:au-components`, `@code:version-resource` | `jam/cast/code.cast:489-524,585-670` | Step 4 |
| Preprocessor stringification, assertions, platform and copy macros | `jam_core` | `JAM_STRINGIFY`, `JAM_DECLARE_NON_COPYABLE`, `EXPECT`, `JAM_WINDOWS`, `JAM_DEBUG` | `jam_core/system/jam_PlatformDefs.h:43` | Steps 3, 4, 5, 6, 7, 8, 9 |
| Filesystem paths, special folders, atomic replace/append, memory-mapped read | `jam_core` | `jam::File`, `File::getUserHomeDirectory()`, `File::getOrCreateDirectory()`, `File::getCurrentWorkingDirectory()`, `File::isAbsolutePath()`, `File::replaceWithData (Span<const uint8_t>)`, `File::replaceWithText()`, `File::appendText()`, `jam::MemoryMappedFile` (`AccessMode::readOnly`) | `jam_core/files/jam_File.h:37,563,733,1143,1155,1176,1213,1312`, `jam_MemoryMappedFile.h:16-34` | Steps 3, 5, 6, 8, 9 |
| Archive extraction, streams, byte order, dynamic library, URL, environment | `jam_core` | `jam::ZipFile`, `jam::MemoryInputStream`, `jam::MemoryOutputStream`, `jam::MemoryBlock`, `jam::ByteOrder`, `jam::DynamicLibrary`, `jam::URL`, `jam::SystemStats::getEnvironmentVariable`, `jam::RelativeTime::seconds` | `jam_core/zip/jam_ZipFile.h:32`, `jam_core/threads/jam_DynamicLibrary.h:49,61`, `jam_core/network/jam_URL.h:30-32` | Steps 3, 5, 6, 7, 8 |
| Owned UTF-8 strings, string lists, codecs, Unicode properties, containers | `jam_core` | `jam::String`, `jam::Strings`, `jam::Codec::Utf8`, `jam::Codec::Base64`, `jam::UnicodeProperty::isLetter`, `jam::Array`, `jam::HashMap`, `jam::HashSet`, `jam::FixedSizeFunction` | `jam_core/text/jam_String.h:49-360`, `jam_Strings.h:240-410`, `jam_core/containers/jam_Array.h:11-46`, `jam_HashMap.h:814-838` | Steps 3, 5, 6, 8, 9 |
| App lifecycle, message loop, async dispatch, timers | `jam_events` | `jam::ApplicationBase`, `START_JAM_APPLICATION`, `jam::MessageManager`, `jam::AsyncUpdater`, `jam::Timer`, `jam::DeletedAtShutdown` | `jam_events/messages/jam_ApplicationBase.h:22-95`, `jam_MessageManager.h:30-140` | Steps 3, 6, 9 |
| State tree, lock-free parameter table, persistent settings file | `jam_data_structures` | `jam::Properties`, `jam::Parameters`, `jam::Parameters::load<bool>()`, `jam::Model`, `jam::PropertiesFile` | `jam_data_structures/model/jam_Parameters.h:30-133`, `jam_Model.h:32-71`, `app_properties/jam_PropertiesFile.h:35-140` | Steps 1, 6, 7, 9 |
| Desktop window, resize constrainer, drag-and-drop, commands, popup menu, clipboard | `jam_gui_basics` | `jam::Window`, `Window::setConstrainer()`, `jam::ComponentBoundsConstrainer`, `jam::FileDragAndDropTarget`, `jam::CommandTarget`, `jam::CommandInfo`, `jam::CommandManager`, `jam::StandardCommandIDs::quit`, `jam::PopupMenu`, `jam::showWithOptionalCallback`, `jam::SystemClipboard` | `jam_gui_basics/windows/jam_Window.h:47-185`, `commands/jam_CommandTarget.h:15-133`, `commands/jam_CommandManager.h:193-208` | Steps 6, 8, 9 |
| Virtual audio clock callback contract | `jam_audio_devices` | `jam::AudioIODeviceCallback`, `jam::AudioIODeviceCallbackContext`, `jam::AudioIODevice`, `jam::VirtualDevice` | `jam_audio_devices/audio_io/jam_AudioIODevice.h:35-120` | Step 6 |
| Audio buffers, channel sets, denormal guard | `jam_audio_basics` | `jam::AudioBuffer`, `jam::MidiBuffer`, `jam::AudioChannelSet`, `jam::ScopedNoDenormals` | `jam_audio_basics/buffers/jam_AudioBuffer.h`, `jam_AudioChannelSet.h` | Step 7 |
| Plugin processor, editor, audio model, plugin factory | `jam_audio_processors`, `jam_plugin_client` | `jam::AudioProcessor`, `jam::AudioProcessor::ChangeDetails`, `jam::AudioProcessorEditor`, `jam::PluginEditor`, `jam::AudioModel`, `jam::createPluginFilterOfType`, `createPluginFilter()` | `jam_audio_processors/processors/jam_AudioProcessor.h:216-229,420-470`, `jam_AudioProcessorEditor.h:29-148`, `view/jam_PluginEditor.h:145-275`, `jam_plugin_client/standalone/jam_AudioStandaloneApp.cpp:131,141` | Steps 1, 7, 8, 9 |

### 2. Pattern usage

| Pattern | Exemplar | Use sites | Step |
|---|---|---|---|
| Pure-JAM plugin `project-info.md`, `spell.md`, and `cmake.cast` wiring | `archetype/plugin/init.cast:44-89,611-1060`, `archetype/plugin/cast/cmake.cast:47-230` | `eve/project-info.md`, `eve/cast/spell.md`, `eve/cast/cmake.cast` | Step 4 |
| Pure-JAM macOS/Windows `.app` bundle icon and `Info.plist` generation | `cast/test/bundle/project-info.md:28-61,89-94`, `jam/cast/jam.cast:206-276` | `eve/project-info.md`, `eve/cast/spell.md`, `eve/cast/cmake.cast` (`EVE_Standalone`) | Step 4 |
| `jam::CommandTarget` four-method contract on a top-level view | `tit/Source/TITView.h:78-98`, `jam_audio_processors/view/jam_PluginEditor.h:159-176` | `eve/Source/EVEView.{h,cpp}` | Step 8 |
| Direct `jam::Component` content inside `jam::Window` with external `ComponentBoundsConstrainer` | `jam_gui_basics/windows/jam_Window.h:74,178`, `jam_Window.cpp:520-528` | `eve/Source/EVEStandaloneApp.{h,cpp}` | Step 9 |
| Reference-based `AudioIODeviceCallback` and `VirtualDevice::start (*this)` | `jam/PLAN-jam-clean-room-juce.md:1448-1458` (Step 46.1) | `eve/Source/EVETerminalProcessor.{h,cpp}` | Step 6 |
| Explicit `jam::MessageManager` init and teardown on a custom entry thread | `jam_events/messages/jam_ApplicationBase.cpp:56-83` | `eve/cygwinPTY/Source/Main.cpp` | Step 3 |
| Lock-free `Parameters::load<bool>` read on UI/vblank path without `Model::flush()` | `jam_data_structures/model/jam_Parameters.h:115-120`, `jam/PLAN-jam-clean-room-juce.md:1433` | `eve/Source/EVETerminalProcessor.cpp:381` | Step 6 |

### 3. Names

| Family | Members | Intent | Step |
|---|---|---|---|
| `set*` target-writing verb family (`NAMES.md` Rule 1) | `Properties::setValuesFrom` (`EVETerminalProcessor.cpp:58`), `Parameters::setFromProperty` (`jam_Parameters.h:130`), `Parameters::setValuesOnto` (`jam_Parameters.h`) | Writes parameter slot values onto a target `Properties` tree without taking a callable | Step 1 |
| `copyState` const snapshot getter family (`NAMES.md` Rule 1, `CODING.md`) | `Model::copyState() const` (`jam_Model.h:47`), `AudioModel::copyState() const` (`jam_AudioModel.h:226`) | Returns an owned `Properties` snapshot without mutating model state | Steps 1, 7 |
| `get*` const/non-const accessor pair (`NAMES.md` Rule 5) | `EVETerminalProcessor::getModel() [const] noexcept` (`EVETerminalProcessor.h:56-57`), `ParameterAdapter::getParameter() [const] noexcept`, `ParameterAdapter::getRawValue() [const] noexcept` (`jam_AudioModel.h:570-571`) | Exposes read/write and read-only access without inventing foreign names (`NAMES.md` Rule -1) | Steps 1, 6, 7 |
| `CommandTarget` query and dispatch family | `getNextCommandTarget()`, `getAllCommands() const`, `getCommandInfo (CommandID) const`, `perform (const InvocationInfo&)` (`jam_CommandTarget.h:84-104`) | Uniform command chain traversal and metadata lookup across JAM views | Step 8 |
| `File` creation and replacement family | `File::getUserHomeDirectory()`, `File::getOrCreateDirectory()`, `File::replaceWithData()`, `File::replaceWithText()`, `File::appendText()` (`jam_File.h:37,563,1143-1176`) | Explicit filesystem queries and atomic writes returning `jam::Result` | Steps 5, 8, 9 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "Use the framework API fully." (`CODING.md`) | Replace `std::vector` and `std::function` with `jam::Array` (P1) and `jam::FixedSizeFunction` (P6); replace `juce::StringPairArray` with `jam::HashMap<jam::String, jam::String>` (P3). | `jam_gui_basics/widgets/jam_TextEditor.h:260,398` |
| "String ownership boundary (JAM projects)." (`CODING.md`) | Hold owned text in `jam::String` and `jam::Strings`, pass borrowed text as `std::string_view`, pass UTF-8 byte counts via `.size()`, and delete every `.toJuceString()` / `toJuceStringArray()` / `fromJuceStringArray()` bridge. | `jam_core/text/jam_String.h:26-28,96-110` |
| "No out-parameters. Return the value. A getter is `const` and takes no out-parameter." (`CODING.md`, T1) | `EVEProcessor::getStateInformation() const` returns `jam::MemoryBlock` by value using `const` `Model::copyState()` and `AudioModel::copyState()`. | `jam_audio_processors/processors/jam_AudioProcessor.h:436` |
| "Pass ownership with `std::unique_ptr`" & "No non-owning naked pointers as members." (`CODING.md`, T3, T4) | `createEditor()` returns `std::unique_ptr<jam::AudioProcessorEditor>`, `createPluginFilter()` returns `std::unique_ptr<jam::AudioProcessor>`, and `AudioIODevice::start` / `audioDeviceAboutToStart` take references. | `jam_audio_processors/processors/jam_AudioProcessor.h:388`, `jam/PLAN-jam-clean-room-juce.md:1451-1452` |
| "Use `.at()` for container access where the container provides it" (`CODING.md`) | Index `jam::Strings`, `jam::Array`, and `std::array` through `.at()` instead of unchecked `[]`. | `jam_gui_basics/windows/jam_Window.cpp:90-92,305-313` |
| "`apply` takes a callable; a write is `set`." (`CODING.md`, `NAMES.md` Rule 1) | Name the `Parameters` snapshot writer `setValuesOnto (Properties& root) const` because it writes onto `root` and takes no callable. | `NAMES.md:148-165` |
| "Use `Logger::write` for structured diagnostics, `LOG` for debug-only output, and `EXPECT` for assertions." (`CODING.md`) | Replace every `jassert` and raw `<cassert>` `assert` in `ShellIntegration.cpp` and `cygwinPTY/Source/*` with `EXPECT`. | `eve/Source/EVEProcessor.cpp:29,222` |

### 5. Extend / Extract

| Need | Owner Module | Existing Abstraction | Proposed Extension / Extraction | Step |
|---|---|---|---|---|
| Non-mutating `const` snapshot of `Parameters` and `Model` for `AudioProcessor::getStateInformation() const` | `jam_data_structures` | `jam::Parameters::flush` (`jam_Parameters.h:135`, `jam_Parameters.cpp:289-320`) and `jam::Model::copyState` (`jam_Model.h:47`, `jam_Model.cpp:52-56`) | Add `void Parameters::setValuesOnto (Properties& root) const;` resolving `targetGroup` via `slot.group == root.getType() ? root : Properties::findChildWithName (root, slot.group)` and writing `getPropertyValue (slotIndex)` without clearing `treeDirty`; change `Model::copyState()` to `Properties Model::copyState() const` cloning `auto copy (properties.createCopy())` and calling `parameters.setValuesOnto (copy)`. | Step 1 |
| Non-mutating `const` snapshot of `AudioModel` for `AudioProcessor::getStateInformation() const` | `jam_audio_processors` | `jam::AudioModel::copyState` (`jam_AudioModel.h:226`, `jam_AudioModel.cpp:255-260`) and `ParameterAdapter::getParameter` / `getRawValue` (`jam_AudioModel.h:570-571`) | Mark `CriticalSection stateLock` `mutable` (`jam_AudioModel.h:606`), add `const` overloads for `ParameterAdapter::getParameter()` and `ParameterAdapter::getRawValue()`, and change `AudioModel::copyState()` to `Properties AudioModel::copyState() const` cloning `auto copy (properties.createCopy())` under `stateLock` and writing each adapter's atomic `getRawValue().load()` onto `<PARAM>` and `<PAGE>` `Id::value` children without mutating `this->properties`. | Step 1 |

**Amendment (2026-12-22, audit F20):** `AudioModel` has no `stateLock`. `jam::Properties` is message thread only, so `copyState()` and `replaceState()` run on the message thread and take no lock. This amendment also governs the `stateLock` text of the Thread Table and of Step 1, items 7 and 9.

### 6. Absence

| Need | Query | Result |
|---|---|---|
| Project-local hand-rolled framework fallback | Targeted `saw_read` excerpts across `jam/index.md`, `jam_core`, `jam_events`, `jam_data_structures`, `jam_gui_basics`, `jam_terminal`, `jam_audio_devices`, `jam_audio_processors`, and `jam_plugin_client` | Zero unproven absences. Layer 1 APIs and the two Layer 5 extensions in Step 1 cover every `eve` and `cygwinPTY` need. |

### Type Table

| JUCE type (`file:line`) | JAM type | JAM file | Module | Members | Contract rows | Failure result | Users |
|---|---|---|---|---|---|---|---|
| `juce::AudioProcessor` (`EVEProcessor.h:5`, `EVETerminalProcessor.h:46,367`, `EVEView.h:39`, `EVEStandaloneApp.h:42`) | `jam::AudioProcessor` | `jam_audio_processors/processors/jam_AudioProcessor.h` | `jam_audio_processors` | `prepareToPlay`, `releaseResources`, `processBlock`, `createEditor`, `getStateInformation() const`, `setStateInformation`, `ChangeDetails`, `WrapperType` | T1, T3, T7, D | Compile failure on virtual override mismatch | `EVEProcessor`, `EVETerminalProcessor`, `EVEView`, `EVEStandaloneApp` |
| `juce::AudioProcessorARAExtension` (`EVEProcessor.h:7`) | Deleted | — | — | Dead `#if JucePlugin_Enable_ARA` branch removed | T7 | Compile failure if ARA symbol remains | `EVEProcessor` |
| `juce::AudioProcessorEditor` (`EVEProcessor.h:97`, `EVEStandaloneApp.h:31`) | `jam::AudioProcessorEditor` | `jam_audio_processors/processors/jam_AudioProcessorEditor.h` | `jam_audio_processors` | `setResizable`, `setResizeLimits`, `setScaleFactor` | T3 | Compile failure on raw-pointer return | `EVEProcessor`, `EVEStandaloneApp` |
| `juce::AudioBuffer<SampleType>`, `juce::MidiBuffer`, `juce::AudioChannelSet`, `juce::ScopedNoDenormals` (`EVEProcessor.h:48-51`, `EVEProcessor.cpp:9-11,155-185`) | `jam::AudioBuffer<SampleType>`, `jam::MidiBuffer`, `jam::AudioChannelSet`, `jam::ScopedNoDenormals` | `jam_audio_basics/buffers/jam_AudioBuffer.h`, `jam_AudioChannelSet.h` | `jam_audio_basics` | `clear`, `getNumSamples`, `mono()`, `stereo()` | D | Audio-thread denormal or bus validation failure | `EVEProcessor` |
| `juce::AudioIODeviceCallback`, `juce::AudioIODeviceCallbackContext`, `juce::AudioIODevice` (`EVETerminalProcessor.h:34,188,196`) | `jam::AudioIODeviceCallback`, `jam::AudioIODeviceCallbackContext`, `jam::AudioIODevice` | `jam_audio_devices/audio_io/jam_AudioIODevice.h` | `jam_audio_devices` | `audioDeviceIOCallbackWithContext`, `audioDeviceAboutToStart (AudioIODevice&)`, `audioDeviceStopped` | T4, R13 | Compile failure on pointer vs reference signature | `EVETerminalProcessor` |
| `juce::ComponentBoundsConstrainer` (`EVEView.h:23`) | `jam::ComponentBoundsConstrainer` | `jam_gui_basics/layout/jam_ComponentBoundsConstrainer.h` | `jam_gui_basics` | `resizeStart()`, `resizeEnd()` | E | Uncoalesced PTY winsize spam during live window drag | `EVEView`, `EVEStandaloneApp` |
| `juce::FileDragAndDropTarget` (`EVEView.h:24`) | `jam::FileDragAndDropTarget` | `jam_gui_basics/mouse/jam_FileDragAndDropTarget.h` | `jam_gui_basics` | `isInterestedInFileDrag (const Strings&)`, `filesDropped (const Strings&, int, int)` | P13 | File drop ignored by `PluginEditor::Root` | `EVEView` |
| `juce::ApplicationCommandTarget`, `juce::StandardApplicationCommandIDs` (`EVEView.h:25,67`, `EVEView.cpp:320,435,614,808,1120`) | `jam::CommandTarget`, `jam::CommandInfo`, `jam::StandardCommandIDs` | `jam_gui_basics/commands/jam_CommandTarget.h`, `jam_CommandInfo.h` | `jam_gui_basics` | `getNextCommandTarget`, `getAllCommands`, `getCommandInfo`, `perform`, `InvocationInfo`, `quit` | P1, E | Keyboard shortcuts and shell exit quit fail | `EVEView` |
| `juce::PopupMenu` (`EVEView.cpp:1029-1034`) | `jam::PopupMenu` | `jam_gui_basics/menus/jam_PopupMenu.h` | `jam_gui_basics` | `addCustomItem`, `Options`, `PopupDirection::downwards`, `jam::showWithOptionalCallback` | E | Finder popup fails to open or report status | `EVEView` |
| `juce::JUCEApplication`, `juce::JUCEApplicationBase` (`EVEStandaloneApp.h:7`, `EVETerminalProcessor.cpp:47`) | `jam::ApplicationBase`, `START_JAM_APPLICATION` | `jam_events/messages/jam_ApplicationBase.h` | `jam_events` | `getApplicationName`, `getApplicationVersion`, `initialise`, `shutdown`, `systemRequestedQuit`, `getCommandLineParameterArray` | E | Standalone executable fails to link entry point | `EVEStandaloneApp`, `EVETerminalProcessor` |
| `juce::PropertiesFile` (`EVEStandaloneApp.h:40`) | `jam::PropertiesFile` | `jam_data_structures/app_properties/jam_PropertiesFile.h` | `jam_data_structures` | `Options`, `getValue`, `setValue`, `saveIfNeeded` | T9 | Saved standalone plugin state fails to load or persist | `EVEStandaloneApp` |
| `juce::File`, `juce::MemoryMappedFile` (`ShellIntegration.h:19`, `EVEView.cpp:359,395,916,927`, `cygwinPTY/Source/Runtime.h:45`) | `jam::File`, `jam::MemoryMappedFile` | `jam_core/files/jam_File.h`, `jam_MemoryMappedFile.h` | `jam_core` | `AccessMode::readOnly`, `replaceWithData`, `replaceWithText`, `appendText` | T1, P10 | `jam::Result` failure or null `getData()` | `ShellIntegration`, `EVETerminalProcessor`, `EVEView`, `EVEStandaloneApp`, `cygwinPTY` |
| `juce::StringPairArray` (`ShellIntegration.h:60`, `TerminalMemoryTTY.h:49`) | `jam::HashMap<jam::String, jam::String>` | `jam_core/containers/jam_HashMap.h` | `jam_core` | `set`, `find`, `begin`, `end` | P3, P13 | Compile error against `jam::TerminalTTY::open` | `ShellIntegration`, `TerminalMemoryTTY`, `EVETerminalProcessor` |
| `juce::ZipFile`, `juce::MemoryInputStream`, `juce::MemoryOutputStream`, `juce::MemoryBlock` (`ShellIntegration.cpp:87-88`, `EVETerminalProcessor.cpp:440`, `EVEProcessor.cpp:210`, `EVEStandaloneApp.cpp:69,80`) | `jam::ZipFile`, `jam::MemoryInputStream`, `jam::MemoryOutputStream`, `jam::MemoryBlock`, `jam::Codec::Base64` | `jam_core/zip/jam_ZipFile.h`, `jam_core/streams/`, `jam_core/text/jam_CodecBase64.h` | `jam_core` | `uncompressTo`, `getEntry`, `appendEncoded`, `applyToBytes` | P10, P13, T1 | Failed `Result` or empty `MemoryBlock` | `ShellIntegration`, `EVETerminalProcessor`, `EVEProcessor`, `EVEStandaloneApp` |
| `juce::CharPointer_UTF8`, `juce::CharacterFunctions`, `juce::juce_wchar` (`EVEView.cpp:14-35,42,66,91-101,122`) | `jam::Codec::Utf8`, `jam::UnicodeProperty::isLetter`, `char32_t` | `jam_core/text/jam_CodecUtf8.h`, `jam_UnicodeProperty.h` | `jam_core` | `getDecoded`, `getCodepointCount`, `isLetter` | P13 | Wrong open-mode link label column on UTF-8 text | `EVEView` |
| `juce::DynamicLibrary`, `juce::AsyncUpdater`, `juce::MessageManager`, `juce::ScopedJuceInitialiser_GUI` (`cygwinPTY/Source/*`) | `jam::DynamicLibrary`, `jam::AsyncUpdater`, `jam::MessageManager` | `jam_core/threads/jam_DynamicLibrary.h`, `jam_events/messages/` | `jam_core`, `jam_events` | `open`, `getFunction`, `triggerAsyncUpdate`, `runDispatchLoop`, `stopDispatchLoop` | P6, P12 | `Runtime::isLoaded() == false` or helper exit | `cygwinPTY` |

### Storage Table

| Owner / Buffer | Container / Primitive | Table P row | Access pattern |
|---|---|---|---|
| `ShellIntegration::getShellEnvironment` return and `TerminalMemoryTTY::open` parameter | `jam::HashMap<jam::String, jam::String>` | P3, P13 | Key-value environment lookup passed once at PTY creation |
| `EVEView` open-mode link label set (`EVEView.cpp:42`) | `jam::HashSet<char32_t>` | P3 | Per-page visited ASCII letter set during link overlay and key hit-test |
| `EVEView::getAllCommands()` return (`EVEView.h`) | `jam::Array<jam::CommandID>` | P1 | Contiguous command ID list built from `commandId`, `matrixCommandId`, and `finderCommandId` |
| `EVEProcessor::getStateInformation() const` & `EVEStandaloneApp` state buffer | `jam::MemoryBlock` | P10 | Move-only serialized byte payload for DAW and standalone state |
| `Session::arguments` (`cygwinPTY/Source/Session.h`) | `jam::Strings` | P13 | Arena-backed immutable command-line argument collection |
| `Session::spawnShell` `ownedArguments` and `shellArguments` (`cygwinPTY/Source/Session.cpp:76`) | `jam::Array<jam::String>` + `jam::Array<const char*>` | P1, P13 | Pre-sized contiguous null-terminated `argv` vector alive across `runtime.spawnv` |
| `main` `messageLoop` (`cygwinPTY/Source/Main.cpp:33`) | `jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, void()>` | P6 | Inline non-allocating callable passed to Cygwin `pthread_create` |

### Thread Table

| Member / State | Threads | Table D / P row | Synchronization / Contract |
|---|---|---|---|
| `EVEProcessor::processBlock` audio buffers | Audio thread only | Table D | Clears extra output channels with `jam::ScopedNoDenormals`; zero locks, zero allocations, zero Model tree reads |
| `EVETerminalProcessor::bypass` & `background` | Audio/host parameter writer -> `VirtualDevice` `SerialContext` reader | P11, Table D | Lock-free `std::atomic<float>` and `std::atomic<int64_t>` slots owned by `AudioModel` and `Parameters` |
| `EVETerminalProcessor::terminalModel` (`jam::Model`) | `VirtualDevice` `SerialContext` producer -> Message thread & `getStateInformation() const` readers | P11 (`jam::Parameters`) | Lock-free `storeValue` / `load<bool>`; 120 Hz throttled `AsyncUpdater` mirrors to `Properties`; `Model::copyState() const` snapshots `Properties` + `Parameters::setValuesOnto` without `MessageManagerLock` |
| `EVEProcessor::model` (`jam::AudioModel`) | Audio/host parameter thread & Message thread & `getStateInformation() const` | P12 (`mutable CriticalSection stateLock`) | `AudioModel::copyState() const` clones `properties` under `stateLock` and overlays atomic `ParameterAdapter` values without mutating `this->properties` |
| `EVETerminalProcessor` `input`, `commands`, `finderRequests`, `gridEvents`, `images`, `liveSlots` | Message thread <-> `VirtualDevice` `SerialContext` | P11 (`jam::ByteFIFO`, `jam::FIFO`) | Single-producer / single-consumer lock-free rings sized in `audioDeviceAboutToStart` |
| `cygwinPTY` `Session` `masterReader` <-> Cygwin message pthread | Cygwin reader pthread -> Cygwin message pthread | P11, P12 (`jam::ByteFIFO`, `jam::AsyncUpdater`, `jam::MessageManager::callAsync`) | Reader thread posts `triggerAsyncUpdate()`, `callAsync`, and `stopDispatchLoop()` to the Cygwin message pthread |

### Call-Site Table

| File:line | Old call | New call |
|---|---|---|
| `eve/project-info.md:50` | `juce::ParameterID version hint.` | `jam::ParameterID version hint.` |
| `eve/project-info.md:62-117` | `juceTargetFunction`, `jucePath`, `juceVersion`, `copyPluginAfterBuild`, `precompiledHeader: JuceHeader.h` | `targetType: plugin`, `architecture: x86_64;arm64`, `moduleInfoFile`, `auPlistFile`, `plistFile`, `winIconFile`, `resourceFile`, `precompiledHeader: jam.h` |
| `eve/project-info.md:301-375` | `## user module` (with `jam_plugin_bootstrap`) + `## juce module` | 4-column `## modules` topological DAG (27 JAM modules, zero JUCE modules) |
| `eve/project-info.md:415-462` | 11 `JUCE_*` / `DONT_SET_USING_JUCE_NAMESPACE` rows + `JAM_USE_CUSTOM_STANDALONE_APP=1` | Delete all 11 JUCE rows; set `JAM_USE_CUSTOM_PLUGIN_STANDALONE_APP=1` + `JAM_LEAK_DETECTOR=0` |
| `eve/cast/source.cast:2` | `#include <JuceHeader.h>` | `#include <jam.h>` |
| `eve/cast/files.md:21` | `JUCE_STRINGIFY (CAST_CONFIG_DIRECTORY)` | `JAM_STRINGIFY (CAST_CONFIG_DIRECTORY)` |
| `eve/cast/identifiers.md:121` | `juce::CommandID` | `jam::CommandID` |
| `eve/cast/cmake.cast:625` | `$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_PRODUCT_NAME>` | `${CAST_PLUGIN_PRODUCT_NAME}` |
| `eve/cygwinPTY/Source/Main.cpp:28-46` | `jassert`, `juce::File`, `std::function<void()>`, `juce::ScopedJuceInitialiser_GUI`, `juce::StringArray`, `juce::MessageManager` | `EXPECT`, `jam::File`, `jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, void()>`, explicit `jam::MessageManager` init/shutdown, `jam::Strings` |
| `eve/cygwinPTY/Source/Runtime.{h:45,61,62,81,cpp:3}` | `juce::File`, `juce::int64`, `juce::DynamicLibrary` | `#include <jam.h>`, `jam::File`, `int64_t`, `jam::DynamicLibrary` |
| `eve/cygwinPTY/Source/Session.{h:11,23,cpp:3,15,29,61,76-78,92,116,130}` | `juce::AsyncUpdater`, `juce::StringArray`, `jassert`, `juce::jmax`, `std::vector<const char*>`, `juce::MessageManager` | `jam::AsyncUpdater`, `jam::Strings`, `EXPECT`, `jam::Utilities::findMaximum`, `jam::Array<jam::String>` + `jam::Array<const char*>`, `jam::MessageManager` |
| `eve/Source/ShellIntegration.{h:2,19,31,33,45,60,cpp:16-160}` | `<JuceHeader.h>`, `JUCE_WINDOWS`, `juce::File`, `replaceWithData (ptr, size)`, `assert`, `juce::MemoryInputStream`, `juce::ZipFile`, `juce::StringPairArray`, `juce::SystemStats` | `<jam.h>`, `JAM_WINDOWS`, `jam::File`, `File::getUserHomeDirectory()`, `replaceWithData (Span<const uint8_t>)`, `EXPECT`, `std::unique_ptr<jam::MemoryInputStream>` + `jam::ZipFile`, `jam::HashMap<jam::String, jam::String>`, `jam::SystemStats` |
| `eve/Source/TerminalMemoryTTY.{h:2,49,cpp:17,40-43}` | `<JuceHeader.h>`, `const juce::StringPairArray&`, missing `{` at `:40`, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` | `<jam.h>`, `const jam::HashMap<jam::String, jam::String>&`, braced `if` block at `:40-43`, `JAM_DECLARE_NON_COPYABLE` |
| `eve/Source/EVETerminalProcessor.{h:2,34,46,56,151,188,196,352-401,cpp:7-745}` | `<JuceHeader.h>`, `juce::AudioIODeviceCallback`, `juce::AudioProcessor&`, `audioDeviceAboutToStart (juce::AudioIODevice*)`, `device.start (this)`, `terminalModel.getProperties().getProperty (Id::syncOutput)`, `.length()` byte counts, `juce::ByteOrder`, `juce::MemoryOutputStream`, `juce::SystemClipboard`, `juce::RelativeTime`, `juce::URL`, `JUCEApplicationBase::getCommandLineParameterArray().getReference(0)` | `<jam.h>`, `jam::AudioIODeviceCallback`, `jam::AudioProcessor&`, `const jam::Model& getModel() const noexcept`, `audioDeviceAboutToStart (jam::AudioIODevice&)`, `device.start (*this)`, `terminalModel.getParameters().load<bool> (terminalTag, Id::syncOutput)`, `static_cast<int> (str.size())`, `jam::ByteOrder`, `jam::MemoryOutputStream`, `jam::SystemClipboard`, `jam::RelativeTime`, `jam::URL`, `jam::ApplicationBase::getCommandLineParameterArray().at (0)` |
| `eve/Source/EVEProcessor.{h:5-165,cpp:5-287}` | `juce::AudioProcessor`, `JucePlugin_Enable_ARA`, `JucePlugin_*`, raw `new EVEView`, `void getStateInformation (juce::MemoryBlock&)` with `MessageManagerLock`, `ChangeDetails {}.with*`, `JUCE_DEBUG`, `createPluginFilter()` raw pointer | `jam::AudioProcessor`, zero `JucePlugin_*` guards, `std::unique_ptr<jam::AudioProcessorEditor> createEditor()`, `jam::MemoryBlock getStateInformation() const` via `copyPropertiesAndChildrenFrom (terminalProcessor.getModel().copyState(), nullptr)`, `ChangeDetails { false, true, false, true }`, `JAM_DEBUG`, `std::unique_ptr<jam::AudioProcessor> createPluginFilter()` |
| `eve/Source/EVEView.{h:2,23-114,220-339,cpp:14-1120}` | `juce::ComponentBoundsConstrainer`, `juce::FileDragAndDropTarget`, `juce::ApplicationCommandTarget`, `setConstrainer (this)`, `paths.toJuceStringArray()`, `StandardApplicationCommandIDs::quit` (`:320,435,614`), `*getAudioProcessor()`, `juce::CharPointer_UTF8`, `juce::CharacterFunctions::isLetter`, `juce::MemoryMappedFile::readOnly`, `juce::PopupMenu`, `appendText (..., false, false, nullptr)` | `jam::ComponentBoundsConstrainer`, `jam::FileDragAndDropTarget`, `jam::CommandTarget` (`getAllCommands` + `getCommandInfo` over `*commandId`, `*matrixCommandId`, `*finderCommandId`), direct `paths` (`jam::Strings`), `jam::StandardCommandIDs::quit`, `model.processor`, `jam::Codec::Utf8`, `jam::UnicodeProperty::isLetter`, `jam::MemoryMappedFile::AccessMode::readOnly`, `jam::PopupMenu`, `appendText (...).wasOk()` |
| `eve/Source/EVEStandaloneApp.{h:3-46,cpp:1-105}` | `JucePlugin_Build_Standalone`, `juce::JUCEApplication`, `jam::JuceComponent`, `editorBeingDeleted`, `clearContentComponent()` in `~MainWindow()`, `juce::PropertiesFile`, `MemoryBlock::fromBase64Encoding` / `toBase64Encoding`, `START_JUCE_APPLICATION` | `JAM_PLUGIN_BUILD_STANDALONE`, `jam::ApplicationBase` (`initialise`, `shutdown`, `systemRequestedQuit`), direct `std::unique_ptr<jam::AudioProcessorEditor>` into `jam::Window` + `setConstrainer` (`setConstrainer (nullptr)` in `~MainWindow()`, T4), `jam::PropertiesFile` + `saveIfNeeded()`, `jam::MemoryBlock::fromBase64Encoding` / `toBase64Encoding`, `START_JAM_APPLICATION (EVEStandaloneApp)` |

## Validation Gate
CONDUCTOR validates each step before the next step against MANIFESTO.md (BLESSED), NAMES.md, CODING.md, and locked PLAN decisions.
CONDUCTOR allows zero deviation and zero scope drift.
@Auditor runs ONCE after ARCHITECT's runtime report (or after the first verification build under explicit `no gate`).

### Tests

| Test | Input | Expected result | Reference source |
|---|---|---|---|
| G3 zero-JUCE source & manifest scan | `saw_read` `find` for `juce`, `JUCE`, `JuceHeader`, `jassert`, `std::vector`, `std::string`, `std::function` across `eve/{project-info.md,CMakeLists.txt,cast,Source,cygwinPTY}` | Zero matches (except `std::string_view` borrowed views) | `jam/PLAN-jam-clean-room-juce.md:167-170,1437` |
| Terminal script suite | `eve/test/{clusters,dashes,glyphs,jobcontrol}.sh` and `eve/test/markdown.md` in installed JUCE `eve` vs candidate `EVE.app` | Matching glyph clusters, box/dash rendering, job control (`fg`/`bg`/`^Z`), and markdown view | `jam/PLAN-jam-clean-room-juce.md:1442` |
| Saved JUCE DAW session | Saved Reaper / Ableton Live project from JUCE `EVE` (`CID` `ABCDEF019182FAEB4A524E474556452E`, AU `JRNG` / `EVE.`). The standalone file `EVE.settings` is not read. ARCHITECT: *"we have no legacy, nor backward compat, just delete EVE.settings, what is the issue?"* | Plugin loads without class-ID mismatch; non-runtime parameters restore; runtime rows and `gridStarts` do not leak across saves | `jam/PLAN-jam-clean-room-juce.md:1437,1443` |
| Plugin format & DAW matrix (`Standalone`, `VST2`, `VST3`, `AU` per `eve/project-info.md:231-243`; zero `CLAP` row) | `auval -v aufx EVE. JRNG`, VST3 validator, Reaper, Ableton Live, Pro Tools, and JUCE-hosted `end` | All validators pass; background blur/transparency, keyboard focus, window resize coalescing, and single-editor lifecycle hold | `jam/PLAN-jam-clean-room-juce.md:1443-1446` |
| G4–G8 canary build & ship gates | `cast cast/spell.md --debug` (`LeakDetector` zero leaks) -> ARCHITECT runtime report (G5) -> `cast cast/spell.md --no-sign` (G6) -> signed Release install & installed check (G7–G8) | Clean zero-warning builds, zero leaks in Debug, unsigned Release skips install, signed Release installs cleanly | `jam/PLAN-jam-clean-room-juce.md:773-778,1445` |

### Audit Slices

Each post-code `@Auditor` slice stays at 6 files or fewer (`CAROL.md` Specialists):

1. **Slice 1 (6 files):** `jam/jam_data_structures/model/jam_Parameters.{h,cpp}`, `jam/jam_data_structures/model/jam_Model.{h,cpp}`, `jam/jam_audio_processors/utilities/jam_AudioModel.{h,cpp}`.
2. **Slice 2 (6 files):** `eve/project-info.md`, `eve/cast/{spell.md,cmake.cast,source.cast,files.md,identifiers.md}`.
3. **Slice 3 (5 files):** `eve/cygwinPTY/{project-info.md,cast/spell.md,cast/cmake.cast}`, `eve/cygwinPTY/Source/Runtime.{h,cpp}`.
4. **Slice 4 (3 files):** `eve/cygwinPTY/Source/{Main.cpp,Session.h,Session.cpp}`.
5. **Slice 5 (6 files):** `eve/Source/ShellIntegration.{h,cpp}`, `eve/Source/TerminalMemoryTTY.{h,cpp}`, `eve/Source/EVETerminalProcessor.{h,cpp}`.
6. **Slice 6 (6 files):** `eve/Source/EVEProcessor.{h,cpp}`, `eve/Source/EVEView.{h,cpp}`, `eve/Source/EVEStandaloneApp.{h,cpp}`.

### Rollback

- Back up the signed JUCE plugin bundles and `EVE.app` before cutover install.
- Revert uncommitted edits via ARCHITECT-instructed `git` or `saw undo <tx-id>` if a validator fails before `/log`.

### Tracker Lines

- `jam/TODO-jam-clean-room-juce.md:198` — check off `Step 45 — Tables and sources` (macOS done; Windows open).
- `jam/TODO-jam-clean-room-juce.md:199` — check off `Step 46 — Conformance, DAW check and cutover` after ARCHITECT host report.
- `jam/TODO-jam-clean-room-juce.md:205` — note `eve` drained on `DEBT-20261210T105612` (`end` remains for Stage 9).
- `jam/TODO-jam-clean-room-juce.md:268` — update `eve` `juce::` line count from `187` to `0 (<date>)`.

## Steps

### Step 1: Extend `jam::Parameters`, `jam::Model`, and `jam::AudioModel` with `const` state snapshots
**Scope:** `~/Documents/Poems/dev/jam/jam_data_structures/model/jam_Parameters.{h,cpp}`, `~/Documents/Poems/dev/jam/jam_data_structures/model/jam_Model.{h,cpp}`, `~/Documents/Poems/dev/jam/jam_audio_processors/utilities/jam_AudioModel.{h,cpp}` (ARCHITECT scope ruling: `"Ok"`, 2026-12-21).
**Action:**
1. Declare `void setValuesOnto (Properties& root) const;` in `jam::Parameters` (`jam_Parameters.h:132`).
2. Implement `Parameters::setValuesOnto` in `jam_Parameters.cpp` over `slotIndex` in `[0, numSlots)`.
3. Resolve `auto targetGroup (slot.group == root.getType() ? root : Properties::findChildWithName (root, slot.group));` and set `slot.id` when `targetGroup.isValid()`.
4. Do not clear `treeDirty` and do not mutate `*this`.
5. Change `Model::copyState()` (`jam_Model.h:47`, `jam_Model.cpp:52-56`) to `Properties Model::copyState() const;`.
6. Clone `auto copy (properties.createCopy());`, call `parameters.setValuesOnto (copy);`, and return `copy`.
7. Mark `AudioModel::stateLock` `mutable` (`jam_AudioModel.h:606`) and add `const` overloads for `ParameterAdapter::getParameter()` and `ParameterAdapter::getRawValue()` (`:570-571`).
8. Change `AudioModel::copyState()` (`jam_AudioModel.h:226`, `jam_AudioModel.cpp:255-260`) to `Properties AudioModel::copyState() const;`.
9. Lock `stateLock`, clone `auto copy (properties.createCopy());`, write each `adapter->getRawValue().load()` onto `<PARAM>` and `<PAGE>` `Id::value`, and return `copy`.
**Inventory:** Layer 1 API rows `jam_data_structures` and `jam_audio_processors`; Layer 3 Names rows `set*`, `copyState`, and `get*`; Layer 4 Synthesis rows 3 and 6; Layer 5 Extend / Extract rows 1 and 2.
**Validation:** CONDUCTOR checks `MANIFESTO.md` (**S**, **E**, **D**), `NAMES.md` Rule 1, and `CODING.md` (`const`, `.at()`, `and`/`not`, zero comments).

### Step 2: Cut over `eve/cygwinPTY/` build manifests and CMake template to `jam.cast`
**Scope:** `eve/cygwinPTY/project-info.md`, `eve/cygwinPTY/cast/spell.md`, `eve/cygwinPTY/cast/cmake.cast`.
**Action:**
1. Delete `@juce-path`, `juceTargetFunction`, `juceVersion`, `jucePath`, `documentExtensions`, and `needs*` rows from `eve/cygwinPTY/project-info.md`.
2. Delete `## juce module` (`:93-104`) and all `JUCE_*` / `DONT_SET_USING_JUCE_NAMESPACE` rows from `## macro`.
3. Set `precompiledHeader` (`:87`) to `jam.h` and update `versionNumber` description (`:30`) to `Product version, hex encoding.`.
4. Replace `## user module` (`:106-120`) with a 4-column `## modules` table (`root | name | dependencies | description`) of the seven modules in `cygwinPTY/project-info.md`, `## modules`: `jam_core` (`Threads::Threads`), `jam_events` (`jam_core`), `jam_data_structures` (`jam_core jam_events`), `jam_document` (`jam_core`), `jam_style` (`jam_core`), `jam_graphics` (`jam_core jam_data_structures jam_events jam_style`), `jam_terminal` (`jam_core jam_events jam_data_structures`).
5. Delete `@juce`, `:::patched-juce:::`, `@modules:patch`, `juce_add_module`, and `juce_generate_juce_header` from `cygwinPTY/cast/{spell.md,cmake.cast}`.
6. Point `@jam` to `../../../jam/cast/jam.cast` and wire `@modules:framework`, `find_package(Threads REQUIRED)`, `@jam:module*`, `@jam:source-flag`, and `@jam:console-app`. Pass `- target: ${PROJECT_NAME}`, `- header: jam.h`, and one `- [list]: @project-info:modules` -> `@cmake:link` into `@jam:framework-header` (`init.cast:945-947`).
7. Keep `/ENTRY:cygwinPTYCRTStartup` on `MSVC`.
**Inventory:** Layer 1 API row `jam/cast`; Layer 2 Pattern row 1; Table T row T7.
**Validation:** CONDUCTOR checks zero `juce`, `JUCE`, or `JuceHeader` strings remain in `eve/cygwinPTY/project-info.md` and `eve/cygwinPTY/cast/*`.

### Step 3: Cut over `eve/cygwinPTY/Source/` C++ translation units to pure JAM
**Scope:** `eve/cygwinPTY/Source/Runtime.{h,cpp}`, `eve/cygwinPTY/Source/Session.{h,cpp}`, `eve/cygwinPTY/Source/Main.cpp`.
**Action:**
1. Add `#include <jam.h>` in `Runtime.h`.
2. Replace `juce::File`, `juce::int64`, and `juce::DynamicLibrary` in `Runtime.{h,cpp}` with `jam::File`, `int64_t`, and `jam::DynamicLibrary`.
3. Replace `juce::AsyncUpdater`, `juce::StringArray`, `juce::int64`, `jassert`, `juce::jmax`, and `juce::MessageManager` in `Session.{h,cpp}` with `jam::AsyncUpdater`, `jam::Strings`, `int64_t`, `EXPECT`, `jam::Utilities::findMaximum`, and `jam::MessageManager`.
4. Delete `std::vector<const char*> shellArguments` (`Session.cpp:76-78,92`).
5. Pre-allocate `jam::Array<jam::String> ownedArguments` via `ensureStorageAllocated (arguments.size())` and populate every `arguments.at (index)` element before taking pointers.
6. Append each `ownedArguments` `.c_str()` pointer plus trailing `nullptr` into `jam::Array<const char*> shellArguments` for `runtime.spawnv`.
7. In `Main.cpp`, replace `jassert` with `EXPECT`, `juce::File` with `jam::File`, and `std::function<void()>` (`:33,42`) with `jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, void()>`.
8. Delete `juce::ScopedJuceInitialiser_GUI` (`Main.cpp:35`) and run explicit `jam::MessageManager` setup, `Session` scope, `runDispatchLoop()`, and `Timer` / `DeletedAtShutdown` / `MessageManager` teardown (`jam_ApplicationBase.cpp:56-83`).
**Inventory:** Layer 1 API rows `jam_core` and `jam_events`; Layer 2 Pattern row 6; Layer 4 Synthesis rows 1, 2, 5, 7; Table P rows P1, P6, P12, P13.
**Validation:** CONDUCTOR checks zero `juce::`, `jassert`, `std::vector`, `std::string`, or `std::function` remain in `eve/cygwinPTY/Source/*`.

### Step 4: Cut over `eve/` root manifests and `cast/` templates to `jam.cast`
**Scope:** `eve/project-info.md`, `eve/cast/spell.md`, `eve/cast/cmake.cast`, `eve/cast/source.cast`, `eve/cast/files.md`, `eve/cast/identifiers.md`.
**Action:**
1. Change `eve/cast/source.cast:2` to `#include <jam.h>`, `eve/cast/files.md:21` to `JAM_STRINGIFY (CAST_CONFIG_DIRECTORY)`, and `eve/cast/identifiers.md:121` to `jam::CommandID`.
2. Add `@versionString | 0.0.1`, `@productWebsite | https://jrengmusic.com`, `@category | Fx`, and `@vst3ClassId | ABCDEF019182FAEB4A524E474556452E` (`EVE.vst3` `moduleinfo.json:16`) to `eve/project-info.md` `## index`.
3. Update `eve/project-info.md` `## project info` (`:40,50`) and `## cmake` (`:62-117`): delete `juceTargetFunction`, `jucePath`, `juceVersion`, and `copyPluginAfterBuild`; add `targetType | plugin`, `architecture | x86_64;arm64`, `moduleInfoFile`, `auPlistFile`, `plistFile` (`Standalone-Info.plist`), `winIconFile`, `resourceFile`, `fileVersion`, and `precompiledHeader | jam.h`.
4. Replace `## user module` and `## juce module` (`:301-375`) with one 4-column topological `## modules` table of 27 JAM modules (deleting `jam_plugin_bootstrap`, adding `jam_audio_basics`, `jam_audio_formats`, `jam_audio_processors`, `jam_audio_utils`, and `jam_plugin_client`).
5. Add `pluginMetadataSource | Source/generated/PluginMetadata.cpp` to `## source` and update `EVEProcessor` descriptions to `jam::AudioProcessor`.
6. Delete all 11 JUCE rows from `## macro` (`:415-462`), fix `jamUseCustomStandaloneApp` (`:425`) to `JAM_USE_CUSTOM_PLUGIN_STANDALONE_APP=1` (`jam_AudioStandaloneApp.cpp:141`), and add `JAM_LEAK_DETECTOR=0`.
7. Add `## icons`, `## shader binary`, `## app binary`, `## plugin` (`0x4a524e47u` / `0x4556452eu`), `## vst3 info`, and `## version resource`. Add `## au components` (`JamAudioUnitFactory`, `sandboxSafe: false`, `networkClient: true`, `fileReadWrite: true`), `## property list` (`BNDL`), and `## standalone property list` (`APPL`).
8. Point `@jam` to `../../jam/cast/jam.cast`, enable `OBJC OBJCXX` on `APPLE`, and generate `@PluginMetadata`, `@ModuleInfo`, `@AUInfoPlist`, `@StandaloneInfoPlist`, and `@VersionResource`.
9. Feed `## standalone property list` (`APPL`) into `@CMakeLists` and `@StandaloneInfoPlist`; feed `## property list` (`BNDL`) only into `@AUInfoPlist`.
10. Wire `@jam:plugin-shared`, `@jam:framework-header`, `@jam:plugin`, `@jam:vulkan-sdk`, `@jam:vulkan-shaders`, double-list `@jam:binary-data`, and `${CAST_PLUGIN_PRODUCT_NAME}` (`:625`).
11. Guard `@jam:bundle` with `if(TARGET ${PROJECT_NAME}_Standalone)` and supply `plistFile`, `CFBundle*`, `winIconFile`, `resourceFile`, and `@project-info:icons` -> `@cmake:value`.
**Amendment (2026-12-22, audit F194 and F297):** `## property list` (`BNDL`) also feeds `@PluginInfoPlist`, the property list of the VST and VST3 bundles. The word "only" of item 9 conflicts with line "S — Single Source of Truth" of the section BLESSED Alignment. The `plugin` block of `jam.cast` binds `bundle` for each format, so item 11 has no guard.
**Inventory:** Layer 1 API rows `jam/cast` and `jam_core`; Layer 2 Pattern rows 1 and 2; Table T row T7.
**Validation:** CONDUCTOR checks zero `juce`, `JUCE`, or `JuceHeader` strings remain in `eve/project-info.md` and `eve/cast/*`, and verifies `@vst3ClassId`, `JAM_USE_CUSTOM_PLUGIN_STANDALONE_APP=1`, and AU `sandboxSafe: false`.

### Step 5: Cut over `ShellIntegration` and `TerminalMemoryTTY` to pure JAM
**Scope:** `eve/Source/ShellIntegration.{h,cpp}`, `eve/Source/TerminalMemoryTTY.{h,cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>` with `#include <jam.h>` and `#if JUCE_WINDOWS` with `#if JAM_WINDOWS` in `ShellIntegration.{h,cpp}`.
2. Replace every `juce::File` with `jam::File` and `juce::File::getSpecialLocation (juce::File::userHomeDirectory)` (`:18`) with `jam::File::getUserHomeDirectory()`.
3. Delete every `.toJuceString()` and `juce::String { ... .data() }` conversion (`ShellIntegration.cpp:25-158`).
4. Pass `jam::Span<const uint8_t>` to `File::replaceWithData` (`:45-52`).
5. In `getOrCreateCygwinPty` (`:76-97`), check `stamp.replaceWithText (cygwinPtyHash).wasOk()` with `EXPECT`, pass `std::make_unique<jam::MemoryInputStream>` into `jam::ZipFile`, and check `unpacked.wasOk()` with `EXPECT`.
6. Change `ShellIntegration::getShellEnvironment` (`:60`, `.cpp:101-141`) to return `jam::HashMap<jam::String, jam::String>` using `jam::SystemStats::getEnvironmentVariable`.
7. In `TerminalMemoryTTY.{h,cpp}`, replace `#include <JuceHeader.h>` with `#include <jam.h>`, `const juce::StringPairArray&` (`:49`, `.cpp:17`) with `const jam::HashMap<jam::String, jam::String>&`, `juce::WaitableEvent` with `jam::WaitableEvent`, and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` with `JAM_DECLARE_NON_COPYABLE`.
8. Add the missing opening `{` on `if (auto* profiler { jam::Profiler::getInstance() }; profiler != nullptr)` at `TerminalMemoryTTY.cpp:40-43`.
**Inventory:** Layer 1 API row `jam_core`; Layer 3 Names row `File`; Layer 4 Synthesis rows 1, 2, 7; Table P rows P3, P10, P12, P13.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, or raw `assert` remain in `ShellIntegration.{h,cpp}` and `TerminalMemoryTTY.{h,cpp}`, and checks balanced braces under `JAM_USING_PROFILER`.

### Step 6: Cut over `EVETerminalProcessor` to pure JAM and lock-free `Parameters` reads
**Scope:** `eve/Source/EVETerminalProcessor.{h,cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>`, `#if JUCE_WINDOWS`, and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` in `EVETerminalProcessor.{h,cpp}` with `#include <jam.h>`, `#if JAM_WINDOWS`, and `JAM_DECLARE_NON_COPYABLE`.
2. Migrate `juce::AudioIODeviceCallback` (`:34`), `juce::AudioProcessor&` (`:46,367`), `juce::File` (`:151,352,364`), and `const juce::AudioIODeviceCallbackContext&` (`:188`) to their `jam::` types.
3. Update `audioDeviceAboutToStart` (`:196`, `.cpp:591`) to `void audioDeviceAboutToStart (jam::AudioIODevice&) override` and update `device.start (this)` (`.cpp:569`) to `device.start (*this)`.
4. Add `const jam::Model& getModel() const noexcept;` (`EVETerminalProcessor.h:57`, `.cpp:42`) returning `terminalModel`.
5. Replace `sizeof (juce::int32)` (`.cpp:7,340`) with `sizeof (int32_t)` and `juce::ByteOrder` (`.cpp:338,340`) with `jam::ByteOrder`.
6. Migrate `getEnvironmentVariable` (`.cpp:15`), `getRuntime` (`:68-89`), `openTTY` (`:610-723`), and `getProfilerTable` (`:726-746`) to `jam::SystemStats`, `jam::File`, `jam::URL`, and `WrapperType::standalone`.
7. Read `jam::ApplicationBase::getCommandLineParameterArray().at (0)` inside `getManifestFile()` (`.cpp:44-48`).
8. In `Id::vBlank` (`.cpp:381`), read `if (not terminalModel.getParameters().load<bool> (terminalTag, Id::syncOutput))` instead of reading `terminalModel.getProperties()`.
9. Replace `.length()` with `static_cast<int> (... .size())` on UTF-8 byte-count calls `addInput` (`.cpp:435`) and `terminalModel.storeValue` (`.cpp:642,646,670,711,715`).
10. Replace `juce::MemoryOutputStream` (`.cpp:440`), `juce::SystemClipboard::copyTextToClipboard` (`.cpp:504-505`), and `juce::RelativeTime::seconds` (`.cpp:535`) with `jam::MemoryOutputStream`, `jam::SystemClipboard::copyTextToClipboard (std::string_view { static_cast<const char*> (data), size })`, and `jam::RelativeTime::seconds`.
**Inventory:** Layer 1 API rows `jam_core`, `jam_events`, `jam_data_structures`, `jam_gui_basics`, `jam_audio_devices`; Layer 2 Pattern rows 5 and 7; Layer 3 Names row `get*`; Layer 4 Synthesis rows 2, 4, 5.
**Validation:** CONDUCTOR checks zero `juce::` or `JUCE_` remain in `EVETerminalProcessor.{h,cpp}`, verifies lock-free `load<bool>` at `:381`, and verifies `.size()` byte lengths.

### Step 7: Cut over `EVEProcessor` to `jam::AudioProcessor` and lock-free `const` state serialization
**Scope:** `eve/Source/EVEProcessor.{h,cpp}`.
**Action:**
1. Add `#include <jam.h>` in `EVEProcessor.h`, delete `#if JucePlugin_Enable_ARA` (`:6-8`) and all `JucePlugin_*` preprocessor blocks (`:41-43`, `.cpp:5-14,70,75-97,148-167`), and inherit `public jam::AudioProcessor`.
2. Match every `jam::AudioProcessor` virtual signature (`jam_AudioProcessor.h:297-551`), adding `noexcept` on `supportsDoublePrecisionProcessing`, `hasEditor`, `acceptsMidi`, `producesMidi`, `isMidiEffect`, `getTailLengthSeconds`, and `getBypassParameter`, `const` on `getNumPrograms`, `getCurrentProgram`, and `getProgramName`, and `std::string_view` on `changeProgramName`.
3. Update `process<SampleType>` and `processBlock` to `jam::AudioBuffer`, `jam::MidiBuffer`, and `jam::ScopedNoDenormals`.
4. Return `std::make_unique<EVEView> (model, layout, *this)` from `std::unique_ptr<jam::AudioProcessorEditor> createEditor()`.
5. Implement `jam::MemoryBlock EVEProcessor::getStateInformation() const` without `MessageManagerLock` by cloning `auto state (model.copyState());` and `auto terminalSnapshot (terminalProcessor.getModel().copyState());`.
6. Copy `terminalSnapshot` onto `state`'s `<TERMINAL>` child via `terminal.copyPropertiesAndChildrenFrom (terminalSnapshot, nullptr)` so child subtrees such as `<FINDER>` persist.
7. Strip `Id::runtime` rows and `Id::gridStarts`, serialize `state` into `jam::MemoryOutputStream stream { block, false }`, and return `block`.
8. Replace `ChangeDetails {}.with*` (`.cpp:270-271`) with `ChangeDetails { false, true, false, true }` and `#if JUCE_DEBUG` (`.h:122`) with `#if JAM_DEBUG`.
9. Replace `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` with `JAM_DECLARE_NON_COPYABLE` and return `std::unique_ptr<jam::AudioProcessor>` from `createPluginFilter()` (`.cpp:284-287`).
**Amendment (2026-12-22, `PLAN-terminal-prefix-keys.md`):** the save is not a lock-free call from any thread. `jam::Properties` is message thread only, as `juce::ValueTree` is. `PluginWrapper::saveState` and `PluginWrapper::loadState` move the host call to the message thread through `MessageManager::callSync`, and only the bytes cross threads. `getStateInformation() const` still takes no lock. ARCHITECT: *"Properties are drop in replacement for juce::ValueTree, why asking for contract deviations?"* This amendment also governs the lines **B** and **D** of the section BLESSED Alignment.
**Inventory:** Layer 1 API rows `jam_audio_basics`, `jam_audio_processors`, `jam_plugin_client`; Layer 3 Names row `copyState`; Layer 4 Synthesis rows 3 and 4; Layer 5 Extend / Extract rows 1 and 2; Table T rows T1, T3, T7; Table D.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, `JucePlugin_`, raw `new`, or `MessageManagerLock` remain in `EVEProcessor.{h,cpp}`.

### Step 8: Cut over `EVEView` to `jam::ComponentBoundsConstrainer`, `jam::FileDragAndDropTarget`, and `jam::CommandTarget`
**Scope:** `eve/Source/EVEView.{h,cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>` and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` in `EVEView.h` with `#include <jam.h>` and `JAM_DECLARE_NON_COPYABLE`.
2. Replace base classes `juce::ComponentBoundsConstrainer`, `juce::FileDragAndDropTarget`, and `juce::ApplicationCommandTarget` (`:23-25`) with `jam::ComponentBoundsConstrainer`, `jam::FileDragAndDropTarget`, and `jam::CommandTarget`.
3. Update `EVEView` constructor (`:39`), `fileChanged` (`:61`, `jam::FileWatcher::Event`), `isInterestedInFileDrag` (`:103`), `filesDropped` (`:114`), and all `File` / `URL` helpers (`:272-339`) to `jam::AudioProcessor&`, `jam::Strings`, `jam::File`, and `jam::URL`.
4. Migrate UTF-8 link helpers (`EVEView.cpp:14-71,87-133`) to `char32_t`, `jam::HashSet<char32_t>`, `jam::Range<int>`, `jam::Point<int>`, and `jam::Justification::centred`.
5. Decode UTF-8 links with `jam::URL { std::string_view { link.uri } }.getFileName()`, `Codec::Utf8::getDecoded`, `Codec::Utf8::getCodepointCount`, and `UnicodeProperty::isLetter`.
6. Remove `setConstrainer (this);` (`EVEView.cpp:147`) and replace `juce::AffineTransform::scale` (`:174`) with `jam::AffineTransform::scale`.
7. Update `isInterestedInFileDrag` and `filesDropped` (`:193-207`) to read `files.getView (index)` and pass `files` directly to `getQuotedPaths (files)`.
8. Replace all three `StandardApplicationCommandIDs::quit` sites (`:320,435,614`) with `jam::StandardCommandIDs::quit`, delete `paths.toJuceStringArray()` (`:410-413`), and migrate `File` / `URL` (`:359,395,417-419`).
9. Return `findFirstTargetParentComponent (this)` from `getNextCommandTarget()` (`:822-825`) and `jam::Array<jam::CommandID>` from `getAllCommands() const` over `*commandId`, `*matrixCommandId`, and `*finderCommandId` (`:763-768`).
10. Return `jam::CommandInfo` from `getCommandInfo (jam::CommandID command) const` via `CommandManager::setInfo` (`:770-776`) and cast children with `dynamic_cast<jam::CommandTarget*> (child)` (`:808`).
11. Return `static_cast<EVEProcessor&> (model.processor)` (`:839`), and migrate `MemoryMappedFile::AccessMode::readOnly` (`:916,927`), `jam::PopupMenu` (`:1029-1035`), `appendText (...).wasOk()` (`:1079`), and `CommandTarget::InvocationInfo` (`:1120`).
**Inventory:** Layer 1 API rows `jam_core`, `jam_gui_basics`, `jam_audio_processors`; Layer 2 Pattern row 3; Layer 3 Names rows `CommandTarget` and `File`; Layer 4 Synthesis rows 2, 5; Table P rows P1, P3, P13.
**Validation:** CONDUCTOR checks zero `juce::` or `JUCE_` remain in `EVEView.{h,cpp}`, verifies zero `-Wshadow` warnings on `getCommandInfo`, and confirms `DEBT-20261210T105612` closure in `EVEView`.

### Step 9: Cut over `EVEStandaloneApp` to `jam::ApplicationBase` and `jam::PropertiesFile`
**Overruled on 2026-12-24.** ARCHITECT: *"EVE is an actual audio plugin, STANDALONE plugin should work as is. why is it need its own custom methods, if EVE is the only one uses the macro then the design is wrong"*, *"we have no legacy, nor backward compat, just delete EVE.settings, what is the issue?"*, *"audio plugin standalone must be able to process audio. eve does not, eve override"*. `EVEStandaloneApp` is deleted. `jam::AudioStandaloneApp` runs the standalone `eve`. The `EVEProcessor` constructor states no bus when the wrapper is the standalone, so the application opens no audio device. The text below gives the first design.
**Scope:** `eve/Source/EVEStandaloneApp.{h,cpp}`.
**Action:**
1. Replace `#if JucePlugin_Build_Standalone` with `#if JAM_PLUGIN_BUILD_STANDALONE` and `#include <JuceHeader.h>` with `#include <jam.h>` in `EVEStandaloneApp.{h,cpp}`.
2. Inherit `class EVEStandaloneApp : public jam::ApplicationBase` overriding `getApplicationName()`, `getApplicationVersion()`, `initialise (const jam::String&)`, `shutdown()`, and `systemRequestedQuit()` (`jam_ApplicationBase.h:42-48`).
3. Pass `std::unique_ptr<jam::AudioProcessorEditor> editor` into `jam::Window (std::move (editor), name, false, true)` without `jam::JuceComponent` or `editorBeingDeleted` (`jam_AudioProcessorEditor.h:29-148`).
4. Call `setConstrainer (dynamic_cast<jam::ComponentBoundsConstrainer*> (getContentComponent()))` and forward `resizeStart()` / `resizeEnd()` to that constrainer.
5. Call `setConstrainer (nullptr);` in `~MainWindow()` to clear `Window::externalConstrainer` (Table T Row T4) before `Window::contentComponent` self-destructs via RAII.
6. Replace `juce::PropertiesFile settings` (`:40`) with `jam::PropertiesFile` and keep `std::unique_ptr<jam::AudioProcessor> processor` declared before `mainWindow` (`:42-43`).
7. Create `processor` via `jam::createPluginFilterOfType (WrapperType::standalone)` in `initialise`, decode the state text via `jam::MemoryBlock::fromBase64Encoding`, restore state, call `prepareToPlay`, and open `MainWindow`. The text format is the JUCE format, so a settings file of an earlier version loads.
8. Encode `processor->getStateInformation()` via `jam::MemoryBlock::toBase64Encoding` in `systemRequestedQuit()`, write `Id::pluginState`, call `settings.saveIfNeeded()`, and call `quit()`.
9. Keep `mainWindow.reset(); processor->releaseResources(); processor.reset();` inside `shutdown()` (`:86-100`) so lifecycle teardown runs before `MessageManager` shutdown.
10. Emit `START_JAM_APPLICATION (EVEStandaloneApp)` at the bottom of `EVEStandaloneApp.cpp`.
**Inventory:** Layer 1 API rows `jam_core`, `jam_events`, `jam_data_structures`, `jam_gui_basics`, `jam_audio_processors`, `jam_plugin_client`; Layer 2 Pattern row 4; Layer 4 Synthesis rows 2, 3, 4; Table P rows P10, P13; Table T rows T1, T3, T9.
**Validation:** CONDUCTOR runs the G3 zero-JUCE scan across the whole `eve` repository, confirms backward-compatible `EVE.settings` persistence, and stops at `Implementation complete. Waiting for ARCHITECT runtime report.` for Stage 8 Step 46 conformance and DAW verification.

## BLESSED Alignment

- **B — Bound:** Every editor, TTY, stream, and window transfers single ownership through `std::unique_ptr`. `Session::spawnShell` keeps `jam::Array<jam::String> ownedArguments` alive across `runtime.spawnv`. Audio, `SerialContext`, and UI threads never cross or lock each other during `getStateInformation() const`.
- **L — Lean:** Dead `JucePlugin_Enable_ARA`, 11 unused `JUCE_*` macro rows, `jam_plugin_bootstrap`, `jam::JuceComponent`, and all `.toJuceString()` / `toJuceStringArray()` shims disappear. Step 1 extends `jam` once at the owner for all 19 plugins.
- **E — Explicit:** Virtual overrides carry explicit `const`, `noexcept`, and `override` qualifiers. UTF-8 byte lengths use `.size()` while codepoint counts use `Codec::Utf8::getCodepointCount`. Scoped enums, `EXPECT`, and `not`/`and`/`or` tokens replace implicit JUCE forms.
- **S — Single Source of Truth:** `eve/project-info.md` drives every generated header, CMake target, plist, resource script, and `moduleinfo.json`. Keeping `@vst3ClassId` (`ABCDEF019182FAEB4A524E474556452E`) and `JRNG`/`EVE.` preserves saved DAW sessions.
- **S — Stateless:** Views hold zero shadow copies of model state. `EVEProcessor::getStateInformation() const` reads a pure `const` snapshot without mutating `AudioModel::properties`, `Model::properties`, or `Parameters::treeDirty`.
- **E — Encapsulation:** `Model::flush()` stays private (`DEBT-20261210T105612`). `EVETerminalProcessor` reads `Id::syncOutput` through `Parameters::load<bool>` and exposes `const jam::Model& getModel() const noexcept`.
- **D — Deterministic:** `EVEProcessor::processBlock` runs lock-free and allocation-free under `jam::ScopedNoDenormals`. `getStateInformation() const` deterministically overlays atomic `AudioModel` and `Model` values and strips `Id::runtime` rows and `Id::gridStarts`.

## Risks / Open Questions

- None. ARCHITECT locks Stage 8 scope to include Step 1 in `~/Documents/Poems/dev/jam/` (`"Ok"`, 2026-12-21).
