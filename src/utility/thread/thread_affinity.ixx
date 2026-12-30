module;

#include <cassert>

export module mo_yanxi.thread_affinity;

import std;

namespace mo_yanxi{

export using thread_domain_mask = std::uint32_t;
export inline constexpr thread_domain_mask thread_domain_none = 0u;
export inline constexpr thread_domain_mask thread_domain_any = 0xFFFF'FFFFu;

namespace thread_domains{
	export inline constexpr thread_domain_mask main = 1u << 0;
	export inline constexpr thread_domain_mask render = 1u << 1;
	export inline constexpr thread_domain_mask logic = 1u << 2;
	export inline constexpr thread_domain_mask audio = 1u << 3;
	export inline constexpr thread_domain_mask atlas_worker = 1u << 4;
	export inline constexpr thread_domain_mask async_compute = 1u << 5;
	export inline constexpr thread_domain_mask async_io = 1u << 6;
	export inline constexpr thread_domain_mask pso_worker = 1u << 7;
}

inline thread_local thread_domain_mask current_thread_domain_mask_ = thread_domain_none;

export [[nodiscard]] inline thread_domain_mask current_thread_domains() noexcept{
	return current_thread_domain_mask_;
}

export inline void bind_current_thread_domain(const thread_domain_mask mask) noexcept{
	current_thread_domain_mask_ |= mask;
}

export class scoped_thread_domain{
	thread_domain_mask previous_{};

public:
	explicit scoped_thread_domain(const thread_domain_mask mask, const bool replace = false) noexcept
		: previous_(current_thread_domain_mask_){
		current_thread_domain_mask_ = replace ? mask : (current_thread_domain_mask_ | mask);
	}

	~scoped_thread_domain() noexcept{
		current_thread_domain_mask_ = previous_;
	}

	scoped_thread_domain(const scoped_thread_domain&) = delete;
	scoped_thread_domain& operator=(const scoped_thread_domain&) = delete;
	scoped_thread_domain(scoped_thread_domain&&) = delete;
	scoped_thread_domain& operator=(scoped_thread_domain&&) = delete;
};

export template <thread_domain_mask AllowedMask>
struct thread_bound_object{
	static constexpr thread_domain_mask allowed_thread_domains = AllowedMask;

	static constexpr void assert_on_allowed_thread() noexcept{
#ifndef NDEBUG
		if !consteval {
			assert((current_thread_domains() & AllowedMask) != 0u &&
			       "Object accessed from a disallowed thread domain!");
		}
#endif
	}

	constexpr thread_bound_object() noexcept{
		assert_on_allowed_thread();
	}

	constexpr ~thread_bound_object() noexcept{
		assert_on_allowed_thread();
	}

	constexpr thread_bound_object(const thread_bound_object&) noexcept{
		assert_on_allowed_thread();
	}

	constexpr thread_bound_object& operator=(const thread_bound_object&) noexcept{
		assert_on_allowed_thread();
		return *this;
	}

	constexpr thread_bound_object(thread_bound_object&&) noexcept{
		assert_on_allowed_thread();
	}

	constexpr thread_bound_object& operator=(thread_bound_object&&) noexcept{
		assert_on_allowed_thread();
		return *this;
	}
};

}
