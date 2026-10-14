#pragma once
#include <functional>
#include <memory>
#include <utility>

namespace YimMenu
{
	// Invalidates queued jobs when their owner is removed on the script thread.
	// This does not synchronize destruction with a callback already executing.
	class DeferredCallbackOwner
	{
		std::shared_ptr<int> m_Lifetime = std::make_shared<int>(0);

	public:
		DeferredCallbackOwner() = default;
		DeferredCallbackOwner(const DeferredCallbackOwner&) = delete;
		DeferredCallbackOwner& operator=(const DeferredCallbackOwner&) = delete;

		std::function<void()> Guard(std::function<void()> callback) const
		{
			return [lifetime = std::weak_ptr<int>(m_Lifetime), callback = std::move(callback)] {
				if (!lifetime.expired()) callback();
			};
		}
	};
}
