module;

#include <cassert>
#include "mo_yanxi/adapted_attributes.hpp"

export module mo_yanxi.referenced_ptr;

export import mo_yanxi.thread_affinity;
import std;

namespace mo_yanxi{

export struct no_deletion_on_ref_count_to_zero{};

template <typename T>
constexpr bool no_delete_on_drop = std::is_same_v<T, no_deletion_on_ref_count_to_zero>;

export
// Atomic counters protect distinct handles, not concurrent access to one handle
// or to the pointee's data. Publishing a handle needs external synchronization.
template <typename T, typename D = std::default_delete<T>>
struct referenced_ptr{
	template <typename Ty, typename Dy>
	friend struct referenced_ptr;


	using element_type = std::remove_const_t<T>;
	using pointer = T*;

private:

public:

	[[nodiscard]] constexpr referenced_ptr() = default;

	[[nodiscard]] constexpr explicit(false) referenced_ptr(T& object) : object{std::addressof(object)}{
		incr();
	}

	[[nodiscard]] constexpr explicit(false) referenced_ptr(pointer object) : object{object}{
		if(this->object) incr();
	}

	[[nodiscard]] constexpr explicit(false) referenced_ptr(pointer object, D&& deleter) : object{object}, deleter{std::move(deleter)}{
		if(this->object) incr();
	}

	[[nodiscard]] constexpr explicit(false) referenced_ptr(pointer object, const D& deleter) : object{object}, deleter{deleter}{
		if(this->object) incr();
	}

	template <typename... Args>
		requires (std::constructible_from<T, Args...>)
	[[nodiscard]] explicit constexpr referenced_ptr(std::in_place_t, Args&&... args) : referenced_ptr{
			new element_type(std::forward<Args>(args)...)
		}{
	}

	template <typename Ty, typename... Args>
		requires (std::constructible_from<T, Args...>)
	[[nodiscard]] explicit constexpr referenced_ptr(std::in_place_type_t<Ty>, Args&&... args) : referenced_ptr{
			new element_type(std::forward<Args>(args)...)
		}{
	}

	template <typename Ty>
	requires requires(Ty& t) {
		requires std::convertible_to<Ty*, T*>;
		requires std::same_as<std::remove_cvref_t<Ty>, std::remove_cvref_t<T>> ||
				 std::has_virtual_destructor_v<std::remove_cvref_t<T>>;
		t.ref_incr();
	}
	explicit(false) referenced_ptr(const referenced_ptr<Ty>& other) : object{other.get()} {
		if(object) incr_existing();
	}

	template <typename Ty>
		requires requires(Ty& t) {
		requires std::convertible_to<Ty*, T*>;
		requires std::same_as<std::remove_cvref_t<Ty>, std::remove_cvref_t<T>> ||
				 std::has_virtual_destructor_v<std::remove_cvref_t<T>>;
		t.ref_incr();
		}
	explicit(false) referenced_ptr(referenced_ptr<Ty>&& other) : object{std::exchange(other.object, {})} {
	}

private:
	void delete_elem(pointer t) noexcept {
		std::invoke(deleter, t);
	}

	void decr(pointer target) noexcept;

	void incr() noexcept;
	void incr_existing() noexcept;

	struct existing_reference_t{};

	referenced_ptr(pointer ptr, existing_reference_t) noexcept : object{ptr}{
		if(object) incr_existing();
	}

    // Adopt only the reference obtained by try_acquire; raw-pointer constructors
    // retain their existing semantics (including newly created zero-count objects).
    struct acquired_reference_t {};
    referenced_ptr(pointer ptr, acquired_reference_t) noexcept : object{ptr} {}

public:
    // Caller MUST protect storage with a hazard pointer (or equivalent) through
    // this call. Never resurrect a zero-count object whose retirement has begun.
    [[nodiscard]] static referenced_ptr try_acquire(pointer ptr) noexcept
        requires requires(T& value) { { value.ref_try_incr() } -> std::same_as<bool>; }
    {
        return ptr && ptr->ref_try_incr() ? referenced_ptr{ptr, acquired_reference_t{}} : referenced_ptr{};
    }

    [[nodiscard]] std::size_t use_count() const noexcept{
	    return object ? object->ref_count() : 0;
    }

    void swap(referenced_ptr& other) noexcept(std::is_nothrow_swappable_v<D>) {
        std::ranges::swap(object, other.object);
        std::ranges::swap(deleter, other.deleter);
    }

	template <typename U, typename DU>
	friend constexpr bool operator==(const referenced_ptr& lhs, const referenced_ptr<U, DU>& rhs) noexcept {
		return lhs.get() == rhs.get();
	}



	explicit constexpr operator bool() const noexcept{
		return object != nullptr;
	}

	constexpr T& operator*() const noexcept{
		assert(object != nullptr);
		return *object;
	}

	constexpr T* operator->() const noexcept{
		return object;
	}

	constexpr T* get() const noexcept{
		return object;
	}

	constexpr void reset(T* ptr) noexcept{
		if(object == ptr) return;
		auto* old = std::exchange(object, ptr);
		if(object) this->incr();
		if(old) this->decr(old);
	}

	constexpr void reset(std::nullptr_t = nullptr) noexcept{
		if(auto* old = std::exchange(object, nullptr)) decr(old);
	}

	constexpr ~referenced_ptr() noexcept{
		if(object){
			this->decr(object);
		}
	}

	constexpr referenced_ptr(const referenced_ptr& other) noexcept
		: object{other.object}{
		if(object) incr_existing();
	}

	constexpr referenced_ptr(referenced_ptr&& other) noexcept
		: object{std::exchange(other.object, {})}{
	}

	constexpr referenced_ptr& operator=(const referenced_ptr& other){
		if(this == &other) return *this;
		if(this->object == other.object) return *this;

		auto* old = std::exchange(object, other.object);
		if(object) incr_existing();
		if(old) this->decr(old);

		return *this;
	}

	constexpr referenced_ptr& operator=(referenced_ptr&& other) noexcept{
		if(this == &other) return *this;
		auto* incoming = std::exchange(other.object, nullptr);
		if(auto* old = std::exchange(object, incoming)) this->decr(old);

		return *this;
	}

	constexpr bool operator==(std::nullptr_t) const noexcept{
		return object == nullptr;
	}


	explicit(false) operator referenced_ptr<const T, D>() const noexcept requires (!std::is_const_v<T> && requires(const T& t){
		t.ref_incr();
	}){
		using result_type = referenced_ptr<const T, D>;
		return result_type{object, typename result_type::existing_reference_t{}};
	}

	template <typename Ty>
	explicit(false) operator referenced_ptr<Ty, D>() const noexcept requires requires(Ty& t){
		requires std::derived_from<T, std::remove_cvref_t<Ty>>;
		requires std::has_virtual_destructor_v<std::remove_cvref_t<Ty>>;
		t.ref_incr();
	}{
		using result_type = referenced_ptr<Ty, D>;
		return result_type{static_cast<Ty*>(object), typename result_type::existing_reference_t{}};
	}


private:
	T* object{};
	ADAPTED_NO_UNIQUE_ADDRESS D deleter{};
};


template <typename T, typename... Args>
referenced_ptr(std::in_place_type_t<T>, Args&&...) -> referenced_ptr<T>;

export template<class T, class... Args>
[[nodiscard]] referenced_ptr<T> make_referenced(Args&&... args) {
    return referenced_ptr<T>{std::in_place, std::forward<Args>(args)...};
}

export
template <typename T, typename D>
constexpr bool operator==(const T* p, const referenced_ptr<T, D>& self) noexcept{
	return p == self.get();
}

export
template <typename T, typename D>
constexpr bool operator==(const referenced_ptr<T, D>& self, const T* p) noexcept{
	return self.get() == p;
}

/**
 * @brief Specify that lifetime of a style is NOT automatically managed by reference count.
 */
constexpr inline std::size_t persistent_spec = std::dynamic_extent;

namespace tags{
export
struct persistent_tag_t{
};

export constexpr inline persistent_tag_t persistent{};

}


export
/**
 * @warning
 * The move of ref count is only designed to use with external lifetime manage.
 * If it is used with default deleter, may cause dangling like errors.
 */
struct referenced_object{

private:
	mutable std::size_t reference_count_{};
#ifndef NDEBUG
	mutable std::thread::id owner_thread_{};
#endif

public:
	[[nodiscard]] constexpr referenced_object() = default;

	constexpr referenced_object(const referenced_object& other) noexcept{
	}

	constexpr referenced_object& operator=(const referenced_object& other){
		return *this;
	}

	constexpr referenced_object(referenced_object&& other) noexcept
		: reference_count_{std::exchange(other.reference_count_, {})}
#ifndef NDEBUG
		, owner_thread_{std::exchange(other.owner_thread_, {})}
#endif
	{
	}

	constexpr referenced_object& operator=(referenced_object&& other) noexcept{
		if(this == &other) return *this;
		reference_count_ = std::exchange(other.reference_count_, {});
#ifndef NDEBUG
		owner_thread_ = std::exchange(other.owner_thread_, {});
#endif
		return *this;
	}

	void transfer_owner_thread() const noexcept{
#ifndef NDEBUG
		assert(reference_count_ <= 1 && "Cannot transfer thread ownership while shared!");
		owner_thread_ = std::this_thread::get_id();
#endif
	}

protected:

	[[nodiscard]] constexpr std::size_t ref_count() const noexcept{
		return reference_count_;
	}

	[[nodiscard]] constexpr bool droppable() const noexcept{
		return reference_count_ == 0;
	}

	/**
	 * @brief take reference
	 */
	constexpr void ref_incr() const noexcept{
#ifndef NDEBUG
		if !consteval {
			const auto current = std::this_thread::get_id();
			if(reference_count_ == 0){
				owner_thread_ = current;
			}else{
				assert(owner_thread_ == current && "Single-threaded referenced_object accessed from another thread!");
			}
		}
#endif
		++reference_count_;
	}

	/**
	 * @brief drop referebce
	 * @return true if should be destructed
	 */
	constexpr bool ref_decr() const noexcept{
		assert(reference_count_ != 0);
#ifndef NDEBUG
		if !consteval {
			assert(owner_thread_ == std::this_thread::get_id() && "Single-threaded referenced_object released from another thread!");
		}
#endif
		--reference_count_;
#ifndef NDEBUG
		if !consteval {
			if(reference_count_ == 0){
				owner_thread_ = {};
			}
		}
#endif
		return reference_count_ == 0;
	}


	template <typename T, typename D>
	friend struct referenced_ptr;
};

export template <thread_domain_mask AllowedMask>
struct referenced_object_on_thread : referenced_object{
	static constexpr thread_domain_mask allowed_thread_domains = AllowedMask;

	static constexpr void assert_on_allowed_thread() noexcept{
#ifndef NDEBUG
		if !consteval {
			assert((current_thread_domains() & AllowedMask) != 0u &&
			       "referenced_object_on_thread accessed from a disallowed thread domain!");
		}
#endif
	}

	[[nodiscard]] constexpr referenced_object_on_thread() noexcept{
		assert_on_allowed_thread();
	}

	constexpr ~referenced_object_on_thread() noexcept{
		assert_on_allowed_thread();
	}

	constexpr referenced_object_on_thread(const referenced_object_on_thread& other) noexcept
		: referenced_object(other){
		assert_on_allowed_thread();
	}

	constexpr referenced_object_on_thread& operator=(const referenced_object_on_thread& other) noexcept{
		assert_on_allowed_thread();
		referenced_object::operator=(other);
		return *this;
	}

	constexpr referenced_object_on_thread(referenced_object_on_thread&& other) noexcept
		: referenced_object(std::move(other)){
		assert_on_allowed_thread();
	}

	constexpr referenced_object_on_thread& operator=(referenced_object_on_thread&& other) noexcept{
		assert_on_allowed_thread();
		referenced_object::operator=(std::move(other));
		return *this;
	}

protected:
	constexpr void ref_incr() const noexcept{
		assert_on_allowed_thread();
		referenced_object::ref_incr();
	}

	constexpr bool ref_decr() const noexcept{
		assert_on_allowed_thread();
		return referenced_object::ref_decr();
	}

	template <typename T, typename D>
	friend struct referenced_ptr;
};

export using main_thread_referenced_object = referenced_object_on_thread<thread_domains::main>;
export using logic_thread_referenced_object = referenced_object_on_thread<thread_domains::logic>;
export using render_thread_referenced_object = referenced_object_on_thread<thread_domains::render>;

export
/**
 * External storage protection must span raw-pointer lookup and ref_incr().
 * Zero can be referenced again until check_droppable_and_retire() succeeds.
 * Retirement excludes new references, but cannot protect an already freed pointer.
 * Copy/move propagates the count for externally managed, unpublished objects
 * (e.g. inserting a pre-protected map entry); exclude all concurrent count access.
 */
struct referenced_object_atomic_lazy{

private:
	std::atomic_size_t reference_count_{};

public:
	[[nodiscard]] referenced_object_atomic_lazy() = default;

	referenced_object_atomic_lazy(const referenced_object_atomic_lazy& other) noexcept : reference_count_(other.reference_count_.load(std::memory_order::relaxed)){}

	referenced_object_atomic_lazy& operator=(const referenced_object_atomic_lazy& other) noexcept {
		reference_count_.store(other.reference_count_.load(std::memory_order::relaxed), std::memory_order_release);
		return *this;
	}

	referenced_object_atomic_lazy(referenced_object_atomic_lazy&& other) noexcept : reference_count_(other.reference_count_.exchange(0, std::memory_order::acq_rel)) {
	}

	referenced_object_atomic_lazy& operator=(referenced_object_atomic_lazy&& other) noexcept{
		if(this == &other) return *this;
		reference_count_.store(other.reference_count_.exchange(0, std::memory_order::acq_rel), std::memory_order_release);
		return *this;
	}

protected:

	[[nodiscard]] std::size_t ref_count() const noexcept{
		return reference_count_.load(std::memory_order_relaxed);
	}

	bool check_droppable_and_retire() noexcept{
		// Most entries are still referenced. Avoid a failed RMW for those entries.
		if(reference_count_.load(std::memory_order_relaxed) != 0) return false;
		std::size_t expected_ = 0;
		// Read the zero written by the final release (and its release sequence).
		// This acquires all prior holders' writes before external destruction.
		return reference_count_.compare_exchange_strong(expected_, std::dynamic_extent, std::memory_order_acquire, std::memory_order_relaxed);
	}

	[[nodiscard]] bool droppable() const noexcept{
		return reference_count_.load(std::memory_order_acquire) == 0;
	}

	/**
	 * @brief take reference
	 */
	bool ref_incr() noexcept{
		auto cur = reference_count_.load(std::memory_order_relaxed);
		while(true){
			// Failed CAS updates cur, including when retirement won the race.
			if(cur == std::dynamic_extent) return false;
			assert(cur < std::dynamic_extent - 1 && "Reference count overflow!");
			if(reference_count_.compare_exchange_weak(cur, cur + 1, std::memory_order_relaxed, std::memory_order_relaxed)){
				return true;
			}
		}
	}

	/**
	 * @brief drop referebce
	 * @return true if should be destructed
	 */
	bool ref_decr() noexcept{
		auto last = reference_count_.fetch_sub(1, std::memory_order_release);
		assert(last != 0 && last != std::dynamic_extent);
		if(last == 1){
			// Also support callers that use this result for immediate destruction.
			std::atomic_thread_fence(std::memory_order_acquire);
			return true;
		}
		return false;
	}

private:
	void ref_incr_existing() noexcept{
		// The source handle keeps the count nonzero: retirement cannot succeed.
		const auto last = reference_count_.fetch_add(1, std::memory_order_relaxed);
		assert(last > 0 && last < std::dynamic_extent - 1);
	}

	template <typename T, typename D>
	friend struct referenced_ptr;
};


export
// Non-copyable/non-movable atomic intrusive reference counter.
// Derive from referenced_value_atomic instead if value copies should start unreferenced.
struct referenced_object_atomic {
private:
	mutable std::atomic<std::size_t> reference_count_{0};

public:
	[[nodiscard]] referenced_object_atomic() = default;

	referenced_object_atomic(const referenced_object_atomic&) = delete;
	referenced_object_atomic& operator=(const referenced_object_atomic&) = delete;
	referenced_object_atomic(referenced_object_atomic&&) = delete;
	referenced_object_atomic& operator=(referenced_object_atomic&&) = delete;

protected:
	[[nodiscard]] std::size_t ref_count() const noexcept {
		return reference_count_.load(std::memory_order_acquire);
	}

	[[nodiscard]] bool droppable() const noexcept {
		return reference_count_.load(std::memory_order_acquire) == 0;
	}

	/**
	 * @brief take reference (unconditional)
	 */
	void ref_incr() const noexcept {
		reference_count_.fetch_add(1, std::memory_order_relaxed);
	}

    // Storage protection is external. Zero is terminal for this conditional
    // acquisition; ordinary ref_incr still initializes newly allocated objects.
    bool ref_try_incr() const noexcept {
        auto count = reference_count_.load(std::memory_order_relaxed);
        while (count != 0) {
            assert(count != std::numeric_limits<std::size_t>::max());
            if (reference_count_.compare_exchange_weak(count, count + 1, std::memory_order_acquire, std::memory_order_relaxed)) return true;
        }
        return false;
    }

	/**
	 * @brief drop reference
	 * @return true if should be destructed
	 */
	bool ref_decr() const noexcept {
		std::size_t last = reference_count_.fetch_sub(1, std::memory_order_release);
		assert(last != 0 && "Reference count underflow!");

		if (last == 1) {
			// The RMW reads the release sequence of earlier holders. Acquire only
			// on the destruction path makes their prior accesses happen-before it.
			std::atomic_thread_fence(std::memory_order_acquire);
			return true;
		}
		return false;
	}

	template <typename T, typename D>
	friend struct referenced_ptr;
};

// Value copies start unreferenced; assigning payload never changes its owners.
// This base is not an owning interface: always retain the concrete object type.
export struct referenced_value_atomic : referenced_object_atomic {
    referenced_value_atomic() = default;
    referenced_value_atomic(const referenced_value_atomic&) noexcept : referenced_object_atomic{} {}
    referenced_value_atomic(referenced_value_atomic&&) noexcept : referenced_object_atomic{} {}
    referenced_value_atomic& operator=(const referenced_value_atomic&) noexcept { return *this; }
    referenced_value_atomic& operator=(referenced_value_atomic&&) noexcept { return *this; }
protected:
    ~referenced_value_atomic() = default;
};

export template <typename T>
inline constexpr bool is_atomic_referenced_v =
	std::derived_from<std::remove_cv_t<T>, referenced_object_atomic> ||
	std::derived_from<std::remove_cv_t<T>, referenced_object_atomic_lazy> ||
	std::derived_from<std::remove_cv_t<T>, referenced_value_atomic>;

export template <typename T>
concept thread_safe_ref_target = is_atomic_referenced_v<T>;

export template <typename T>
inline constexpr bool is_cross_thread_ref_ptr_v = false;

template <typename T, typename D>
inline constexpr bool is_cross_thread_ref_ptr_v<referenced_ptr<T, D>> =
	thread_safe_ref_target<T>;

export template <typename T>
inline constexpr bool is_cross_thread_immutable_ref_ptr_v = false;

template <typename T, typename D>
inline constexpr bool is_cross_thread_immutable_ref_ptr_v<referenced_ptr<T, D>> =
	thread_safe_ref_target<T> && std::is_const_v<T>;

export
struct [[deprecated]] referenced_object_persistable{

private:
	mutable std::size_t reference_count_{};

public:
	[[nodiscard]] constexpr referenced_object_persistable() = default;

	[[nodiscard]] constexpr explicit referenced_object_persistable(tags::persistent_tag_t)
		: reference_count_(persistent_spec){
	}

	constexpr referenced_object_persistable(const referenced_object_persistable& other) noexcept{
	}

	constexpr referenced_object_persistable& operator=(const referenced_object_persistable& other){
		return *this;
	}

	constexpr referenced_object_persistable(referenced_object_persistable&& other) noexcept
		: reference_count_{}{
	}

	constexpr referenced_object_persistable& operator=(referenced_object_persistable&& other) noexcept{
		if(this == &other) return *this;
		return *this;
	}

protected:

	[[nodiscard]] constexpr std::size_t ref_count() const noexcept{
		return reference_count_;
	}

	[[nodiscard]] constexpr bool droppable() const noexcept{
		return reference_count_ == 0;
	}

	/**
	 * @brief take reference
	 */
	constexpr void ref_incr() const noexcept{
		if(is_persistent())return;
		++reference_count_;
		assert(reference_count_ != persistent_spec && "yes i know this should be impossible, just in case");
	}

	/**
	 * @brief drop referebce
	 * @return true if should be destructed
	 */
	constexpr bool ref_decr() const noexcept{
		if(is_persistent())return false;
		--reference_count_;
		return reference_count_ == 0;
	}

	[[nodiscard]] constexpr bool is_persistent() const noexcept{
		return reference_count_ == persistent_spec;
	}

	template <typename T, typename D>
	friend struct referenced_ptr;
};

template <typename T, typename D>
void referenced_ptr<T, D>::decr(pointer target) noexcept{
	if constexpr(!no_delete_on_drop<D>){
		if(target->ref_decr()){
            // A default-owned object may replace immediate deletion with hazard
            // retirement. Explicit custom deleters retain their own semantics.
            if constexpr (std::same_as<D, std::default_delete<T>> && requires { target->ref_retire(); })
                target->ref_retire();
            else this->delete_elem(target);
		}
	} else{
		assert(target->ref_count() > 0);
		target->ref_decr();
	}
}

template <typename T, typename D>
void referenced_ptr<T, D>::incr_existing() noexcept{
	if constexpr(requires(T& value){ value.ref_incr_existing(); }){
		object->ref_incr_existing();
	}else{
		incr();
	}
}

template <typename T, typename D>
void referenced_ptr<T, D>::incr() noexcept{
	using return_type = decltype(std::declval<T*>()->ref_incr());

	if constexpr (std::is_same_v<return_type, bool>) {
		if (!object->ref_incr()) {
			object = nullptr;
		}
	} else {
		object->ref_incr();
	}
}

}

template <typename T, typename D>
struct std::hash<mo_yanxi::referenced_ptr<T, D>>{
	static std::size_t operator()(const mo_yanxi::referenced_ptr<T, D>& ptr) noexcept{
		static constexpr std::hash<T*> hasher{};
		return hasher(ptr.get());
	}
};
