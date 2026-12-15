#pragma once

#include <cstdint>

#define LOADINGFLOW_API_VERSION 1u

#if defined(_WIN32)
#	if defined(LOADINGFLOW_BUILD_DLL)
#		define LOADINGFLOW_API __declspec(dllexport)
#	else
#		define LOADINGFLOW_API
#	endif
#else
#	define LOADINGFLOW_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum LoadingFlowDoorFlags : std::uint32_t
{
	kLF_DoorFlag_None              = 0u,
	kLF_DoorFlag_IsAutoOrFrameless = 1u << 0,
	kLF_DoorFlag_IsLocked          = 1u << 1,
	kLF_DoorFlag_DestIsInterior    = 1u << 2,
	kLF_DoorFlag_SameCell          = 1u << 3,
	kLF_DoorFlag_ExcludedCell      = 1u << 4,
	kLF_DoorFlag_SlowCellFallback  = 1u << 5,
	kLF_DoorFlag_UsePocketCopies   = 1u << 6,
	kLF_DoorFlag_PluginDisabled    = 1u << 7,
	kLF_DoorFlag_TransitionBusy    = 1u << 8,
	kLF_DoorFlag_SuppressEnabled   = 1u << 9,
	kLF_DoorFlag_NoBlackFreeze     = 1u << 10,
};

enum LoadingFlowTransitionFlags : std::uint32_t
{
	kLF_Transition_Default             = 0u,
	kLF_Transition_SkipInterceptor     = 1u << 0,
	kLF_Transition_IgnoreSlowFallback  = 1u << 1,
	kLF_Transition_IgnoreExcludedCells = 1u << 2,
};

enum LoadingFlowEventType : std::uint32_t
{
	kLF_Event_Armed           = 1u,
	kLF_Event_MenuSuppressed  = 2u,
	kLF_Event_Cut             = 3u,
	kLF_Event_FallbackTimeout = 4u,
	kLF_Event_Disarmed        = 5u,
};

enum LoadingFlowStateFlags : std::uint32_t
{
	kLF_State_Ready             = 1u << 0,
	kLF_State_PluginEnabled     = 1u << 1,
	kLF_State_SuppressArmed     = 1u << 2,
	kLF_State_MenuSuppressed    = 1u << 3,
	kLF_State_HoldActive        = 1u << 4,
	kLF_State_PresentSuppressed = 1u << 5,
	kLF_State_PocketActive      = 1u << 6,
};

struct LoadingFlowDoorContext
{
	std::uint32_t structSize;          // caller sets to sizeof(LoadingFlowDoorContext)
	std::uint32_t apiVersion;          // filled with LOADINGFLOW_API_VERSION
	std::uint32_t sourceDoorFormID;    // activated door FormID (or cloned pocket door)
	std::uint32_t effectiveDoorFormID; // underlying real door FormID
	std::uint32_t fromCellFormID;      // player current cell FormID (0 if unavailable)
	std::uint32_t destCellFormID;      // resolved destination cell FormID (0 if unresolved)
	std::uint32_t policyFlags;         // LoadingFlowDoorFlags bitmask
	std::uint32_t lastLoadMs;          // cached historical load time in ms (0 if unknown)
	std::uint32_t predictedWindowMs;   // adaptive or configured transition window in ms
	float         telPos[3];           // teleport destination position
	float         telRot[3];           // teleport destination rotation (radians)
};

struct LoadingFlowTransitionEvent
{
	std::uint32_t structSize;     // sizeof(LoadingFlowTransitionEvent)
	std::uint32_t eventType;      // LoadingFlowEventType
	std::uint32_t fromCellFormID; // origin cell FormID
	std::uint32_t destCellFormID; // target cell FormID (or actual cell on Cut)
	std::uint32_t doorFormID;     // door FormID if triggered via door (0 if external/global)
	std::uint32_t elapsedMs;      // ms elapsed since transition armed
	std::uint32_t windowMs;       // active suppression window in ms
	std::uint32_t suppressed;     // 1 if LoadingMenu was suppressed, else 0
};

// Return true to take ownership / defer activation (LoadingFlow skips Arm and vanilla Activate).
// Return false to let LoadingFlow continue its normal transition path.
// Always called on the main game thread inside TESObjectDOOR::Activate.
typedef bool (*LoadingFlow_DoorInterceptorFn)(
	const LoadingFlowDoorContext* a_ctx,
	void*                         a_userData);

// Always called on the main game thread.
typedef void (*LoadingFlow_TransitionEventFn)(
	const LoadingFlowTransitionEvent* a_event,
	void*                             a_userData);

// Thread-safe queries.
LOADINGFLOW_API std::uint32_t LoadingFlow_GetApiVersion();
LOADINGFLOW_API std::uint32_t LoadingFlow_GetStateFlags();
LOADINGFLOW_API std::uint32_t LoadingFlow_GetCellLoadTimeMs(std::uint32_t a_cellFormID);

// Main-thread-only query for a door reference's teleport destination and LoadingFlow policy.
LOADINGFLOW_API bool LoadingFlow_QueryDoorPolicy(
	std::uint32_t           a_doorFormID,
	LoadingFlowDoorContext* a_outCtx);

// Thread-safe registration (pass nullptr to clear). Only one companion door interceptor is active.
LOADINGFLOW_API bool LoadingFlow_SetDoorInterceptor(
	LoadingFlow_DoorInterceptorFn a_fn,
	void*                         a_userData);

// Thread-safe listener registration; returns non-zero token on success, 0 on failure.
LOADINGFLOW_API std::uint32_t LoadingFlow_AddTransitionListener(
	LoadingFlow_TransitionEventFn a_fn,
	void*                         a_userData);

LOADINGFLOW_API bool LoadingFlow_RemoveTransitionListener(std::uint32_t a_token);

// Main-thread-only: trigger LoadingFlow's normal door transition (Arm + original Activate),
// bypassing the door interceptor to avoid recursion.
LOADINGFLOW_API bool LoadingFlow_TriggerDoorTransition(
	std::uint32_t a_doorFormID,
	std::uint32_t a_flags);

// Main-thread-only: arm LoadingMenu suppression / freeze / adaptive watchdog for an externally
// initiated cell transition (e.g., companion-managed teleport or cell hand-over).
LOADINGFLOW_API bool LoadingFlow_ArmExternalTransition(
	std::uint32_t a_destCellFormID,
	std::uint32_t a_doorFormID,
	std::uint32_t a_flags);

// Main-thread-only: explicitly disarm an active suppression/freeze state.
LOADINGFLOW_API bool LoadingFlow_DisarmTransition(const char* a_reason);

// Convenience function pointer types for GetProcAddress consumers.
typedef std::uint32_t (*PFN_LoadingFlow_GetApiVersion)();
typedef std::uint32_t (*PFN_LoadingFlow_GetStateFlags)();
typedef std::uint32_t (*PFN_LoadingFlow_GetCellLoadTimeMs)(std::uint32_t);
typedef bool (*PFN_LoadingFlow_QueryDoorPolicy)(std::uint32_t, LoadingFlowDoorContext*);
typedef bool (*PFN_LoadingFlow_SetDoorInterceptor)(LoadingFlow_DoorInterceptorFn, void*);
typedef std::uint32_t (*PFN_LoadingFlow_AddTransitionListener)(LoadingFlow_TransitionEventFn, void*);
typedef bool (*PFN_LoadingFlow_RemoveTransitionListener)(std::uint32_t);
typedef bool (*PFN_LoadingFlow_TriggerDoorTransition)(std::uint32_t, std::uint32_t);
typedef bool (*PFN_LoadingFlow_ArmExternalTransition)(std::uint32_t, std::uint32_t, std::uint32_t);
typedef bool (*PFN_LoadingFlow_DisarmTransition)(const char*);

#ifdef __cplusplus
}
#endif
