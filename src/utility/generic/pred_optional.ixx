module;

#include "mo_yanxi/adapted_attributes.hpp"

export module mo_yanxi.pred_optional;

import std;

namespace mo_yanxi {

namespace pred_optional_detail {

template <class T, class Pred, class Constructor>
concept parameters = std::is_object_v<T>
    && std::is_nothrow_destructible_v<T>
    && std::is_object_v<Pred> && std::is_object_v<Constructor>
    && std::destructible<Pred> && std::destructible<Constructor>
    && std::predicate<const Pred&, const T&>
    && std::is_invocable_r_v<T, Constructor&>;

template <class T, class U>
inline constexpr bool converts_from_wrapper =
    std::is_constructible_v<T, U&> || std::is_convertible_v<U&, T>
    || std::is_constructible_v<T, const U&> || std::is_convertible_v<const U&, T>
    || std::is_constructible_v<T, U&&> || std::is_convertible_v<U&&, T>
    || std::is_constructible_v<T, const U&&> || std::is_convertible_v<const U&&, T>;

template <class T, class U>
inline constexpr bool assigns_from_wrapper = std::is_assignable_v<T&, U&>
    || std::is_assignable_v<T&, const U&> || std::is_assignable_v<T&, U&&>
    || std::is_assignable_v<T&, const U&&>;

template <class>
inline constexpr bool is_pred_optional = false;

template <class T, class U>
concept equality_comparable_to_bool = requires (const T& lhs, const U& rhs) {
    { lhs == rhs } -> std::convertible_to<bool>;
};

struct convert_tag {};

}

export
template <class T, class Pred, class Constructor>
    requires pred_optional_detail::parameters<T, Pred, Constructor>
class pred_optional;

namespace pred_optional_detail {

template <class T, class Pred, class Constructor>
inline constexpr bool is_pred_optional<pred_optional<T, Pred, Constructor>> = true;

}

// Presence is always derived from the live value. Constructor should produce a
// value rejected by Pred; this is a semantic contract, not a runtime assertion.
export
template <class T, class Pred, class Constructor>
    requires pred_optional_detail::parameters<T, Pred, Constructor>
class pred_optional {
    template <class U, class P, class C>
        requires pred_optional_detail::parameters<U, P, C>
    friend class pred_optional;

    ADAPTED_NO_UNIQUE_ADDRESS Pred pred_;
    ADAPTED_NO_UNIQUE_ADDRESS Constructor constructor_;

    static constexpr bool default_policies = std::is_default_constructible_v<Pred>
        && std::is_default_constructible_v<Constructor>;
    static constexpr bool nothrow_default_policies = std::is_nothrow_default_constructible_v<Pred>
        && std::is_nothrow_default_constructible_v<Constructor>;
    static constexpr bool nothrow_default_value = std::is_nothrow_invocable_r_v<T, Constructor&>;
    static constexpr bool nothrow_predicate = noexcept(
        static_cast<bool>(std::invoke(std::declval<const Pred&>(), std::declval<const T&>())));
    // Reconstruct this enclosing object so factory results initialize T directly,
    // with guaranteed copy elision and no conversion proxy visible to T.
    struct value_storage {
        T value;

        constexpr explicit value_storage(Constructor& constructor) noexcept(nothrow_default_value)
            : value(std::invoke_r<T>(constructor)) {}

        template <class... Args>
            requires std::is_constructible_v<T, Args&&...>
        constexpr explicit value_storage(std::in_place_t, Args&&... args)
            noexcept(std::is_nothrow_constructible_v<T, Args&&...>)
            : value(std::forward<Args>(args)...) {}

        template <class Other>
        constexpr value_storage(pred_optional_detail::convert_tag, bool present,
            Constructor& constructor, Other&& other)
            noexcept(std::is_nothrow_constructible_v<T, decltype(*std::forward<Other>(other))>
                && nothrow_default_value)
            : value(present ? T(*std::forward<Other>(other)) : std::invoke_r<T>(constructor)) {}
    };

    value_storage storage_;

    template <class... Args>
        requires std::is_constructible_v<value_storage, Args&&...>
    constexpr T& reconstruct(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<value_storage, Args&&...>) {
        std::destroy_at(std::addressof(storage_));
        if constexpr (std::is_nothrow_constructible_v<value_storage, Args&&...>) {
            return std::construct_at(std::addressof(storage_), std::forward<Args>(args)...)->value;
        } else {
            try {
                return std::construct_at(std::addressof(storage_), std::forward<Args>(args)...)->value;
            } catch (...) {
                // Never let an exception escape with a dead storage_ subobject.
                try {
                    std::construct_at(std::addressof(storage_), constructor_);
                } catch (...) {
                    std::terminate();
                }
                throw;
            }
        }
    }

    template <class Other>
    constexpr pred_optional(pred_optional_detail::convert_tag, bool present, Other&& other)
        noexcept(std::is_nothrow_constructible_v<Pred, decltype((std::forward<Other>(other).pred_))>
            && std::is_nothrow_constructible_v<Constructor, decltype((std::forward<Other>(other).constructor_))>
            && std::is_nothrow_constructible_v<T, decltype(*std::forward<Other>(other))>
            && nothrow_default_value)
        : pred_(std::forward<Other>(other).pred_),
          constructor_(std::forward<Other>(other).constructor_),
          storage_(pred_optional_detail::convert_tag{}, present, constructor_, std::forward<Other>(other)) {}

public:
    using value_type = T;

    constexpr pred_optional() noexcept(nothrow_default_policies && nothrow_default_value)
        requires default_policies
        : pred_{}, constructor_{}, storage_(constructor_) {}

    constexpr pred_optional(std::nullopt_t) noexcept(nothrow_default_policies && nothrow_default_value)
        requires default_policies
        : pred_optional() {}

    constexpr pred_optional(const pred_optional&) = default;
    constexpr pred_optional(pred_optional&&) = default;
    constexpr pred_optional& operator=(const pred_optional&) = default;
    constexpr pred_optional& operator=(pred_optional&&) = default;
    constexpr ~pred_optional() = default;

    template <class U = T>
        requires (default_policies && std::is_constructible_v<T, U&&>
            && !std::same_as<std::remove_cvref_t<U>, pred_optional>
            && !std::same_as<std::remove_cvref_t<U>, std::in_place_t>
            && !std::same_as<std::remove_cvref_t<U>, std::nullopt_t>
            && !(std::same_as<std::remove_cv_t<T>, bool>
                && pred_optional_detail::is_pred_optional<std::remove_cvref_t<U>>))
    constexpr explicit(!std::is_convertible_v<U&&, T>) pred_optional(U&& value)
        noexcept(nothrow_default_policies && std::is_nothrow_constructible_v<T, U&&>)
        : pred_{}, constructor_{}, storage_(std::in_place, std::forward<U>(value)) {}

    template <class... Args>
        requires (default_policies && std::is_constructible_v<T, Args&&...>)
    constexpr explicit pred_optional(std::in_place_t, Args&&... args)
        noexcept(nothrow_default_policies && std::is_nothrow_constructible_v<T, Args&&...>)
        : pred_{}, constructor_{}, storage_(std::in_place, std::forward<Args>(args)...) {}

    template <class U, class... Args>
        requires (default_policies && std::is_constructible_v<T, std::initializer_list<U>&, Args&&...>)
    constexpr explicit pred_optional(std::in_place_t, std::initializer_list<U> list, Args&&... args)
        noexcept(nothrow_default_policies
            && std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args&&...>)
        : pred_{}, constructor_{}, storage_(std::in_place, list, std::forward<Args>(args)...) {}

    template <class P, class C>
        requires (std::is_constructible_v<Pred, P&&> && std::is_constructible_v<Constructor, C&&>
            && !std::same_as<std::remove_cvref_t<P>, std::in_place_t>)
    constexpr pred_optional(P&& pred, C&& constructor, std::nullopt_t)
        noexcept(std::is_nothrow_constructible_v<Pred, P&&>
            && std::is_nothrow_constructible_v<Constructor, C&&> && nothrow_default_value)
        : pred_(std::forward<P>(pred)), constructor_(std::forward<C>(constructor)),
          storage_(constructor_) {}

    template <class P, class C, class... Args>
        requires (std::is_constructible_v<Pred, P&&> && std::is_constructible_v<Constructor, C&&>
            && std::is_constructible_v<T, Args&&...>
            && !std::same_as<std::remove_cvref_t<P>, std::in_place_t>)
    constexpr pred_optional(P&& pred, C&& constructor, std::in_place_t, Args&&... args)
        noexcept(std::is_nothrow_constructible_v<Pred, P&&>
            && std::is_nothrow_constructible_v<Constructor, C&&>
            && std::is_nothrow_constructible_v<T, Args&&...>)
        : pred_(std::forward<P>(pred)), constructor_(std::forward<C>(constructor)),
          storage_(std::in_place, std::forward<Args>(args)...) {}

    template <class P, class C, class U, class... Args>
        requires (std::is_constructible_v<Pred, P&&> && std::is_constructible_v<Constructor, C&&>
            && std::is_constructible_v<T, std::initializer_list<U>&, Args&&...>
            && !std::same_as<std::remove_cvref_t<P>, std::in_place_t>)
    constexpr pred_optional(P&& pred, C&& constructor, std::in_place_t,
        std::initializer_list<U> list, Args&&... args)
        noexcept(std::is_nothrow_constructible_v<Pred, P&&>
            && std::is_nothrow_constructible_v<Constructor, C&&>
            && std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args&&...>)
        : pred_(std::forward<P>(pred)), constructor_(std::forward<C>(constructor)),
          storage_(std::in_place, list, std::forward<Args>(args)...) {}

    template <class U, class P, class C>
        requires (!std::same_as<pred_optional, pred_optional<U, P, C>>
            && std::is_constructible_v<Pred, const P&> && std::is_constructible_v<Constructor, const C&>
            && std::is_constructible_v<T, const U&>
            && (std::same_as<std::remove_cv_t<T>, bool>
                || !pred_optional_detail::converts_from_wrapper<T, pred_optional<U, P, C>>))
    constexpr explicit(!std::is_convertible_v<const U&, T>
        || !std::is_convertible_v<const P&, Pred> || !std::is_convertible_v<const C&, Constructor>)
    pred_optional(const pred_optional<U, P, C>& other)
        noexcept(noexcept(other.has_value()) && std::is_nothrow_constructible_v<Pred, const P&>
            && std::is_nothrow_constructible_v<Constructor, const C&>
            && std::is_nothrow_constructible_v<T, const U&> && nothrow_default_value)
        : pred_optional(pred_optional_detail::convert_tag{}, other.has_value(), other) {}

    template <class U, class P, class C>
        requires (!std::same_as<pred_optional, pred_optional<U, P, C>>
            && std::is_constructible_v<Pred, P&&> && std::is_constructible_v<Constructor, C&&>
            && std::is_constructible_v<T, U&&>
            && (std::same_as<std::remove_cv_t<T>, bool>
                || !pred_optional_detail::converts_from_wrapper<T, pred_optional<U, P, C>>))
    constexpr explicit(!std::is_convertible_v<U&&, T>
        || !std::is_convertible_v<P&&, Pred> || !std::is_convertible_v<C&&, Constructor>)
    pred_optional(pred_optional<U, P, C>&& other)
        noexcept(noexcept(other.has_value()) && std::is_nothrow_constructible_v<Pred, P&&>
            && std::is_nothrow_constructible_v<Constructor, C&&>
            && std::is_nothrow_constructible_v<T, U&&> && nothrow_default_value)
        // Query before moving either policy out of the source.
        : pred_optional(pred_optional_detail::convert_tag{}, other.has_value(), std::move(other)) {}

    constexpr pred_optional& operator=(std::nullopt_t) noexcept(nothrow_default_value) {
        reset();
        return *this;
    }

    template <class U = T>
        requires (std::is_assignable_v<T&, U&&>
            && !std::same_as<std::remove_cvref_t<U>, pred_optional>
            && !std::same_as<std::remove_cvref_t<U>, std::nullopt_t>
            && !(std::same_as<std::remove_cv_t<T>, bool>
                && pred_optional_detail::is_pred_optional<std::remove_cvref_t<U>>))
    constexpr pred_optional& operator=(U&& value) noexcept(std::is_nothrow_assignable_v<T&, U&&>) {
        storage_.value = std::forward<U>(value);
        return *this;
    }

    template <class U, class P, class C>
        requires (!std::same_as<pred_optional, pred_optional<U, P, C>>
            && std::is_assignable_v<Pred&, const P&> && std::is_assignable_v<Constructor&, const C&>
            && std::is_assignable_v<T&, const U&>
            && (std::same_as<std::remove_cv_t<T>, bool>
                || (!pred_optional_detail::converts_from_wrapper<T, pred_optional<U, P, C>>
                    && !pred_optional_detail::assigns_from_wrapper<T, pred_optional<U, P, C>>)))
    constexpr pred_optional& operator=(const pred_optional<U, P, C>& other)
        noexcept(noexcept(other.has_value()) && std::is_nothrow_assignable_v<Pred&, const P&>
            && std::is_nothrow_assignable_v<Constructor&, const C&>
            && std::is_nothrow_assignable_v<T&, const U&> && nothrow_default_value) {
        const bool present = other.has_value();
        pred_ = other.pred_;
        constructor_ = other.constructor_;
        if (present) {
            storage_.value = *other;
        } else {
            reset();
        }
        return *this;
    }

    template <class U, class P, class C>
        requires (!std::same_as<pred_optional, pred_optional<U, P, C>>
            && std::is_assignable_v<Pred&, P&&> && std::is_assignable_v<Constructor&, C&&>
            && std::is_assignable_v<T&, U&&>
            && (std::same_as<std::remove_cv_t<T>, bool>
                || (!pred_optional_detail::converts_from_wrapper<T, pred_optional<U, P, C>>
                    && !pred_optional_detail::assigns_from_wrapper<T, pred_optional<U, P, C>>)))
    constexpr pred_optional& operator=(pred_optional<U, P, C>&& other)
        noexcept(noexcept(other.has_value()) && std::is_nothrow_assignable_v<Pred&, P&&>
            && std::is_nothrow_assignable_v<Constructor&, C&&>
            && std::is_nothrow_assignable_v<T&, U&&> && nothrow_default_value) {
        const bool present = other.has_value();
        pred_ = std::move(other.pred_);
        constructor_ = std::move(other.constructor_);
        if (present) {
            storage_.value = *std::move(other);
        } else {
            reset();
        }
        return *this;
    }

    [[nodiscard]] constexpr T* operator->() noexcept { return std::addressof(storage_.value); }
    [[nodiscard]] constexpr const T* operator->() const noexcept { return std::addressof(storage_.value); }
    [[nodiscard]] constexpr T& operator*() & noexcept { return storage_.value; }
    [[nodiscard]] constexpr const T& operator*() const & noexcept { return storage_.value; }
    [[nodiscard]] constexpr T&& operator*() && noexcept { return std::move(storage_.value); }
    [[nodiscard]] constexpr const T&& operator*() const && noexcept { return std::move(storage_.value); }

    [[nodiscard]] constexpr bool has_value() const noexcept(nothrow_predicate) {
        return static_cast<bool>(std::invoke(pred_, storage_.value));
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept(nothrow_predicate) {
        return has_value();
    }

    [[nodiscard]] constexpr T& value() & {
        if (!has_value()) throw std::bad_optional_access{};
        return storage_.value;
    }

    [[nodiscard]] constexpr const T& value() const & {
        if (!has_value()) throw std::bad_optional_access{};
        return storage_.value;
    }

    [[nodiscard]] constexpr T&& value() && {
        if (!has_value()) throw std::bad_optional_access{};
        return std::move(storage_.value);
    }

    [[nodiscard]] constexpr const T&& value() const && {
        if (!has_value()) throw std::bad_optional_access{};
        return std::move(storage_.value);
    }

    template <class U = std::remove_cv_t<T>>
        requires (std::is_copy_constructible_v<T> && std::is_convertible_v<U&&, T>)
    [[nodiscard]] constexpr T value_or(U&& fallback) const &
        noexcept(nothrow_predicate && std::is_nothrow_copy_constructible_v<T>
            && noexcept(static_cast<T>(std::forward<U>(fallback)))) {
        return has_value() ? storage_.value : static_cast<T>(std::forward<U>(fallback));
    }

    template <class U = std::remove_cv_t<T>>
        requires (std::is_move_constructible_v<T> && std::is_convertible_v<U&&, T>)
    [[nodiscard]] constexpr T value_or(U&& fallback) &&
        noexcept(nothrow_predicate && std::is_nothrow_move_constructible_v<T>
            && noexcept(static_cast<T>(std::forward<U>(fallback)))) {
        return has_value() ? std::move(storage_.value) : static_cast<T>(std::forward<U>(fallback));
    }

    constexpr void swap(pred_optional& other)
        noexcept(std::is_nothrow_swappable_v<Pred> && std::is_nothrow_swappable_v<Constructor>
            && std::is_nothrow_swappable_v<T>)
        requires (std::swappable<Pred> && std::swappable<Constructor> && std::swappable<T>) {
    	if constexpr (!std::is_empty_v<Pred>){
    		std::ranges::swap(pred_, other.pred_);
    	}

    	if constexpr (!std::is_empty_v<Constructor>){
    		std::ranges::swap(constructor_, other.constructor_);
    	}

        std::ranges::swap(storage_.value, other.storage_.value);
    }

    constexpr void reset() noexcept(nothrow_default_value) {
        this->reconstruct(constructor_);
    }

    // As with optional::emplace, arguments must survive destruction of the old
    // value. In particular, do not pass references into storage_.value itself.
    template <class... Args>
        requires std::is_constructible_v<T, Args&&...>
    constexpr T& emplace(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args&&...>) {
        return this->reconstruct(std::in_place, std::forward<Args>(args)...);
    }

    template <class U, class... Args>
        requires std::is_constructible_v<T, std::initializer_list<U>&, Args&&...>
    constexpr T& emplace(std::initializer_list<U> list, Args&&... args)
        noexcept(std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args&&...>) {
        return this->reconstruct(std::in_place, list, std::forward<Args>(args)...);
    }
};

// Mirror std::optional's comparison semantics: policies determine presence,
// while equality is solely a property of the observable optional value.
export
template <class T, class Pred, class Constructor, class U, class OtherPred, class OtherConstructor>
    requires (pred_optional_detail::parameters<T, Pred, Constructor>
        && pred_optional_detail::parameters<U, OtherPred, OtherConstructor>
        && pred_optional_detail::equality_comparable_to_bool<T, U>)
[[nodiscard]] constexpr bool operator==(const pred_optional<T, Pred, Constructor>& lhs,
    const pred_optional<U, OtherPred, OtherConstructor>& rhs)
    noexcept(noexcept(lhs.has_value()) && noexcept(rhs.has_value())
        && noexcept(static_cast<bool>(*lhs == *rhs))) {
    const bool lhs_has_value = lhs.has_value();
    const bool rhs_has_value = rhs.has_value();
    return lhs_has_value == rhs_has_value
        && (!lhs_has_value || static_cast<bool>(*lhs == *rhs));
}

export
template <class T, class Pred, class Constructor, class U>
    requires (pred_optional_detail::parameters<T, Pred, Constructor>
        && pred_optional_detail::equality_comparable_to_bool<T, U>)
[[nodiscard]] constexpr bool operator==(const pred_optional<T, Pred, Constructor>& optional,
    const U& value)
    noexcept(noexcept(optional.has_value()) && noexcept(static_cast<bool>(*optional == value))) {
    return optional.has_value() && static_cast<bool>(*optional == value);
}

export
template <class T, class Pred, class Constructor, class U>
    requires (pred_optional_detail::parameters<T, Pred, Constructor>
        && pred_optional_detail::equality_comparable_to_bool<U, T>)
[[nodiscard]] constexpr bool operator==(const U& value,
    const pred_optional<T, Pred, Constructor>& optional)
    noexcept(noexcept(optional.has_value()) && noexcept(static_cast<bool>(value == *optional))) {
    return optional.has_value() && static_cast<bool>(value == *optional);
}

export
template <class T, class Pred, class Constructor>
    requires pred_optional_detail::parameters<T, Pred, Constructor>
[[nodiscard]] constexpr bool operator==(const pred_optional<T, Pred, Constructor>& optional,
    std::nullopt_t) noexcept(noexcept(optional.has_value())) {
    return !optional.has_value();
}

namespace pred_optional_detail {

template <class T, T Def>
struct sentinel_predicate {
    constexpr bool operator()(const T& value) const noexcept(noexcept(static_cast<bool>(value != Def))) {
        return static_cast<bool>(value != Def);
    }
};

template <class T, T Def>
struct sentinel_constructor {
    constexpr T operator()() const noexcept(std::is_nothrow_copy_constructible_v<T>) {
        return Def;
    }
};

}

export
template <class T, T Def>
    requires std::copy_constructible<T> && std::equality_comparable<T>
using sentinel_optional = pred_optional<T,
    pred_optional_detail::sentinel_predicate<T, Def>, pred_optional_detail::sentinel_constructor<T, Def>>;

}
