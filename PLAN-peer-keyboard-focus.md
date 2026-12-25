# PLAN: Peer Keyboard Focus — JUCE Parity

**RFC:** none — objective from ARCHITECT prompt
**Date:** 2026-12-25
**BLESSED Compliance:** verified

At approval this draft moves to `/Users/jreng/Documents/Poems/dev/eve/PLAN-peer-keyboard-focus.md`, and the draft is deleted.

## Overview

**Defect.** ARCHITECT: *"regression with eve, finder component. trigger with ctrl+f open the menu window, but i must click to get keyboard focus"*. JAM commit `0608a1a62` added the JUCE check `if (peer->isFocused())` to `Component::grabKeyboardFocus` (`jam_Component.cpp:1335`). JAM does not have the peer focus model that this check needs. The menu window never becomes the key window, so JAM never records the focus of the search bar.

**Objective.** ARCHITECT: *"contract: JUCE PARITY. IDENTICAL API, DROP IN REPLACEMENT. dont implement half ass. DESIGN BY /contract"*, and *"CROSSPLATFORM"*. The plan ports the JUCE peer focus and activation behaviour to the shared peer, the macOS peer and the Windows peer. Then the Finder uses the JUCE API that gives a menu keyboard focus: `PopupMenu::Options::withParentComponent`.

**Not changed, with the reason:**

1. macOS `setVisible (true)` keeps `makeKeyAndOrderFront` (`jam_ComponentPeer_mac.mm:808-828`). JUCE orders the window front there (`juce_NSViewComponentPeer_mac.mm:348-354`) and makes it key from `TopLevelWindow::visibilityChanged` (`juce_TopLevelWindow.cpp:91-98`). `jam::Window::visibilityChanged` (`jam_Window.cpp:165-174`) does not do this. A shown window becomes key in both. Step 2 item 10 ports the rest of that function.
2. JUCE dismisses menus when a window moves or miniaturises (`dismissModals`, `TopLevelModalDismissBroadcaster`). That is not focus or activation.
3. JUCE repaints a component when its window becomes key (`becomeKey`, `juce_NSViewComponentPeer_mac.mm:1266-1269`). That is paint, not focus.
4. JUCE lets a plugin window work inside a modal window of the host (`worksWhenModal`, `juce_NSViewComponentPeer_mac.mm:1204-1210`). That is event delivery in a host modal session, not focus.
5. `ComponentPeer::handleFocusGain` keeps the JAM test `not root->hasKeyboardFocus (true)` (`jam_ComponentPeer.cpp:307`). JUCE has no such test. Reason: Step 3 can deliver the focus gain after the click that already gave the focus. The test keeps the component that the click chose.
6. Left arrow in a submenu that has its own window: `exitModalState` gives the focus to the parent menu, which cannot become key, so the application component loses the focus. JUCE has the same code path (`juce_PopupMenu.cpp:672-679, 2238-2256`). JAM gets the JUCE behaviour here.
7. Linux. JAM has no Linux peer file.

## Framework Inventory

Paths: JAM = `/Users/jreng/Documents/Poems/dev/jam/jam_gui_basics/`. JUCE = `/Users/jreng/Documents/Poems/JUCE/modules/juce_gui_basics/`. `mac` = `native/jam_ComponentPeer_mac.mm`. `win` = `native/jam_ComponentPeer_windows.cpp`. `NSView` = `native/juce_NSViewComponentPeer_mac.mm`. `Win32` = `native/juce_Windowing_windows.cpp`.

### 1. API

| Need | Module | API | Source | Step |
|---|---|---|---|---|
| Record and release the focus | jam_gui_basics | `Desktop::setFocusedComponent`, `ComponentPeer::handleFocusGain`, `handleFocusLoss` | `windows/jam_ComponentPeer.cpp:303-327` | 1, 2, 3 |
| Give the focus to the modal component | jam_gui_basics | `ModalComponentManager::bringModalComponentsToFront (bool)` | `components/jam_ModalComponentManager.cpp:89-115` | 1, 2, 3 |
| Close the input method of the peer that loses the focus | jam_gui_basics | `ComponentPeer::closeInputMethodContext()` | `windows/jam_ComponentPeer.cpp:687` | 1 |
| Find a peer by its root | jam_gui_basics | `Desktop::getPeerFor (UUID)`, `Desktop::isValidPeer` | `mac:247`, `win:1480` | 2, 3 |
| Know the host type | jam_events | `ApplicationBase::isStandaloneApp()` | `../jam_events/messages/jam_ApplicationBase.cpp:188` | 2 |
| Know the application state | jam_core | `Process::isForegroundProcess()` | `../jam_core/native/jam_Process_mac.mm:24` | 2 |
| Restore a value at scope exit | jam_core | `ScopedValueSetter<ValueType>` | `../jam_core/memory/jam_ScopedValueSetter.h:26-67` | 2, 3 |
| Refresh the cursor | jam_gui_basics | `MouseInputSource::forceMouseCursorUpdate()` | `mouse/jam_MouseInputSource.cpp:356` | 2 |
| Test for a blocking modal | jam_gui_basics | `Component::isCurrentlyBlockedByAnotherModalComponent()`, `getCurrentlyModalComponent()`, `inputAttemptWhenModal()` | `components/jam_Component.cpp:1651, 1660, 1692` | 1, 2, 3 |
| Test for focus on a mouse click | jam_gui_basics | `Component::getMouseClickGrabsKeyboardFocus()` | `components/jam_Component.cpp:1310` | 1, 3 |
| Clear the kiosk component | jam_gui_basics | `Desktop::setKioskModeComponent (nullptr)` | `desktop/jam_Desktop.cpp:435`, `.h:242` | 3 |
| Put a menu in a component | jam_gui_basics | `PopupMenu::Options::withParentComponent (Component*)` | `menus/jam_PopupMenu.h:171`, `menus/jam_PopupMenuWindow.cpp:208-228` | 4 |

### 2. Pattern usage

| Pattern | Exemplar | Use sites | Step |
|---|---|---|---|
| One process-wide focused peer | JUCE `NSView:1764`, `static inline ComponentPeer* currentlyFocusedPeer` | `NSView:1562-1601, 1893-1909` | 2 |
| A peer identity is the root `UUID`, never a pointer | `mac:241-252`, `win:581-595` | Each native callback | 2, 3 |
| Native callback tells the peer through `dispatch…` | `mac:279-331, 637-647` | `mac:193-214` | 2 |
| Message table entry for each Windows message | `win:516-558` | `handleWindowMessage`, `win:1172-1178` | 3 |
| Two handlers share one `dispatch… (UINT message, …)` | `win:1447-1467` | `dispatchKeyDown`, `dispatchKeyUp` | 3 |
| File-local mutable state of a native window family | `menus/jam_PopupMenuWindow.cpp:5-6` | Same file | 3 |
| A content component that is a child of `root` | EVE `Source/EVEView.cpp:932, 153` | Markdown view, message overlay | 4 |

### 3. Names

| Family | Members | Intent | Step |
|---|---|---|---|
| JUCE peer focus | `currentlyFocusedPeer`, `insideToFrontCall`, `sendModalInputAttemptIfBlocked`, `isBlockedByModalComponent` (`NSView:1764, 1766, 1166, 1149`) | The JUCE name for the JUCE concept | 2 |
| `dispatchWindow…` / `dispatchApplication…` | `dispatchWindowBecameKey`, `dispatchWindowFocusLoss`, `dispatchApplicationBecameActive` (`mac:193-197`) | One native event told to the peer. New: `dispatchWindowResignedKey`, `dispatchApplicationFocusChanged` (JUCE `appFocusChanged`) | 2 |
| `set…` of the macOS peer | `setVisible`, `setAlwaysOnTop`, `setVBlankDisplay` (`mac:808, 1004, 218`) | Writes onto a native target. New: `setViewToFront`, `setViewBehind` | 2 |
| `on…` of the Windows peer | `onSetFocus`, `onKillFocus`, `onNcCalcSize` (`win:464-506`) | One message, one handler. New: `onActivate`, `onActivateApp`, `onNcActivate`, `onMouseActivate`, `onPointerActivate` | 3 |
| `dispatch…` of the Windows peer | `dispatchKeyDown`, `dispatchButtonDown` (`win:494-512`) | Shared work of handlers. New: `dispatchSetFocus`, `dispatchAppActivation` (JUCE `handleSetFocus`, `handleAppActivation`) | 3 |
| JUCE Windows activation state | `shouldDeactivateTitleBar`, `shouldIgnoreModalDismiss`, `sendInputAttemptWhenModalMessage`, `MouseActivateFlags`, `gotMouseActivate`, `gotSetFocus`, `mouseActivateFlags` (`Win32:66, 4570, 4240, 4585-4590`) | The JUCE names | 3 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "No non-owning naked pointers as members" | The member is a `UUID`. The peer is found at the use site. | `mac:247`; `windows/jam_ComponentPeer.cpp:309` |
| "No bail-out guards" | Positive nesting with an initialiser in the `if` | `mac:311`, `win:1754-1773` |
| "Aggregate (brace) initialization is ALWAYS preferred" | `const ScopedValueSetter<bool> guard { flag, true };` | `../jam_core/memory/jam_ScopedValueSetter.h:20` |
| "Every defensive guard must name its specific threat" | The check follows a callback that can delete the peer | `win:1480-1486` |
| "Use C++ alternative tokens" | `and`, `or`, `not`; Objective-C `BOOL` compared with `YES` / `NO` | `mac:596, 1040` |

### 5. Extend / Extract

| Need | Owner Module | Existing Abstraction | Proposed Extension / Extraction | Step |
|---|---|---|---|---|
| macOS focus model | jam_gui_basics | `MacComponentPeer` | `currentlyFocusedPeer` and the JUCE gain, loss and application rules | 2 |
| Windows activation model | jam_gui_basics | `WindowsComponentPeer` | The JUCE activation messages and the two activation states | 3 |

EVE gets no focus code. Step 4 uses one existing option.

### 6. Absence

| Need | Query | Result |
|---|---|---|
| `AccessibilityHandler::clearCurrentlyFocusedHandler` (`Win32:3609`) | `workspaceSymbol clearCurrentlyFocusedHandler` | Empty, semantic. JAM has no focused handler to clear. |
| `checkCurrentlyFocusedTopLevelWindow` (`Win32:3949`) | `workspaceSymbol checkCurrentlyFocusedTopLevelWindow` | Empty, semantic. `jam::Window` updates its active state in `focusGained`, `focusLost` and `focusOfChildComponentChanged` (`windows/jam_Window.cpp:130-143`). |
| `juce_repeatLastProcessPriority` (`Win32:3945`) | `workspaceSymbol LastProcessPriority` | Empty, semantic. |
| `keysCurrentlyDown` (`NSView:1895`) | `workspaceSymbol keysCurrentlyDown` | Empty, semantic. `KeyPress::isKeyCurrentlyDown` returns `false` (`keyboard/jam_KeyPress.cpp:191`), so there is no list to clear. |

## Validation Gate
Each step is validated by CONDUCTOR before proceeding to the next — against
MANIFESTO.md (BLESSED), NAMES.md, ~/.carol/CODING.md, and the locked PLAN decisions
(no deviation, no scope drift). @Auditor runs ONCE — never per step — after ARCHITECT's
runtime report (or after the final code step and one verification build, under explicit `no gate`).

## Steps

### Step 1: Shared peer and component focus
**Scope:** JAM `windows/jam_ComponentPeer.cpp`, `components/jam_Component.cpp`

**Action:**

1. `ComponentPeer::handleFocusGain` (`:303-316`): replace the final `else root->grabKeyboardFocus();` with the JUCE branches (`juce_ComponentPeer.cpp:372-378`):

```cpp
        else if (not root->isCurrentlyBlockedByAnotherModalComponent())
            root->grabKeyboardFocus();
        else
            Desktop::getInstance().getModalComponentManager().bringModalComponentsToFront (true);
```

2. `ComponentPeer::handleFocusLoss` (`:318-327`): the cause becomes `Component::focusChangedByMouseClick` (`juce_ComponentPeer.cpp:391`).
3. `Component::grabKeyboardFocus (FocusChangeType, bool)` (`:1335-1336`): the peer that loses the focus closes its input method first (`juce_Component.cpp:2962-2966`). Read the focused component again here, because `grabFocus` can change it:

```cpp
                if (peer->isFocused())
                {
                    if (auto* losing { getCurrentlyFocusedComponent() }; losing != nullptr and losing != this)
                    {
                        if (auto* losingPeer { losing->getPeer() }; losingPeer != nullptr)
                            losingPeer->closeInputMethodContext();
                    }

                    Desktop::getInstance().setFocusedComponent (getUUID(), cause);
                }
```

4. `Component::giveAwayKeyboardFocus` (`:1349-1353`): the same close before the release (`juce_Component.cpp:3034-3037`).
5. Keep `peer->setLastFocusedSubcomponent (getUUID())` before `grabFocus()` (`:1332`). It has no JUCE counterpart. It is the Sprint 222 fix: a refused focus is given later (`jam/carol/SPRINT-LOG.md:314`).
6. `Component::grabKeyboardFocus (FocusChangeType, bool)` (`:1322`): port the click test (`juce_Component.cpp:2984-2985`). It applies at each level of the recursion, so a click in a menu cannot climb past the menu (`jam_PopupMenuWindow.cpp:212`). The outer condition becomes:

```cpp
    const bool canGrabFocus { cause != focusChangedByMouseClick or getMouseClickGrabsKeyboardFocus() };

    if (canGrabFocus and isShowing())
```

**Inventory:** API rows 1, 2, 3, 9, 10. Synthesis rows 1, 2.

**Validation:** the two peer functions match `juce_ComponentPeer.cpp:362-394`, except "Not changed" item 5. `grabKeyboardFocus` matches `juce_Component.cpp:2949-3013`, except item 5 of this step. No new member name.

### Step 2: macOS peer
**Scope:** JAM `native/jam_ComponentPeer_mac.mm`

**Action:**

1. Private members, before `NSView* view { nil };` (`:221`), one value each for the process as in JUCE (`NSView:1764, 1766`): `static inline UUID currentlyFocusedPeer { UUID::none() };` and `static inline int insideToFrontCall { 0 };`.
2. Destructor (`:754`), directly after `notifyPeerDeleted();`. Threat: `addToDesktop` can make a new peer for the same root `UUID` (`jam_Component.cpp:1549-1560`), and a stale value stops its focus gain.

```cpp
    if (currentlyFocusedPeer == getRootComponent())
        currentlyFocusedPeer = UUID::none();
```

3. `isFocused` (`:1038`), JUCE `NSView:1583-1588`. JUCE `isSharedWindow` is JAM `not ownsWindow`:

```cpp
    if (not ownsWindow or not ApplicationBase::isStandaloneApp())
        return currentlyFocusedPeer == getRootComponent();

    return [window isKeyWindow] == YES;
```

4. `grabFocus` (`:1043`), JUCE `NSView:1590-1601`. The JUCE flag `inBecomeKeyWindow` stops a second `makeKeyWindow` during the key change. AppKit already holds that state, so the test is `isKeyWindow`:

```cpp
    if (window != nil)
    {
        if ([window isKeyWindow] == NO and [window canBecomeKeyWindow] == YES)
            [window makeKeyWindow];

        [window makeFirstResponder:view];
        dispatchWindowFocusGain();
    }
```

5. `dispatchWindowFocusGain` (`:1273`) and `dispatchWindowFocusLoss` (`:1293`), JUCE `NSView:1562-1581`:

```cpp
void MacComponentPeer::dispatchWindowFocusGain()
{
    if (currentlyFocusedPeer != getRootComponent())
    {
        if (auto* previous { Desktop::getInstance().getPeerFor (currentlyFocusedPeer) }; previous != nullptr)
            static_cast<MacComponentPeer*> (previous)->handleFocusLoss();

        currentlyFocusedPeer = getRootComponent();
        handleFocusGain();
    }
}

void MacComponentPeer::dispatchWindowFocusLoss()
{
    if (currentlyFocusedPeer == getRootComponent())
    {
        currentlyFocusedPeer = UUID::none();
        handleFocusLoss();
    }
}
```

6. `dispatchWindowBecameKey` (`:1278`), JUCE `NSView:1212-1216, 2763-2771`. The first responder test stays: the plugin root is a child peer of the same window (`../jam_audio_processors/view/jam_PluginEditor.cpp:156`), and an unconditional grab takes the first responder from it. With one peer in the window the result is the JUCE result.

```cpp
    if (canBecomeKeyWindow())
    {
        handleBroughtToFront();

        if ([window firstResponder] == window)
            grabFocus();
        else if ([window firstResponder] == view)
            dispatchWindowFocusGain();
    }
    else if (const auto* root { ComponentRegistry::getInstance().find (getRootComponent()) }; root != nullptr and not root->isVisible())
    {
        [window orderOut:nil];
    }
```

7. New public `dispatchWindowResignedKey` (JUCE `resignKey`, `NSView:1271-1275`) and new private `sendModalInputAttemptIfBlocked` (`NSView:1166-1192`). The delegate method `windowDidResignKey:` (`:643-647`) and the view method `windowDidResignKey:` (`:287-291`) both call `dispatchWindowResignedKey`. The delegate serves a peer that owns its window. The view serves a child peer (`dispatchMovedToWindow`, `:1251-1271`). Thus each peer gets the event one time.

```cpp
void MacComponentPeer::dispatchWindowResignedKey()
{
    dispatchWindowFocusLoss();
    sendModalInputAttemptIfBlocked();
}

void MacComponentPeer::sendModalInputAttemptIfBlocked()
{
    if (isBlockedByModalComponent())
    {
        auto* modal { Component::getCurrentlyModalComponent() };

        if (auto* modalPeer { modal->getPeer() }; modalPeer != nullptr and (modalPeer->getStyleFlags() & windowIsTemporary) != 0)
        {
            if ([NSApp keyWindow] != static_cast<MacComponentPeer*> (modalPeer)->window)
                modal->inputAttemptWhenModal();
        }
    }
}
```

8. Application focus, JUCE `appFocusChanged` (`NSView:1893-1909`), called for became-active, resigned-active and will-unhide (`juce_MessageManager_mac.mm:285-292`). Replace `dispatchApplicationBecameActive` with `dispatchApplicationFocusChanged`. The view methods `applicationDidBecomeActive:`, `applicationDidResignActive:` and `applicationWillUnhide:` each call it, with no first responder test. The constructor (`:704`) registers the three notifications (`NSApplicationDidBecomeActiveNotification`, `NSApplicationDidResignActiveNotification`, `NSApplicationWillUnhideNotification`). The destructor already removes all observers (`:765`).

```cpp
void MacComponentPeer::dispatchApplicationFocusChanged()
{
    if (currentlyFocusedPeer == getRootComponent())
    {
        if (Process::isForegroundProcess())
        {
            handleFocusGain();
            Desktop::getInstance().getModalComponentManager().bringModalComponentsToFront (true);
        }
        else
        {
            handleFocusLoss();
        }
    }
}
```

9. `toFront` (`:1015`), JUCE `NSView:611-648`. The order of the child views is one responsibility, in a new private `setViewToFront`:

```cpp
void MacComponentPeer::setViewToFront()
{
    NSView* superview { [view superview] };
    NSMutableArray* subviews { [NSMutableArray arrayWithArray:[superview subviews]] };

    if ([subviews lastObject] != view)
    {
        [view retain];
        [subviews removeObject:view];
        [subviews addObject:view];
        [superview setSubviews:subviews];
        [view release];
    }
}

void MacComponentPeer::toFront (bool takeKeyboardFocus)
{
    if (not ownsWindow)
        setViewToFront();

    const auto* root { ComponentRegistry::getInstance().find (getRootComponent()) };

    if (window != nil and root != nullptr and root->isVisible())
    {
        const ScopedValueSetter<int> toFrontScope { insideToFrontCall, insideToFrontCall + 1 };

        if (takeKeyboardFocus and [window canBecomeKeyWindow] == YES)
            [window makeKeyAndOrderFront:nil];
        else
            [window orderFront:nil];

        if (insideToFrontCall <= 1)
        {
            Desktop::getInstance().getMouseInputSource().forceMouseCursorUpdate();
            handleBroughtToFront();
        }
    }
}
```

   `insideToFrontCall` threat: a `broughtToFront` callback that calls `toFront` on a peer, its own or another one.

10. `setVisible` (`:808`), JUCE `NSView:337-360`. When a window is shown, the order call runs inside `const ScopedValueSetter<int> toFrontScope { insideToFrontCall, insideToFrontCall + 1 };`, and `handleBroughtToFront()` follows after that scope ends. When a child peer is hidden and its view is the first responder, call `[window makeFirstResponder:nil]` before `setHidden:YES`.
11. New public `isBlockedByModalComponent`, JUCE `NSView:1149-1162`. It replaces `root->isCurrentlyBlockedByAnotherModalComponent()` in the window methods `canBecomeKeyWindow` (`:592-597`) and `canBecomeMainWindow` (`:599-604`), as JUCE does (`NSView:2735-2751`). Item 7 uses it too. The last test is a JAM condition. The menu of Step 4 is in the root peer, and the root peer is in the window of the main peer. Without the test, the main window cannot become key while the Finder is open.

```cpp
bool MacComponentPeer::isBlockedByModalComponent() const
{
    const auto* root { ComponentRegistry::getInstance().find (getRootComponent()) };
    const auto* modal { Component::getCurrentlyModalComponent() };

    if (insideToFrontCall == 0
        and root != nullptr
        and modal != nullptr
        and not root->isParentOf (modal)
        and root->isCurrentlyBlockedByAnotherModalComponent())
    {
        const auto* modalPeer { static_cast<const MacComponentPeer*> (modal->getPeer()) };
        return modalPeer == nullptr or modalPeer->window != window;
    }

    return false;
}
```

12. `toBehind` (`:1026`), JUCE `NSView:650-687`. A child peer calls a new private `setViewBehind` with the view of `other`. The window branch also needs a visible root, as in JUCE.

```cpp
void MacComponentPeer::setViewBehind (NSView* otherView)
{
    NSView* superview { [view superview] };
    NSMutableArray* subviews { [NSMutableArray arrayWithArray:[superview subviews]] };
    const NSUInteger otherViewIndex { [subviews indexOfObject:otherView] };

    if (otherViewIndex != NSNotFound and [subviews indexOfObject:view] > otherViewIndex)
    {
        [view retain];
        [subviews removeObject:view];
        [subviews insertObject:view atIndex:otherViewIndex];
        [superview setSubviews:subviews];
        [view release];
    }
}
```

**Inventory:** API rows 2, 4, 5, 6, 7, 8, 9. Pattern rows 1, 2, 3. Name rows 1, 2, 3. Synthesis rows 1 to 5. Use sites with a changed meaning of `isFocused` or `grabFocus`, both as in JUCE: `mouse/jam_MouseInputSource.cpp:155`, `mouse/jam_DragAndDropContainer.cpp:96, 310` (`juce_DragAndDropContainer.cpp:71, 255`).

**Validation:** compare each function with its JUCE lines. `handleFocusGain` and `handleFocusLoss` have no caller in this file outside items 5 and 8 (`ling findReferences`). `isBlockedByModalComponent` has three callers. No first responder is taken from a child peer. No stored peer pointer.

### Step 3: Windows peer
**Scope:** JAM `native/jam_ComponentPeer_windows.cpp`

**Action:**

1. File scope, after `winPeerDefaultDpi` (`:14`): `static bool shouldDeactivateTitleBar { true };` (`Win32:66`).
2. Private members, after `isTrackingNonClientLeave` (`:568`):

```cpp
    enum MouseActivateFlags : uint8_t
    {
        gotMouseActivate = 1 << 0,
        gotSetFocus = 1 << 1
    };

    uint8_t mouseActivateFlags { 0 };
    bool shouldIgnoreModalDismiss { false };
```

3. `convertWinExStyleFlags` (`:249-250`): remove `WS_EX_NOACTIVATE`. JUCE does not set it (`Win32:2178-2185`). `onMouseActivate` (item 9) and `SW_SHOWNA` (`:700`) keep a menu from taking the activation.
4. `setAlwaysOnTop` (`:1014`), `toFront` (`:1031`) and `grabFocus` (`:1067`): `const ScopedValueSetter<bool> titleBarScope { shouldDeactivateTitleBar, (getStyleFlags() & windowIsTemporary) == 0 };` (`Win32:1531-1598`).
5. `setMinimised`, `setFullScreen`, `toFront`, `toBehind` and `grabFocus`: `const ScopedValueSetter<bool> ignoreDismissScope { shouldIgnoreModalDismiss, true };` (`Win32:1430, 1452, 1548, 1568, 1594`).
6. `setMinimised` (`:834`): call `ShowWindow` only when `shouldBeMinimised != isMinimised()` (`Win32:1432-1433`). JAM restores the window on each call now. `toFront`: first `setMinimised (false);`. When `takeKeyboardFocus` is false, call `handleBroughtToFront()` after `SetWindowPos` (`Win32:1546-1564`).
7. `toBehind` (`:1042`): first `setMinimised (false);`. Then use the JUCE topmost rule (`Win32:1574-1579`): the same `isAlwaysOnTop()` for both roots → behind `otherHwnd`; only the other root is on top → `HWND_TOP`; otherwise no change.
8. `onSetFocus` (`:1216`), `onKillFocus` (`:1223`), JUCE `Win32:3914-3939, 3593-3612, 4240-4251`. `handleBroughtToFront` moves from `onSetFocus` to `dispatchAppActivation`.

```cpp
LRESULT WindowsComponentPeer::onSetFocus (WPARAM, LPARAM)
{
    mouseActivateFlags |= gotSetFocus;

    if ((mouseActivateFlags & gotMouseActivate) == 0)
        dispatchSetFocus();

    return 0;
}

void WindowsComponentPeer::dispatchSetFocus()
{
    ModifierKeys::setCurrentModifiers (queryCurrentWinModifiers (0, 0));
    handleFocusGain();
}

LRESULT WindowsComponentPeer::onKillFocus (WPARAM, LPARAM)
{
    handleFocusLoss();

    if (const auto* modal { Component::getCurrentlyModalComponent() }; modal != nullptr)
    {
        if (const auto* modalPeer { modal->getPeer() }; modalPeer != nullptr and (modalPeer->getStyleFlags() & windowIsTemporary) != 0)
            sendInputAttemptWhenModalMessage();
    }

    return 0;
}

void WindowsComponentPeer::sendInputAttemptWhenModalMessage()
{
    const auto* root { ComponentRegistry::getInstance().find (getRootComponent()) };

    if (root != nullptr and root->isCurrentlyBlockedByAnotherModalComponent())
    {
        auto* modal { Component::getCurrentlyModalComponent() };

        if (auto* owner { modal->getPeer() }; owner != nullptr and not static_cast<WindowsComponentPeer*> (owner)->shouldIgnoreModalDismiss)
            modal->inputAttemptWhenModal();
    }
}
```

9. `WM_MOUSEACTIVATE` → `onMouseActivate`, `WM_POINTERACTIVATE` → `onPointerActivate` (`Win32:3970-3980`). Both reset `mouseActivateFlags` to 0 and return `MA_NOACTIVATE` when the root does not grab the focus on a click. Otherwise both return `DefWindowProcW`. Only `onMouseActivate` sets `gotMouseActivate`, and only when this peer will get the mouse message that releases it:

```cpp
    const DWORD position { GetMessagePos() };
    const POINT cursor { GET_X_LPARAM (position), GET_Y_LPARAM (position) };
    const bool isMouseDownPending { LOWORD (lParam) == HTCLIENT
                                    and messageTable[HIWORD (lParam)] != nullptr
                                    and WindowFromPoint (cursor) == hwnd };

    if (isMouseDownPending)
        mouseActivateFlags |= gotMouseActivate;
```

   Threat of each test, because a deferred focus that nothing releases leaves the window with no keyboard:
   - `HTCLIENT`: a click on the caption or a border sends a non-client message, and `dispatchButtonDown` does not run (`:1698-1718`).
   - `messageTable`: JAM has no `WM_XBUTTONDOWN` entry (`:516-558`).
   - `WindowFromPoint`: `DefWindowProcW` sends the message of a child window to its parent, and the plugin root is a child peer of the main window (`jam_PluginEditor.cpp:156`). JUCE does not have two of its peers in one window. The test uses the raw physical point, so no conversion can move it.
10. `dispatchButtonDown` (`:1320`): the release goes after the closing brace of `if (not isTouchSynthesizedMouseEvent())`, so it runs for each button-down message (`Win32:2579-2582`). Threat: this file has no `WM_TOUCH` or `WM_POINTER` handling, so a release inside the block never comes for a touch. JUCE returns before its release for a touch (`Win32:2562`), because it handles the touch in another message. This is a stated difference. Threat of `isValidPeer`: the mouse event can delete the peer.

```cpp
    if (Desktop::getInstance().isValidPeer (this)
        and std::exchange (mouseActivateFlags, uint8_t { 0 }) == (gotMouseActivate | gotSetFocus))
        dispatchSetFocus();
```

11. `WM_ACTIVATE` → `onActivate` (`Win32:3953-3960`): `WA_ACTIVE` and `WA_CLICKACTIVE` call `dispatchAppActivation (wParam)` and return 0. Otherwise return `DefWindowProcW`. `dispatchAppActivation` is JUCE `handleAppActivation` (`Win32:3385-3415`):

```cpp
void WindowsComponentPeer::dispatchAppActivation (WPARAM wParam)
{
    const UUID rootUuid { getRootComponent() };
    auto& registry { ComponentRegistry::getInstance() };
    ModifierKeys::setCurrentModifiers (queryCurrentWinModifiers (0, 0));

    if (isMinimised())
    {
        if (auto* root { registry.find (rootUuid) }; root != nullptr)
            root->repaint();

        handleMovedOrResized();
    }

    auto* root { Desktop::getInstance().isValidPeer (this) ? registry.find (rootUuid) : nullptr };

    if (root != nullptr)
    {
        const auto* underMouse { root->getComponentAt (root->getMouseXYRelative()) };
        const auto* target { underMouse != nullptr ? underMouse : root };

        if (not target->isCurrentlyBlockedByAnotherModalComponent())
            handleBroughtToFront();
        else if (LOWORD (wParam) == WA_CLICKACTIVE)
            Component::getCurrentlyModalComponent()->inputAttemptWhenModal();
        else
            Desktop::getInstance().getModalComponentManager().bringModalComponentsToFront (true);
    }
}
```

12. `WM_ACTIVATEAPP` → `onActivateApp` (`Win32:3941-3951`): `wParam == FALSE` → `Desktop::getInstance().setKioskModeComponent (nullptr);`. Return 0.
13. `WM_NCACTIVATE` → `onNcActivate` (`Win32:3962-3968`):

```cpp
    const WPARAM isActive { wParam == FALSE and not shouldDeactivateTitleBar ? static_cast<WPARAM> (TRUE) : wParam };
    return DefWindowProcW (hwnd, WM_NCACTIVATE, isActive, lParam);
```

14. Add the five messages to `messageTable`. Each one is below its size, `WM_DPICHANGED + 1`.

**Inventory:** API rows 2, 4, 7, 9, 10, 11. Pattern rows 2, 4, 5, 6. Name rows 4, 5, 6. Synthesis rows 2 to 5.

**Validation:** compare each function with its JUCE lines. Each new `on…` has one declaration, one table entry and one body. This Mac cannot compile the file: CONDUCTOR reads each API signature that the step calls. The open debt `DEBT-20261105T000000` (Windows runtime test) covers the runtime check.

### Step 4: The Finder menu in the terminal root
**Scope:** EVE `Source/EVEView.cpp`

**Action:** in `showMenu` (`:1025-1028`), add `.withParentComponent (&root)` to the `jam::PopupMenu::Options()` chain. No other change.

**Reason:** JUCE gives a menu window `windowIgnoresKeyPresses` (`juce_PopupMenu.cpp:387-389`), so it never becomes key. In a standalone application `isFocused` is then false. With exact parity, a component in a menu window cannot hold the keyboard focus on macOS, in JUCE or in JAM. The JUCE API for a menu that holds a focused component is the parent component (`juce_PopupMenu.cpp:370-373`). The menu is then in the peer of `root`, which has the focus.

**Cost, for ARCHITECT:**

1. The Finder loses its own glass window. `scheduleWindowBlur` runs only for a desktop menu (`jam_PopupMenuWindow.cpp:226-227`). A child menu fills `popupMenuBackgroundColourId` (`:317-318`). Ruling 67 names the glass: *"we also have our own PopupMenu wrapper, since take over chrome with glass, already cross platform"*. Ruling 68 asks about the key flag of the menu window: *"this ours, what stopping us to set not to ignore keypress?"*. To clear that flag keeps the glass, and it is a difference from JUCE. The newest ruling is JUCE parity, so the plan uses the parent component.
2. The Finder stays in the EVE bounds. Its height is already limited to them (`EVEView.cpp:1019-1021`). Its width becomes 12 px and two times `popupMenuBorderSize` smaller than now: a child menu keeps a margin of 24 px (`jam_PopupMenuWindow.cpp:797, 806, 812`), and the present width keeps two times the `--padding` of 6 (`EVEView.cpp:1016-1018`, `style.css:1385`). SPEC.md:709-710 says *"the full terminal width under the prompt row"*. Approval of this plan accepts that margin.
3. The EVE window stays the active window while the Finder is open.

**Inventory:** API row 12. Pattern row 7.

**Validation:** SPEC.md:701-710 (host `jam::PopupMenu`, under the prompt row, the width of Cost 2). The menu closes when EVE goes to the background (`jam_PopupMenuWindow.cpp:478-485`). `finder.grabKeyboardFocus()` (`:1034`) records the focus, because `root` is a child peer and is `currentlyFocusedPeer`.

### Step 5: Contract corrections
**Scope:** JAM `components/jam_Component.h`, `components/jam_Component.cpp`, `native/jam_ComponentPeer_mac.mm`, `native/jam_ComponentPeer_windows.cpp`

ARCHITECT: *"fix this"*, for the destructor cleanup and the function lengths, and the `/contract` command. Where this step differs from Step 1 item 3, Step 2 item 8 or Step 3 item 1, this step holds.

**Action:**

1. `Component::grabKeyboardFocus`: the part that takes the focus becomes the private `takeKeyboardFocus (FocusChangeType)`, as in JUCE (`juce_Component.cpp:2949-2980`).
2. `~MacComponentPeer`: no assignment to a member. No `vBlankDevice.stop()`: the device stops in its own destructor (`jam_VBlankDevice.cpp:10-13`).
3. `MacComponentPeer` constructor: a new static `createMacWindow` makes the native window (JUCE `createWindowInstance`, `juce_NSViewComponentPeer_mac.mm:248`). One selector, `applicationFocusChanged:`, serves the three application notifications.
4. `MacPeerViewClass` and `MacWindowDelegateClass`: the methods go into groups `add…Methods()`. Exemplar: `MacAccessibilityElementClass` (`native/jam_Accessibility_mac.mm:382-411`). Two static templates replace the repeated bodies.
5. Windows `setFullScreen`: a new private `setWindowFrame` writes the style and the bounds for both directions.
6. Windows `shouldDeactivateTitleBar`: from file scope to a private static member. Only members use it (CODING.md, narrowest scope).

**Validation:** each function in items 1 to 5 has 30 lines or fewer. No selector is lost. The order of the native calls in the destructor stays.

### Step 6: Finder open lag
**Scope:** JAM `jam_core/threads/jam_ThreadPoolJobs.h`, `jam_core/document/jam_Document.h`, `jam_core/document/jam_Document.cpp`, `jam_core/document/jam_DirectoryDocument.cpp`

**Order.** ARCHITECT: *"why now opening finder there's lag, sometimes 1-2s. previously it was subsecond"*, *"build permission granted. NO REGRESSION"*, `/go`.

**Evidence.** `scout`, Debug build with `CAST_PROFILE`, three Finder opens on the home directory (`benchmark/finder-open-debug-sample.md`). One sample is 1 ms.
- `FinderIndex::handleAsyncUpdate` holds the message thread for 35,164 of 38,776 samples. `ThreadPoolJobs::addPendingJobs` is 34,756 of them.
- JAM commit `34ff787aa` (2026-12-24) added the cause: `std::count_if` over the whole `jobs` map (`jam_ThreadPoolJobs.h:388`) in each `setJob` and each `removeJob`. Finished jobs stay in the map until the owner reads them, so the map grows while the message thread is busy, and the cost is quadratic.
- `CacheJob::runJob` takes 2,009 samples before the first cached open can show. `Document::read` is 1,933 of them. `Document::preprocess` (`jam_Document.cpp:414`) decodes the 80 MB file one code point at a time. This cost is older than the regression.
- `preprocess` is also not correct for file names. It changes a carriage return in a name to a new line, so the cached line is not the line that `SwapJob` wrote.

**Action:**
1. `ThreadPoolJobs`: new private member `jam::Array<int> unfinishedRows`, after `pendingRows`. It has the rows whose job the pool has and that were unfinished at the last look. It has no more rows than the pool has threads, plus the replacements that start directly.
2. New private `addJobToPool (pool, row)`: adds the row with `addIfNotAlreadyThere`, then calls `pool.addJob (jobs.at (row).get(), false)`. The three `pool.addJob` sites use it.
3. `addPendingJobs`: `unfinishedRows.removeIf` removes the finished rows. Then the loop starts waiting jobs while `unfinishedRows.size() < pool.getNumThreads()`. The rule "a finished job does not count" stays.
4. `removeJobFromPool`: `unfinishedRows.removeFirstMatchingValue (row)`, because the job of that row leaves the map. `removeAllJobsFromPool`: `unfinishedRows.clear()`.
5. `Document`: new `bool read (std::string_view stored)`, which restores the element tree. `read (sourceText, stored)` calls `addSource (preprocess (sourceText))`, then the new function.
6. `DirectoryDocument::read`: `addSource (paths)`, then `Document::read (stored)`. No `preprocess`.

**Inventory:** API `jam::Array::{addIfNotAlreadyThere, removeFirstMatchingValue, removeIf, clear}` (`jam_Array.h:486, 683, 717`), `Document::addSource (std::string_view)` (`jam_Document.cpp:268`). Name family `pendingRows`, `pendingJobs`, `addPendingJobs`, `Document::read`. Extend, not extract. The other callers of the two-argument `read` do not change (`ling findReferences`: Json, Xml, Markdown, Mermaid, Css, Html).

**Validation:** the same `scout` manifest again. The message thread is free during the walk, and the first cached open shows below one second in Debug.

## Verification

1. No build runs during the steps. CONDUCTOR reads each step.
2. ARCHITECT's runtime report on macOS:
   - Ctrl+F, then type with no click. Escape returns the focus to the terminal.
   - Open the Finder, switch the application away and back. The terminal has the focus. As in JUCE, a child peer records the focus while the application is inactive (`NSView:1583-1588`).
   - A combo box menu opens and closes. A submenu closes with Left arrow.
   - The settings sheet opens and closes, and the terminal gets the focus back.
   - A drag to another window.
   - END still gives the focus to its panes.
3. After the report: one clean Debug build of EVE before @Auditor, one after it.
4. Windows: the runtime test is `DEBT-20261105T000000`.

## BLESSED Alignment

- **Bound:** the focused peer is a `UUID`. The peer clears it in its destructor.
- **Lean:** no new class and no new file. Each function keeps one job.
- **Explicit:** JUCE names for JUCE concepts. Each guard names its threat.
- **SSOT:** one value, `currentlyFocusedPeer`, tells which macOS peer has the focus. Windows asks the system (`GetFocus`).
- **Stateless:** the new states are the native activation states of JUCE, scoped by RAII. No component copies them.
- **Encapsulation:** the peer handles native focus. EVE only names the parent of the menu.
- **Deterministic:** the focus gain and loss run one time for each change of peer.

## Risks / Open Questions

- None open. The cost of Step 4 is part of the approval.
