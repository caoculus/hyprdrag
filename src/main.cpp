#define WLR_USE_UNSTABLE

#include <unistd.h>

#include <hyprland/src/includes.hpp>
#include <hyprland/src/version.h>

#include <hyprland/src/Compositor.hpp>
#include <hyprland/src/event/EventBus.hpp>
#include <hyprland/src/layout/LayoutManager.hpp>
#include <hyprland/src/managers/EventManager.hpp>
#include <hyprland/src/managers/input/InputManager.hpp>

#include "globals.hpp"

// Do NOT change this function.
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

// Callback storage
static CHyprSignalListener mouseMoveCallback = nullptr;
static CHyprSignalListener mouseButtonCallback = nullptr;

// State tracking variables
static bool wasCurrentlyDragging = false;
static bool wasMoving = false;
static PHLWINDOW lastDraggedWindow = nullptr;

// Cached string constants
static constexpr const char* EVENT_DRAG_MOVE_START      = "hyprdrag-movestart";
static constexpr const char* EVENT_DRAG_MOVE_STOP       = "hyprdrag-movestop";
static constexpr const char* EVENT_DRAG_RESIZE_START    = "hyprdrag-resizestart";
static constexpr const char* EVENT_DRAG_RESIZE_STOP     = "hyprdrag-resizestop";
static constexpr const char* TAG_DRAGGING_MOVE          = "hyprdrag-move";
static constexpr const char* TAG_DRAGGING_RESIZE        = "hyprdrag-resize";
static constexpr const char* TAG_REMOVE_DRAGGING_MOVE   = "-hyprdrag-move";
static constexpr const char* TAG_REMOVE_DRAGGING_RESIZE = "-hyprdrag-resize";

static void handleDragEvent(PHLWINDOW window, bool isMoving, bool isStart) {
    if (!window) {
        return;
    }

    std::string address = std::format("0x{:x}", reinterpret_cast<uintptr_t>(window.get()));

    // [isStart][isMoving] indexing
    static constexpr const char* events[2][2] = {
        {EVENT_DRAG_RESIZE_STOP, EVENT_DRAG_MOVE_STOP},     // end events
        {EVENT_DRAG_RESIZE_START, EVENT_DRAG_MOVE_START}  // start events
    };

    static constexpr const char* tags[2][2] = {
        {TAG_REMOVE_DRAGGING_RESIZE, TAG_REMOVE_DRAGGING_MOVE}, // end tags
        {TAG_DRAGGING_RESIZE, TAG_DRAGGING_MOVE}                // start tags
    };

    // Send IPC event
    g_pEventManager->postEvent(SHyprIPCEvent{events[isStart][isMoving], address});

    // Tag the window using hyprctl
    std::string tagCommand = std::format("tagwindow {} address:{}", tags[isStart][isMoving], address);
    HyprlandAPI::invokeHyprctlCommand("dispatch", tagCommand);
}

static void handleDragEnd() {
    if (!lastDraggedWindow) {
        return;
    }

    handleDragEvent(lastDraggedWindow, wasMoving, false);
    lastDraggedWindow = nullptr;
}

void onMouseMove(Vector2D coords, Event::SCallbackInfo &info) {
    const auto dragMode = g_layoutManager->dragController()->mode();
    const bool isMoving = dragMode == MBIND_MOVE;
    const auto currentDragTarget = g_layoutManager->dragController()->target();
    const bool isCurrentlyDragging = currentDragTarget != nullptr;

    if (isCurrentlyDragging && !wasCurrentlyDragging) { // Drag started
        wasMoving = isMoving;
        if (const auto w = currentDragTarget->window()) {
            lastDraggedWindow = w;
            handleDragEvent(w, isMoving, true);
        }
    } else if (!isCurrentlyDragging && wasCurrentlyDragging) { // Drag ended
        handleDragEnd();
    }

    wasCurrentlyDragging = isCurrentlyDragging;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string HASH = __hyprland_api_get_hash();
    const std::string CLIENTHASH = __hyprland_api_get_client_hash();

    if (HASH != CLIENTHASH) {
        throw std::runtime_error("[hyprdrag] Version mismatch");
    }

    // Register mouse move callback instead of drag callbacks
    mouseMoveCallback =
        Event::bus()->m_events.input.mouse.move.listen(onMouseMove);

    return {"hyprdrag", "Window move/resize interaction plugin", "yz778", "0.1.3"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    mouseMoveCallback = nullptr;
    wasCurrentlyDragging = false;
    lastDraggedWindow = nullptr;
}
