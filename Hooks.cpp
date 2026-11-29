//I implemented interception of virtual functions for an entire class (`hkbClipGenerator::Activate` and `Update`) via the virtual function table (vtable).
// I also added a rate limit to prevent overloading, and every step is now recorded in the logs.

#include "Hooks.h"
#include "Offsets.h"

#include <atomic>
#include <chrono>

namespace Hooks
{

	using tClipActivate = void (*)(RE::hkbClipGenerator*, const RE::hkbContext&);
	using tClipUpdate = void (*)(RE::hkbClipGenerator*, const RE::hkbContext&, float);

	static tClipActivate g_origActivate = nullptr;
	static tClipUpdate g_origUpdate = nullptr;


	static std::atomic<int64_t> g_lastUpdateMs{ 0 };

	static void DrainQueue()
	{
		// Rate limit- no more than 200 times/sec
		const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now().time_since_epoch())
		                        .count();
		int64_t prev = g_lastUpdateMs.load(std::memory_order_relaxed);
		if (now - prev < 5)
			return;
		if (!g_lastUpdateMs.compare_exchange_strong(prev, now))
			return;

		void* singleton = *g_animationFileManager;
		if (!singleton)
			return;

		RE::BSSpinLock* lock = (RE::BSSpinLock*)((uintptr_t)singleton + 0x14);
		RE::BSSpinLockGuard locker(*lock);
		AnimationFileManagerSingleton_UpdateQueue(singleton);
	}


	static void HookedClipActivate(RE::hkbClipGenerator* a_this, const RE::hkbContext& a_context)
	{
		g_origActivate(a_this, a_context);
		DrainQueue();
	}

	static void HookedClipUpdate(RE::hkbClipGenerator* a_this, const RE::hkbContext& a_context, float a_timestep)
	{
		g_origUpdate(a_this, a_context, a_timestep);
		DrainQueue();
	}

	void Install()
	{
		logger::info("Hooking...");
		logger::info("[Runtime] {}", REL::Module::get().version().string());

		REL::Relocation<uintptr_t> clipGenVtbl{ RE::VTABLE_hkbClipGenerator[0] };

		// vtable idx 0x4 = hkbClipGenerator::Activate
		g_origActivate = reinterpret_cast<tClipActivate>(
			clipGenVtbl.write_vfunc(0x4, HookedClipActivate));
		logger::info("[Hook] hkbClipGenerator::Activate hooked (vtable idx 0x4)");

		// vtable idx 0x5 = hkbClipGenerator::Update
		g_origUpdate = reinterpret_cast<tClipUpdate>(
			clipGenVtbl.write_vfunc(0x5, HookedClipUpdate));
		logger::info("[Hook] hkbClipGenerator::Update hooked (vtable idx 0x5)");

		logger::info("[Hook] UpdateQueue drains after Activate + Update");
		logger::info("...success");
	}
}
