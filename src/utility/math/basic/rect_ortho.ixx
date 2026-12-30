module;

#include <cassert>
#include <immintrin.h>
#include "mo_yanxi/adapted_attributes.hpp"

export module mo_yanxi.math.rect_ortho;

import std;

import mo_yanxi.concepts;
export import mo_yanxi.math.vector2;
export import mo_yanxi.tags;
import mo_yanxi.math;

namespace mo_yanxi::math{

export
template <typename T, bool IsNonNegativeBase = false>
struct rect_ortho_trivial;

export
template <mo_yanxi::arithmetic T>
class rect_ortho;

namespace detail{
template <typename R, typename T>
inline constexpr bool is_same_scalar_rect_v = false;

template <typename T, bool B>
inline constexpr bool is_same_scalar_rect_v<rect_ortho_trivial<T, B>, T> = true;

template <mo_yanxi::arithmetic T>
inline constexpr bool is_same_scalar_rect_v<rect_ortho<T>, T> = true;

template <typename R, typename T>
concept same_scalar_rect = is_same_scalar_rect_v<std::remove_cvref_t<R>, T>;

template <typename R>
inline constexpr bool is_non_negative_rect_v = false;

template <typename T, bool B>
inline constexpr bool is_non_negative_rect_v<rect_ortho_trivial<T, B>> = B || std::unsigned_integral<T>;

template <mo_yanxi::arithmetic T>
inline constexpr bool is_non_negative_rect_v<rect_ortho<T>> = true;

template <typename T, bool IsNonNegativeBase>
struct default_other_rect{
	using type = rect_ortho_trivial<T, false>;
};

template <mo_yanxi::arithmetic T>
struct default_other_rect<T, true>{
	using type = rect_ortho<T>;
};

template <typename T, bool IsNonNegativeBase>
using default_other_rect_t = typename default_other_rect<T, IsNonNegativeBase>::type;
}

/**
 * @brief Unconstrained, trivial, aggregate orthogonal rectangle.
 * @tparam T Scalar type
 * @tparam IsNonNegativeBase Internal specialization marker used when inherited as the protected base of rect_ortho<T>
 */
export
template <typename T, bool IsNonNegativeBase>
struct rect_ortho_trivial{
private:
	static constexpr T TWO{2};
	static constexpr bool is_guaranteed_non_negative = IsNonNegativeBase || std::unsigned_integral<T>;

	using default_other_t = detail::default_other_rect_t<T, IsNonNegativeBase>;

	template <typename R>
	[[nodiscard]] FORCE_INLINE static constexpr decltype(auto) raw_ref_(R&& r) noexcept{
		using raw_t = std::remove_cvref_t<R>;
		if constexpr(mo_yanxi::arithmetic<T>){
			if constexpr(std::same_as<raw_t, rect_ortho<T>>){
				if constexpr(std::is_const_v<std::remove_reference_t<R>>){
					return static_cast<const rect_ortho_trivial<T, true>&>(r);
				} else{
					return static_cast<rect_ortho_trivial<T, true>&>(r);
				}
			} else{
				return (r);
			}
		} else{
			return (r);
		}
	}

	template <typename R>
	[[nodiscard]] FORCE_INLINE static constexpr std::pair<vector2<T>, vector2<T>> bounds_of_(const R& r) noexcept{
		const auto& b = raw_ref_(r);
		if constexpr(detail::is_non_negative_rect_v<std::remove_cvref_t<R>>){
			return {b.src, b.src + b.extent};
		} else{
			const auto end = b.src + b.extent;
			return {
				vector2<T>{math::min(b.src.x, end.x), math::min(b.src.y, end.y)},
				vector2<T>{math::max(b.src.x, end.x), math::max(b.src.y, end.y)}
			};
		}
	}

public:
	using value_type = T;
	using vec_t = vector2<T>;

	vec_t src;
	vec_t extent;

	friend constexpr bool operator==(const rect_ortho_trivial&, const rect_ortho_trivial&) noexcept = default;

	friend std::ostream& operator<<(std::ostream& os, const rect_ortho_trivial& obj) noexcept{
		std::print(os, "[{}, {}, {}, {}]", obj.src.x, obj.src.y, obj.extent.x, obj.extent.y);
		return os;
	}

	[[nodiscard]] FORCE_INLINE static constexpr rect_ortho_trivial from_vert(
		typename vec_t::const_pass_t begin,
		typename vec_t::const_pass_t end) noexcept{
		return rect_ortho_trivial{begin, end - begin};
	}

	// =========================================================================
	// Read-only accessors
	// =========================================================================

	[[nodiscard]] FORCE_INLINE constexpr T get_src_x() const noexcept{
		return src.x;
	}

	[[nodiscard]] FORCE_INLINE constexpr T get_src_y() const noexcept{
		return src.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t get_src() const noexcept{
		return src;
	}

	[[nodiscard]] FORCE_INLINE constexpr T get_end_x() const noexcept{
		return src.x + extent.x;
	}

	[[nodiscard]] FORCE_INLINE constexpr T get_end_y() const noexcept{
		return src.y + extent.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t get_end() const noexcept{
		return src + extent;
	}

	[[nodiscard]] FORCE_INLINE constexpr T get_center_x() const noexcept{
		return src.x + extent.x / TWO;
	}

	[[nodiscard]] FORCE_INLINE constexpr T get_center_y() const noexcept{
		return src.y + extent.y / TWO;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t get_center() const noexcept{
		return src + extent / TWO;
	}

	[[nodiscard]] FORCE_INLINE constexpr T width() const noexcept{
		return extent.x;
	}

	[[nodiscard]] FORCE_INLINE constexpr T height() const noexcept{
		return extent.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t get_abs_extent() const noexcept{
		if constexpr(is_guaranteed_non_negative){
			return extent;
		} else{
			return extent.copy().to_abs();
		}
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t vert_00() const noexcept{
		return src;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t vert_10() const noexcept{
		return {src.x + extent.x, src.y};
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t vert_01() const noexcept{
		return {src.x, src.y + extent.y};
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t vert_11() const noexcept{
		return src + extent;
	}

	[[nodiscard]] FORCE_INLINE constexpr vec_t operator[](const std::integral auto i) const noexcept{
		switch(i & 0b11){
		case 0 : return vert_00();
		case 1 : return vert_10();
		case 2 : return vert_11();
		case 3 : return vert_01();
		default : std::unreachable();
		}
	}

	[[nodiscard]] FORCE_INLINE constexpr T diagonal_len2() const noexcept{
		return extent.length2();
	}

	[[nodiscard]] FORCE_INLINE constexpr T area() const noexcept{
		return extent.area();
	}

	[[nodiscard]] FORCE_INLINE constexpr bool is_zero_area() const noexcept{
		return !extent.x || !extent.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool is_roughly_zero_area(T margin) const noexcept
		requires (std::floating_point<T>){
		if constexpr(is_guaranteed_non_negative){
			return extent.x < margin || extent.y < margin;
		} else{
			return math::abs(extent.x) < margin || math::abs(extent.y) < margin;
		}
	}

	[[nodiscard]] FORCE_INLINE constexpr bool is_point(T margin) const noexcept{
		return extent.is_zero(margin);
	}

	[[nodiscard]] FORCE_INLINE constexpr bool is_point() const noexcept{
		return extent.is_zero();
	}

	template <std::floating_point Fp = float>
	[[nodiscard]] FORCE_INLINE constexpr Fp ratio() const noexcept{
		return static_cast<Fp>(extent.x) / static_cast<Fp>(extent.y);
	}

	template <std::floating_point Fp>
	[[nodiscard]] FORCE_INLINE constexpr Fp x_offset_ratio(const Fp x) const noexcept{
		return math::curve(x, static_cast<Fp>(src.x), static_cast<Fp>(src.x + extent.x));
	}

	template <std::floating_point Fp>
	[[nodiscard]] FORCE_INLINE constexpr Fp y_offset_ratio(const Fp y) const noexcept{
		return math::curve(y, static_cast<Fp>(src.y), static_cast<Fp>(src.y + extent.y));
	}

	template <std::floating_point Fp>
	[[nodiscard]] FORCE_INLINE constexpr vector2<Fp> offset_ratio(typename vector2<Fp>::const_pass_t v) const noexcept{
		return {this->x_offset_ratio(v.x), this->y_offset_ratio(v.y)};
	}

	// =========================================================================
	// Geometric predicates & queries (sign-aware for trivial, zero-cost for non-negative)
	// =========================================================================

	[[nodiscard]] FORCE_INLINE constexpr bool contains_strict(typename vec_t::const_pass_t v) const noexcept{
		const auto [mn, mx] = bounds_of_(*this);
		return v.x > mn.x && v.y > mn.y && v.x < mx.x && v.y < mx.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool contains_loose(typename vec_t::const_pass_t v) const noexcept{
		const auto [mn, mx] = bounds_of_(*this);
		return v.x >= mn.x && v.y >= mn.y && v.x <= mx.x && v.y <= mx.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool contains(typename vec_t::const_pass_t v) const noexcept{
		const auto [mn, mx] = bounds_of_(*this);
		return v.x >= mn.x && v.y >= mn.y && v.x < mx.x && v.y < mx.y;
	}

	template <typename Other>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool contains_strict(const Other& other) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(other);
		return
			b_min.x > a_min.x && b_max.x < a_max.x &&
			b_min.y > a_min.y && b_max.y < a_max.y;
	}

	template <typename Other>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool contains_loose(const Other& other) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(other);
		return
			b_min.x >= a_min.x && b_max.x <= a_max.x &&
			b_min.y >= a_min.y && b_max.y <= a_max.y;
	}

	template <typename Other>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool contains(const Other& other) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(other);
		return
			b_min.x >= a_min.x && b_max.x < a_max.x &&
			b_min.y >= a_min.y && b_max.y < a_max.y;
	}

	template <typename Other = default_other_t>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool overlap_exclusive(const Other& r) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(r);

		if constexpr(std::same_as<T, float>){
			if !consteval{
				__m128 vec1 = _mm_set_ps(b_min.y, b_min.x, a_min.y, a_min.x);
				__m128 vec2 = _mm_set_ps(a_max.y, a_max.x, b_max.y, b_max.x);
				__m128 cmp = _mm_cmplt_ps(vec1, vec2);
				return _mm_movemask_ps(cmp) == 0x0F;
			}
		}

		return
			a_min.x < b_max.x &&
			a_max.x > b_min.x &&
			a_min.y < b_max.y &&
			a_max.y > b_min.y;
	}

	template <typename Other = default_other_t>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool overlap_inclusive(const Other& r) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(r);

		if constexpr(std::same_as<T, float>){
			if !consteval{
				__m128 vec1 = _mm_set_ps(b_min.y, b_min.x, a_min.y, a_min.x);
				__m128 vec2 = _mm_set_ps(a_max.y, a_max.x, b_max.y, b_max.x);
				__m128 cmp = _mm_cmple_ps(vec1, vec2);
				return _mm_movemask_ps(cmp) == 0x0F;
			}
		}

		return
			a_min.x <= b_max.x &&
			a_max.x >= b_min.x &&
			a_min.y <= b_max.y &&
			a_max.y >= b_min.y;
	}

	template <typename Other = default_other_t>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr bool overlap_exclusive(
		const Other& r,
		typename vec_t::const_pass_t selfTrans,
		typename vec_t::const_pass_t otherTrans) const noexcept{
		const auto [a_min, a_max] = bounds_of_(*this);
		const auto [b_min, b_max] = bounds_of_(r);
		return
			a_min.x + selfTrans.x < b_max.x + otherTrans.x &&
			a_max.x + selfTrans.x > b_min.x + otherTrans.x &&
			a_min.y + selfTrans.y < b_max.y + otherTrans.y &&
			a_max.y + selfTrans.y > b_min.y + otherTrans.y;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool within_circle(vec_t pos, T radius) const noexcept{
		auto r2 = radius * radius;
		return
			pos.dst2(vert_00()) <= r2 &&
			pos.dst2(vert_11()) <= r2 &&
			pos.dst2(vert_01()) <= r2 &&
			pos.dst2(vert_10()) <= r2;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool within_ring(vec_t pos, T radius_from, T radius_to) const noexcept{
		const auto [near, far] = math::minmax(
			pos.dst2(vert_00()),
			pos.dst2(vert_11()),
			pos.dst2(vert_01()),
			pos.dst2(vert_10())
		);

		return near >= radius_from * radius_from && far <= radius_to * radius_to;
	}

	[[nodiscard]] FORCE_INLINE constexpr bool overlap_ring(vec_t pos, T radius_from, T radius_to) const noexcept{
		const auto [near, far] = math::minmax(
			pos.dst2(vert_00()),
			pos.dst2(vert_11()),
			pos.dst2(vert_01()),
			pos.dst2(vert_10())
		);

		return far >= radius_from * radius_from && near <= radius_to * radius_to;
	}

	template <std::invocable<vec_t> Fn>
	FORCE_INLINE constexpr void each(Fn func) const noexcept(std::is_nothrow_invocable_v<Fn, vec_t>)
		requires std::integral<T>{
		const auto [mn, mx] = bounds_of_(*this);
		for(T y = mn.y; y < mx.y; ++y){
			for(T x = mn.x; x < mx.x; ++x){
				std::invoke(func, vec_t{x, y});
			}
		}
	}

	template <std::predicate<vec_t> Fn>
	[[nodiscard]] FORCE_INLINE constexpr auto each_any(
		Fn func) const noexcept(std::is_nothrow_invocable_v<Fn, vec_t>) -> std::invoke_result_t<Fn, vec_t>
		requires std::integral<T>{
		const auto [mn, mx] = bounds_of_(*this);
		for(T y = mn.y; y < mx.y; ++y){
			for(T x = mn.x; x < mx.x; ++x){
				if(auto rst = std::invoke(func, vec_t{x, y})){
					return rst;
				}
			}
		}

		return std::invoke_result_t<Fn, vec_t>{};
	}

	template <std::invocable<vec_t> Fn>
	FORCE_INLINE constexpr void each_jump_src(Fn func) const noexcept(std::is_nothrow_invocable_v<Fn, vec_t>)
		requires std::integral<T>{
		if(is_zero_area()) return;
		const auto [mn, mx] = bounds_of_(*this);

		for(T x = mn.x + 1; x < mx.x; ++x){
			std::invoke(func, vec_t{x, mn.y});
		}

		for(T y = mn.y + 1; y < mx.y; ++y){
			for(T x = mn.x; x < mx.x; ++x){
				if(x != mn.x && y != mn.y) std::invoke(func, vec_t{x, y});
			}
		}
	}

	// =========================================================================
	// Deducing-this value-returning operations
	// =========================================================================

	template <typename Self>
	[[nodiscard]] FORCE_INLINE constexpr Self copy(this const Self& self) noexcept{
		return self;
	}

	template <mo_yanxi::arithmetic T_, typename Self>
	[[nodiscard]] FORCE_INLINE constexpr auto as(this const Self& self) noexcept{
		const auto& b = raw_ref_(self);
		if constexpr(IsNonNegativeBase){
			return rect_ortho<T_>{
				static_cast<T_>(b.src.x),
				static_cast<T_>(b.src.y),
				static_cast<T_>(b.extent.x),
				static_cast<T_>(b.extent.y)
			};
		} else{
			return rect_ortho_trivial<T_>{
				{static_cast<T_>(b.src.x), static_cast<T_>(b.src.y)},
				{static_cast<T_>(b.extent.x), static_cast<T_>(b.extent.y)}
			};
		}
	}

	template <typename Self>
	[[nodiscard]] FORCE_INLINE constexpr auto as_signed(this const Self& self) noexcept{
		if constexpr(std::is_unsigned_v<T>){
			return self.template as<std::make_signed_t<T>>();
		} else{
			return self;
		}
	}

	template <std::integral N, typename Self>
	[[nodiscard]] FORCE_INLINE auto round(this const Self& self) noexcept{
		const auto& b = raw_ref_(self);
		if constexpr(IsNonNegativeBase){
			return rect_ortho<N>{
				math::round<N>(b.src.x),
				math::round<N>(b.src.y),
				math::round<N>(b.extent.x),
				math::round<N>(b.extent.y)
			};
		} else{
			return rect_ortho_trivial<N>{
				{math::round<N>(b.src.x), math::round<N>(b.src.y)},
				{math::round<N>(b.extent.x), math::round<N>(b.extent.y)}
			};
		}
	}

	template <typename Self, typename Other = default_other_t>
		requires detail::same_scalar_rect<Other, T>
	[[nodiscard]] FORCE_INLINE constexpr Self intersection_with(this const Self& self, const Other& r) noexcept{
		const auto [a_min, a_max] = bounds_of_(self);
		const auto [b_min, b_max] = bounds_of_(r);

		const T maxSrcX = math::max(a_min.x, b_min.x);
		const T maxSrcY = math::max(a_min.y, b_min.y);
		const T minEndX = math::min(a_max.x, b_max.x);
		const T minEndY = math::min(a_max.y, b_max.y);

		const T w = math::clamp_positive(minEndX - maxSrcX);
		const T h = math::clamp_positive(minEndY - maxSrcY);

		if constexpr(IsNonNegativeBase){
			return Self{tags::unchecked, maxSrcX, maxSrcY, w, h};
		} else{
			return Self{{maxSrcX, maxSrcY}, {w, h}};
		}
	}

	template <typename Self>
	[[nodiscard]] FORCE_INLINE constexpr std::array<Self, 4> split(this const Self& self) noexcept{
		const auto& b = raw_ref_(self);
		const T x = b.src.x;
		const T y = b.src.y;
		const T w = b.extent.x / TWO;
		const T h = b.extent.y / TWO;

		if constexpr(IsNonNegativeBase){
			return std::array<Self, 4>{
				Self{tags::unchecked, x, y, w, h},
				Self{tags::unchecked, x + w, y, w, h},
				Self{tags::unchecked, x, y + h, w, h},
				Self{tags::unchecked, x + w, y + h, w, h}
			};
		} else{
			return std::array<Self, 4>{
				Self{{x, y}, {w, h}},
				Self{{x + w, y}, {w, h}},
				Self{{x, y + h}, {w, h}},
				Self{{x + w, y + h}, {w, h}}
			};
		}
	}

	// =========================================================================
	// Invariant-preserving mutators (deducing this -> shared with rect_ortho)
	// =========================================================================

	template <typename Self>
	FORCE_INLINE constexpr Self& move_x(this Self& self, const T x) noexcept{
		raw_ref_(self).src.x += x;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& move_y(this Self& self, const T y) noexcept{
		raw_ref_(self).src.y += y;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& move(this Self& self, const T x, const T y) noexcept{
		auto& b = raw_ref_(self);
		b.src.x += x;
		b.src.y += y;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& move(this Self& self, typename vec_t::const_pass_t mov) noexcept{
		raw_ref_(self).src += mov;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& set_src(this Self& self, const T x, const T y) noexcept{
		auto& b = raw_ref_(self);
		b.src.x = x;
		b.src.y = y;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& set_src(this Self& self, const vec_t& v) noexcept{
		raw_ref_(self).src = v;
		return self;
	}

	template <typename Self, typename Other>
		requires detail::same_scalar_rect<Other, T>
	FORCE_INLINE constexpr Self& set_src(this Self& self, const Other& other) noexcept{
		raw_ref_(self).src = raw_ref_(other).src;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& set_center(this Self& self, const T x, const T y) noexcept{
		auto& b = raw_ref_(self);
		b.src.x = x - b.extent.x / TWO;
		b.src.y = y - b.extent.y / TWO;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& set_center(this Self& self, typename vec_t::const_pass_t v) noexcept{
		auto& b = raw_ref_(self);
		b.src.x = v.x - b.extent.x / TWO;
		b.src.y = v.y - b.extent.y / TWO;
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& max_src(this Self& self, typename vec_t::const_pass_t v) noexcept{
		raw_ref_(self).src.max(v);
		return self;
	}

	template <mo_yanxi::arithmetic T1, mo_yanxi::arithmetic T2, typename Self>
	FORCE_INLINE constexpr Self& scl_pos(this Self& self, const T1 xScl, const T2 yScl) noexcept{
		raw_ref_(self).src.scl(xScl, yScl);
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& trunc(this Self& self) noexcept{
		auto& b = raw_ref_(self);
		b.src.trunc();
		b.extent.trunc();
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& trunc(this Self& self, T step) noexcept{
		auto& b = raw_ref_(self);
		b.src.trunc(step);
		b.extent.trunc(step);
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& trunc(this Self& self, const vector2<T>& step) noexcept{
		auto& b = raw_ref_(self);
		b.src.trunc(step);
		b.extent.trunc(step);
		return self;
	}

	template <typename Self>
	FORCE_INLINE constexpr Self& snap_to_wrap_bound_of(this Self& self, T tile_size) noexcept{
		auto& b = raw_ref_(self);
		auto [mn, mx] = bounds_of_(self);
		mn.floor(tile_size);
		mx.ceil(tile_size);
		b.src = mn;
		b.extent = mx - mn;
		return self;
	}

	/**
	 * @brief Set this to the minimum wrapper rect for original this and other.
	 */
	template <typename Self, typename Other = default_other_t>
		requires detail::same_scalar_rect<Other, T>
	FORCE_INLINE constexpr Self& expand_by(this Self& self, const Other& other) noexcept{
		const auto [a_min, a_max] = bounds_of_(self);
		const auto [b_min, b_max] = bounds_of_(other);
		const vec_t mn{math::min(a_min.x, b_min.x), math::min(a_min.y, b_min.y)};
		const vec_t mx{math::max(a_max.x, b_max.x), math::max(a_max.y, b_max.y)};

		auto& b = raw_ref_(self);
		b.src = mn;
		b.extent = mx - mn;
		return self;
	}

	// =========================================================================
	// Unconstrained mutators & conversions (for rect_ortho_trivial; overridden or
	// hidden by rect_ortho to preserve extent >= 0 invariant)
	// =========================================================================

	FORCE_INLINE constexpr rect_ortho_trivial& flip() noexcept{
		src += extent;
		extent = -extent;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& normalize() noexcept{
		if constexpr(!std::unsigned_integral<T>){
			if(extent.x < 0){
				src.x += extent.x;
				extent.x = -extent.x;
			}
			if(extent.y < 0){
				src.y += extent.y;
				extent.y = -extent.y;
			}
		}
		return *this;
	}

	[[nodiscard]] FORCE_INLINE constexpr rect_ortho<T> as_ortho() const noexcept
		requires mo_yanxi::arithmetic<T>;

	[[nodiscard]] FORCE_INLINE constexpr rect_ortho<T> as_ortho_unchecked() const noexcept
		requires mo_yanxi::arithmetic<T>;

	FORCE_INLINE constexpr rect_ortho_trivial& expand_x(const T x) noexcept{
		src.x -= x;
		extent.x += x * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& expand_y(const T y) noexcept{
		src.y -= y;
		extent.y += y * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& expand(const T x, const T y) noexcept{
		src.x -= x;
		src.y -= y;
		extent.x += x * TWO;
		extent.y += y * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& expand(const T v) noexcept{
		return expand(v, v);
	}

	FORCE_INLINE constexpr rect_ortho_trivial& expand(typename vec_t::const_pass_t expansion) noexcept{
		extent += expansion * TWO;
		src -= expansion;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& shrink_x(const T x) noexcept{
		src.x += x;
		extent.x -= x * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& shrink_y(const T y) noexcept{
		src.y += y;
		extent.y -= y * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& shrink(const T marginX, const T marginY) noexcept{
		src.x += marginX;
		src.y += marginY;
		extent.x -= marginX * TWO;
		extent.y -= marginY * TWO;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& shrink(const T margin) noexcept{
		return shrink(margin, margin);
	}

	FORCE_INLINE constexpr rect_ortho_trivial& shrink(typename vec_t::const_pass_t shrinsion) noexcept{
		extent -= shrinsion * TWO;
		src += shrinsion;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_width(const T w) noexcept{
		extent.x = w;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_height(const T h) noexcept{
		extent.y = h;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_size(const T x, const T y) noexcept{
		extent.x = x;
		extent.y = y;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_size(typename vec_t::const_pass_t v) noexcept{
		extent = v;
		return *this;
	}

	template <typename Other>
		requires detail::same_scalar_rect<Other, T>
	FORCE_INLINE constexpr rect_ortho_trivial& set_size(const Other& other) noexcept{
		extent = raw_ref_(other).extent;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& add_width(const T x) noexcept{
		extent.x += x;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& add_height(const T y) noexcept{
		extent.y += y;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& add_size(const T x, const T y) noexcept{
		extent.x += x;
		extent.y += y;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_end_x(const T x) noexcept{
		extent.x = x - src.x;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_end_y(const T y) noexcept{
		extent.y = y - src.y;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_end(const T x, const T y) noexcept{
		extent.x = x - src.x;
		extent.y = y - src.y;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_vert(const T srcX, const T srcY, const T endX, const T endY) noexcept{
		src.x = srcX;
		src.y = srcY;
		extent.x = endX - srcX;
		extent.y = endY - srcY;
		return *this;
	}

	FORCE_INLINE constexpr rect_ortho_trivial& set_vert(
		typename vec_t::const_pass_t begin,
		typename vec_t::const_pass_t end) noexcept{
		src = begin;
		extent = end - begin;
		return *this;
	}

	FORCE_INLINE constexpr void set(const T srcx, const T srcy, const T w, const T h) noexcept{
		src.x = srcx;
		src.y = srcy;
		extent.x = w;
		extent.y = h;
	}

	template <mo_yanxi::arithmetic T1, mo_yanxi::arithmetic T2>
	FORCE_INLINE constexpr rect_ortho_trivial& scl_size(const T1 xScl, const T2 yScl) noexcept{
		extent.template scl<std::common_type_t<T1, T2>>(xScl, yScl);
		return *this;
	}

	template <mo_yanxi::arithmetic T1, mo_yanxi::arithmetic T2>
	FORCE_INLINE constexpr rect_ortho_trivial& scl(const T1 xScl, const T2 yScl) noexcept{
		src.scl(xScl, yScl);
		extent.template scl<std::common_type_t<T1, T2>>(xScl, yScl);
		return *this;
	}

	template <mo_yanxi::arithmetic Ty>
	FORCE_INLINE constexpr rect_ortho_trivial& scl(const Ty s) noexcept{
		return scl<Ty, Ty>(s, s);
	}

	template <mo_yanxi::arithmetic N>
	FORCE_INLINE constexpr rect_ortho_trivial& scl(const vector2<N>& s) noexcept{
		return scl<N, N>(s.x, s.y);
	}

	FORCE_INLINE constexpr rect_ortho_trivial& trunc_vert() noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc();
		v11.trunc();
		return set_vert(v00, v11);
	}

	FORCE_INLINE constexpr rect_ortho_trivial& trunc_vert(T step) noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc(step);
		v11.trunc(step);
		return set_vert(v00, v11);
	}

	FORCE_INLINE constexpr rect_ortho_trivial& trunc_vert(const vector2<T>& step) noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc(step);
		v11.trunc(step);
		return set_vert(v00, v11);
	}
};

/**
 * \brief width, height should be always non-negative.
 * \tparam T Arithmetic Type
 */
export
template <mo_yanxi::arithmetic T>
class rect_ortho : protected rect_ortho_trivial<T, true>{
	using base = rect_ortho_trivial<T, true>;
	static constexpr T TWO{2};

	template <typename, bool>
	friend struct rect_ortho_trivial;

public:
	using value_type = T;
	using vec_t = vector2<T>;

	using base::src;

	// =========================================================================
	// Constructors
	// =========================================================================

	constexpr rect_ortho() noexcept : base{{}, {}}{}

	constexpr rect_ortho(tags::unchecked_t, const T srcX, const T srcY, const T width, const T height) noexcept
		: base{{srcX, srcY}, {width, height}}{
		if constexpr(!std::unsigned_integral<T>){
			assert(width >= 0 && height >= 0);
		}
	}

	constexpr rect_ortho(const T srcX, const T srcY, const T width, const T height) noexcept
		: base{{srcX, srcY}, {}}{
		this->set_size(width, height);
	}

	constexpr rect_ortho(const vec_t& center, const T width, const T height) noexcept
		: base{{}, {}}{
		this->set_size(width, height);
		this->set_center(center.x, center.y);
	}

	constexpr rect_ortho(const T width, const T height) noexcept
		: base{{}, {}}{
		this->set_size(width, height);
	}

	constexpr explicit rect_ortho(const vec_t& size) noexcept
		: base{{}, {}}{
		this->set_size(size);
	}

	constexpr explicit rect_ortho(tags::unchecked_t, const vec_t& size) noexcept
		: base{{}, size}{
		if constexpr(!std::unsigned_integral<T>){
			assert(size.x >= 0 && size.y >= 0);
		}
	}

	constexpr rect_ortho(const vec_t& center, T size) noexcept
		: base{center - vec_t{size / TWO, size / TWO}, {size, size}}{
		if constexpr(!std::unsigned_integral<T>){
			assert(size >= 0);
		}
	}

	/**
	 * @warning Create by vertex [src, end] instead of [src, size]
	 */
	constexpr rect_ortho(tags::from_vertex_t, const vec_t& src, const vec_t& end) noexcept
		: base{{}, {}}{
		this->set_vert(src, end);
	}

	/**
	 * @warning Create by vertex [src, end] instead of [src, size]
	 */
	constexpr rect_ortho(tags::unchecked_t, tags::from_vertex_t, const vec_t& bot_lft, const vec_t& top_rit) noexcept
		: base{bot_lft, top_rit - bot_lft}{
		assert(bot_lft.within_equal(top_rit));
	}

	constexpr rect_ortho(tags::unchecked_t, tags::from_extent_t, const vec_t& src, const vec_t& sz) noexcept
		: base{src, sz}{
		if constexpr(!std::unsigned_integral<T>){
			assert(sz.x >= 0);
			assert(sz.y >= 0);
		}
	}

	/**
	 * @brief Create by [src, size]
	 */
	constexpr rect_ortho(tags::from_extent_t, const vec_t& src, const vec_t& size) noexcept
		: base{src, {}}{
		this->set_size(size);
	}

	constexpr rect_ortho(tags::from_extent_t, const vec_t& src, const T width, const T height) noexcept
		: base{src, {}}{
		this->set_size(width, height);
	}

	constexpr explicit rect_ortho(const T size) noexcept
		: base{{}, {}}{
		this->set_size(size, size);
	}

	constexpr explicit rect_ortho(const rect_ortho_trivial<T>& raw) noexcept
		: base{raw.src, {}}{
		this->set_size(raw.extent);
	}

	constexpr explicit rect_ortho(tags::unchecked_t, const rect_ortho_trivial<T>& raw) noexcept
		: base{raw.src, raw.extent}{
		if constexpr(!std::unsigned_integral<T>){
			assert(raw.extent.x >= 0 && raw.extent.y >= 0);
		}
	}

	// =========================================================================
	// Conversions & Operators
	// =========================================================================

	[[nodiscard]] FORCE_INLINE constexpr explicit(false) operator rect_ortho_trivial<T>() const noexcept{
		return rect_ortho_trivial<T>{base::src, base::extent};
	}

	friend constexpr bool operator==(const rect_ortho& lhs, const rect_ortho& rhs) noexcept = default;

	friend std::ostream& operator<<(std::ostream& os, const rect_ortho& obj) noexcept{
		std::print(os, "[{}, {}, {}, {}]", obj.src.x, obj.src.y, obj.base::extent.x, obj.base::extent.y);
		return os;
	}

	// =========================================================================
	// Re-exported read-only queries & invariant-preserving mutators from base
	// =========================================================================

	using base::get_src_x;
	using base::get_src_y;
	using base::get_src;
	using base::get_end_x;
	using base::get_end_y;
	using base::get_end;
	using base::get_center_x;
	using base::get_center_y;
	using base::get_center;
	using base::width;
	using base::height;
	using base::get_abs_extent;
	using base::vert_00;
	using base::vert_10;
	using base::vert_01;
	using base::vert_11;
	using base::operator[];
	using base::diagonal_len2;
	using base::area;
	using base::is_zero_area;
	using base::is_roughly_zero_area;
	using base::is_point;
	using base::ratio;
	using base::x_offset_ratio;
	using base::y_offset_ratio;
	using base::offset_ratio;

	using base::contains_strict;
	using base::contains_loose;
	using base::contains;
	using base::overlap_exclusive;
	using base::overlap_inclusive;
	using base::within_circle;
	using base::within_ring;
	using base::overlap_ring;
	using base::each;
	using base::each_any;
	using base::each_jump_src;

	using base::copy;
	using base::as;
	using base::as_signed;
	using base::round;
	using base::intersection_with;
	using base::split;

	using base::move_x;
	using base::move_y;
	using base::move;
	using base::set_src;
	using base::set_center;
	using base::max_src;
	using base::scl_pos;
	using base::trunc;
	using base::snap_to_wrap_bound_of;
	using base::expand_by;

	[[nodiscard]] FORCE_INLINE constexpr vec_t extent() const noexcept{
		return base::extent;
	}

	// =========================================================================
	// Invariant-enforcing mutators (maintain base::extent >= 0)
	// =========================================================================

	template <mo_yanxi::arithmetic N>
	FORCE_INLINE constexpr auto& set_width(const N w) noexcept{
		if constexpr(std::is_unsigned_v<N>){
			base::extent.x = static_cast<T>(w);
		} else{
			if(w >= 0){
				base::extent.x = static_cast<T>(w);
			} else{
				T abs = -static_cast<T>(w);
				src.x -= abs;
				base::extent.x = abs;
			}
		}

		return *this;
	}

	template <mo_yanxi::arithmetic N>
	FORCE_INLINE constexpr auto& set_height(const N h) noexcept{
		if constexpr(std::is_unsigned_v<N>){
			base::extent.y = static_cast<T>(h);
		} else{
			if(h >= 0){
				base::extent.y = static_cast<T>(h);
			} else{
				T abs = -static_cast<T>(h);
				src.y -= abs;
				base::extent.y = abs;
			}
		}

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& add_size(const T x, const T y) noexcept requires (mo_yanxi::signed_number<T>){
		this->set_width<T>(base::extent.x + x);
		this->set_height<T>(base::extent.y + y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& add_width(const T x) noexcept{
		this->set_width<T>(base::extent.x + x);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& add_height(const T y) noexcept{
		this->set_height<T>(base::extent.y + y);

		return *this;
	}

	template <mo_yanxi::arithmetic N>
	FORCE_INLINE constexpr rect_ortho& add_size(const N x, const N y) noexcept{
		using S = std::make_signed_t<T>;
		this->set_width<S>(static_cast<S>(base::extent.x) + static_cast<S>(x));
		this->set_height<S>(static_cast<S>(base::extent.y) + static_cast<S>(y));

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& shrink_by(typename vec_t::const_pass_t directionAndSize) noexcept{
		const T minX = math::min(math::abs(directionAndSize.x), base::extent.x);
		base::extent.x -= minX;

		if(directionAndSize.x > 0){
			src.x += minX;
		}

		const T minY = math::min(math::abs(directionAndSize.y), base::extent.y);
		base::extent.y -= minY;

		if(directionAndSize.y > 0){
			src.y += minY;
		}

		return *this;
	}

	FORCE_INLINE constexpr void set_larger_width(const T v) noexcept{
		if constexpr(std::is_unsigned_v<T>){
			if(v > base::extent.x){
				this->set_width<T>(v);
			}
		} else{
			T abs = static_cast<T>(v < 0 ? -v : v);
			if(abs > base::extent.x){
				this->set_width<T>(v);
			}
		}
	}

	FORCE_INLINE constexpr void set_larger_height(const T v) noexcept{
		if constexpr(std::is_unsigned_v<T>){
			if(v > base::extent.y){
				this->set_height<T>(v);
			}
		} else{
			T abs = static_cast<T>(v < 0 ? -v : v);
			if(abs > base::extent.y){
				this->set_height<T>(v);
			}
		}
	}

	FORCE_INLINE constexpr void set_shorter_width(const T v) noexcept{
		if constexpr(std::is_unsigned_v<T>){
			if(v < base::extent.x){
				this->set_width<T>(v);
			}
		} else{
			T abs = static_cast<T>(v < 0 ? -v : v);
			if(abs < base::extent.x){
				this->set_width<T>(v);
			}
		}
	}

	FORCE_INLINE constexpr void set_shorter_height(const T v) noexcept{
		if constexpr(std::is_unsigned_v<T>){
			if(v < base::extent.y){
				this->set_height<T>(v);
			}
		} else{
			T abs = static_cast<T>(v < 0 ? -v : v);
			if(abs < base::extent.y){
				this->set_height<T>(v);
			}
		}
	}

	FORCE_INLINE constexpr rect_ortho& set_end(const T x, const T y) noexcept{
		this->set_end_x(x);
		this->set_end_y(y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& set_end_x(const T x) noexcept{
		this->set_width(x - src.x);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& set_end_y(const T y) noexcept{
		this->set_height(y - src.y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& set_size(const T x, const T y) noexcept{
		this->set_width(x);
		this->set_height(y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& set_size(typename vec_t::const_pass_t v) noexcept{
		return this->set_size(v.x, v.y);
	}

	template <typename Other>
		requires detail::same_scalar_rect<Other, T>
	FORCE_INLINE constexpr rect_ortho& set_size(const Other& other) noexcept{
		const auto& ext = base::raw_ref_(other).extent;
		this->set_width(ext.x);
		this->set_height(ext.y);

		return *this;
	}

	template <mo_yanxi::arithmetic T1, mo_yanxi::arithmetic T2>
	FORCE_INLINE constexpr rect_ortho& scl_size(const T1 xScl, const T2 yScl) noexcept{
		if constexpr(std::unsigned_integral<T>){
			CHECKED_ASSUME(xScl >= 0);
			CHECKED_ASSUME(yScl >= 0);
		}

		base::extent.template scl<std::common_type_t<T1, T2>>(xScl, yScl);

		if(xScl < 0){
			src.x += base::extent.x;
			base::extent.x = -base::extent.x;
		}

		if(yScl < 0){
			src.y += base::extent.y;
			base::extent.y = -base::extent.y;
		}

		return *this;
	}

	template <mo_yanxi::arithmetic T1, mo_yanxi::arithmetic T2>
	FORCE_INLINE constexpr rect_ortho& scl(const T1 xScl, const T2 yScl) noexcept{
		(void)this->scl_pos<T1, T2>(xScl, yScl);
		return this->scl_size<T1, T2>(xScl, yScl);
	}

	template <mo_yanxi::arithmetic Ty>
	FORCE_INLINE constexpr rect_ortho& scl(const Ty s) noexcept{
		(void)this->scl_pos<Ty, Ty>(s, s);
		return this->scl_size<Ty, Ty>(s, s);
	}

	template <mo_yanxi::arithmetic N>
	FORCE_INLINE constexpr rect_ortho& scl(const vector2<N>& s) noexcept{
		(void)this->scl_pos<N, N>(s.x, s.y);
		return this->scl_size<N, N>(s.x, s.y);
	}

	FORCE_INLINE constexpr void set(const T srcx, const T srcy, const T width, const T height) noexcept{
		src.x = srcx;
		src.y = srcy;

		this->set_width<T>(width);
		this->set_height<T>(height);
	}

	FORCE_INLINE constexpr rect_ortho& set_vert(const T srcX, const T srcY, const T endX, const T endY) noexcept{
		const auto [minX, maxX] = math::minmax(srcX, endX);
		const auto [minY, maxY] = math::minmax(srcY, endY);
		src.x = minX;
		src.y = minY;
		base::extent.x = maxX - minX;
		base::extent.y = maxY - minY;

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& set_vert(
		typename vec_t::const_pass_t begin,
		typename vec_t::const_pass_t end) noexcept{
		return this->set_vert(begin.x, begin.y, end.x, end.y);
	}

	FORCE_INLINE constexpr rect_ortho& trunc_vert() noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc();
		v11.trunc();
		return this->set_vert(v00, v11);
	}

	FORCE_INLINE constexpr rect_ortho& trunc_vert(T step) noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc(step);
		v11.trunc(step);
		return this->set_vert(v00, v11);
	}

	FORCE_INLINE constexpr rect_ortho& trunc_vert(const vector2<T>& step) noexcept{
		auto v00 = vert_00();
		auto v11 = vert_11();
		v00.trunc(step);
		v11.trunc(step);
		return this->set_vert(v00, v11);
	}

	FORCE_INLINE constexpr rect_ortho& expand_x(T x) noexcept{
		if constexpr(std::unsigned_integral<T>){
			src.x -= x;
			base::extent.x += x * TWO;
		} else{
			auto doubleX = x * TWO;
			if(-doubleX > base::extent.x){
				src.x += base::extent.x / TWO;
				base::extent.x = 0;
			} else{
				src.x -= x;
				base::extent.x += doubleX;
			}
		}

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& expand_y(T y) noexcept{
		if constexpr(std::unsigned_integral<T>){
			src.y -= y;
			base::extent.y += y * TWO;
		} else{
			auto doubleY = y * TWO;
			if(-doubleY > base::extent.y){
				src.y += base::extent.y / TWO;
				base::extent.y = 0;
			} else{
				src.y -= y;
				base::extent.y += doubleY;
			}
		}

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& expand(const T x, const T y) noexcept{
		(void)this->expand_x(x);
		(void)this->expand_y(y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& expand(const T v) noexcept{
		(void)this->expand_x(v);
		(void)this->expand_y(v);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& expand(const vector2<T> vec) noexcept{
		(void)this->expand_x(vec.x);
		(void)this->expand_y(vec.y);

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& shrink_x(T x) noexcept{
		auto doubleX = x * TWO;
		if(doubleX > base::extent.x){
			src.x += base::extent.x / TWO;
			base::extent.x = 0;
		} else{
			src.x += x;
			base::extent.x -= doubleX;
		}

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& shrink_y(T y) noexcept{
		auto doubleY = y * TWO;
		if(doubleY > base::extent.y){
			src.y += base::extent.y / TWO;
			base::extent.y = 0;
		} else{
			src.y += y;
			base::extent.y -= doubleY;
		}

		return *this;
	}

	FORCE_INLINE constexpr rect_ortho& shrink(const T marginX, const T marginY) noexcept{
		(void)this->shrink_x(marginX);
		return this->shrink_y(marginY);
	}

	FORCE_INLINE constexpr rect_ortho& shrink(typename vec_t::const_pass_t margin) noexcept{
		(void)this->shrink_x(margin.x);
		return this->shrink_y(margin.y);
	}

	FORCE_INLINE constexpr rect_ortho& shrink(const T margin) noexcept{
		return this->shrink(margin, margin);
	}
};

template <typename T, bool IsNonNegativeBase>
[[nodiscard]] FORCE_INLINE constexpr rect_ortho<T> rect_ortho_trivial<T, IsNonNegativeBase>::as_ortho() const noexcept
	requires mo_yanxi::arithmetic<T>{
	return rect_ortho<T>{rect_ortho_trivial<T, false>{src, extent}};
}

template <typename T, bool IsNonNegativeBase>
[[nodiscard]] FORCE_INLINE constexpr rect_ortho<T> rect_ortho_trivial<T, IsNonNegativeBase>::as_ortho_unchecked() const noexcept
	requires mo_yanxi::arithmetic<T>{
	return rect_ortho<T>{tags::unchecked, rect_ortho_trivial<T, false>{src, extent}};
}

export using frect = rect_ortho<float>;
export using irect = rect_ortho<int>;
export using urect = rect_ortho<unsigned int>;

export
template <typename T>
using raw_rect = rect_ortho_trivial<T>;

export using raw_frect = raw_rect<float>;
export using raw_irect = raw_rect<int>;
export using raw_urect = raw_rect<unsigned int>;

// Compile-time layout & conversion contract checks
static_assert(std::is_trivial_v<raw_frect>);
static_assert(std::is_aggregate_v<raw_frect>);
static_assert(std::is_standard_layout_v<raw_frect>);
static_assert(std::is_trivially_copyable_v<frect>);
static_assert(std::is_standard_layout_v<frect>);
static_assert(sizeof(frect) == sizeof(raw_frect));
static_assert(sizeof(irect) == sizeof(raw_irect));
static_assert(sizeof(urect) == sizeof(raw_urect));
static_assert(std::is_convertible_v<frect, raw_frect>);
static_assert(std::is_convertible_v<const frect&, const raw_frect&>);
static_assert(!std::is_convertible_v<frect&, raw_frect&>);
static_assert(!std::is_convertible_v<raw_frect, frect>);

export
template <std::floating_point T>
constexpr rect_ortho<T> InfRect{
		tags::unchecked,
		-std::numeric_limits<T>::infinity(),
		-std::numeric_limits<T>::infinity(),
		std::numeric_limits<T>::infinity(),
		std::numeric_limits<T>::infinity(),
	};

namespace rect{
export
template <typename T>
	requires (!std::is_unsigned_v<T>)
std::array<rect_ortho<T>, 4> get_proximity_of(const rect_ortho<T>& region, T margin = T{1}){
	if constexpr(!std::unsigned_integral<T>){
		assert(margin >= 0);
	}

	return {
			rect_ortho<T>{tags::unchecked, tags::from_extent, region.vert_10(), {margin, region.height()}},
			rect_ortho<T>{tags::unchecked, tags::from_extent, region.vert_01(), {region.width(), margin}},
			rect_ortho<T>{tags::from_extent, region.vert_00(), -margin, region.height()},
			rect_ortho<T>{tags::from_extent, region.vert_00(), region.width(), -margin},
		};
}

export
template <bool skip_overlap_check = false, arithmetic T>
FORCE_INLINE constexpr rect_ortho<T> find_largest_non_edge_exclusive_intersecting_rect(
	const rect_ortho<T>& self,
	const rect_ortho<T>& obstacle) noexcept{
	// --- 阶段 1: 检查不相交或完全包含的快速路径 ---

	if constexpr(!skip_overlap_check){
		// 如果不重叠（包括边界），self 本身就是答案。
		if(!self.overlap_exclusive(obstacle)){
			return self;
		}
	}

	// 计算交集。
	const auto intersection = self.intersection_with(obstacle);

	// 如果 self 完全被交集覆盖（即 self 在 obstacle 内部），则没有有效空间。
	// 返回一个位于 self 起点但面积为零的矩形。
	if(intersection.get_src() == self.get_src() && intersection.extent() == self.extent()){
		return rect_ortho<T>{tags::unchecked, tags::from_extent, self.get_src(), math::vector2<T>{T{0}, T{0}}};
	}

	// --- 阶段 2: 预计算边界坐标以提高性能和可读性 ---
	const T self_x1 = self.get_src_x();
	const T self_y1 = self.get_src_y();
	const T self_x2 = self.get_end_x();
	const T self_y2 = self.get_end_y();

	const T isect_x1 = intersection.get_src_x();
	const T isect_y1 = intersection.get_src_y();
	const T isect_x2 = intersection.get_end_x();
	const T isect_y2 = intersection.get_end_y();

	// --- 阶段 3: 创建候选区域并找到最大者 ---

	// 将四个候选区域存储在数组中，便于后续处理。
	const std::array candidates = {
		// 候选 1: 交集左侧的区域
		rect_ortho{tags::unchecked, self_x1, self_y1, isect_x1 - self_x1, self_y2 - self_y1},

		// 候选 2: 交集右侧的区域
		rect_ortho{tags::unchecked, isect_x2, self_y1, self_x2 - isect_x2, self_y2 - self_y1},

		// 候选 3: 交集下方的区域
		rect_ortho{tags::unchecked, self_x1, self_y1, self_x2 - self_x1, isect_y1 - self_y1},

		// 候选 4: 交集上方的区域
		rect_ortho{tags::unchecked, self_x1, isect_y2, self_x2 - self_x1, self_y2 - isect_y2}
	};

	unsigned maxArea = candidates[0].area();
	unsigned idx{};

	for(unsigned i = 1; i < 4; ++i){
		if(const auto a = candidates[i].area(); a > maxArea){
			maxArea = a;
			idx = i;
		}
	}

	return candidates[idx];
}

export
template <arithmetic T>
[[nodiscard]] rect_ortho<T> fit_rect_within_bound(const rect_ortho<T>& bound, const rect_ortho<T>& tofit){
	if(bound.contains_loose(tofit)){
		return tofit;
	}

	auto off = tofit.src;
	auto sz = tofit.extent();
	if(tofit.width() <= bound.width()){
		if(tofit.get_src_x() < bound.get_src_x()){
			off.x = bound.get_src_x();
		} else if(tofit.get_end_x() > bound.get_end_x()){
			off.x = bound.get_end_x() - tofit.width();
		}
	} else{
		sz.x = bound.width();
	}

	if(tofit.height() <= bound.height()){
		if(tofit.get_src_y() < bound.get_src_y()){
			off.y = bound.get_src_y();
		} else if(tofit.get_end_y() > bound.get_end_y()){
			off.y = bound.get_end_y() - tofit.height();
		}
	} else{
		sz.y = bound.height();
	}

	return {tags::unchecked, tags::from_extent, off, sz};
}

export
template <arithmetic T>
FORCE_INLINE constexpr math::section<vector2<T>> get_closest_points(
	const rect_ortho<T>& rect_a,
	const rect_ortho<T>& rect_b) noexcept{
	constexpr static auto solve_axis = [] FORCE_INLINE (T min_a, T max_a, T min_b, T max_b) static -> section<T>{
		// 情况 1: 区间 A 完全在 区间 B 的左侧 (max_a <= min_b)
		// 最近点是 A 的右端点和 B 的左端点
		if(max_a <= min_b){
			return {max_a, min_b};
		}
		// 情况 2: 区间 A 完全在 区间 B 的右侧 (min_a >= max_b)
		// 最近点是 A 的左端点和 B 的右端点
		if(min_a >= max_b){
			return {min_a, max_b};
		}

		// 情况 3: 区间重叠
		// 距离为 0，理论上交集内的任意点都满足条件。
		// 为了确定性，我们选择交集区域的起始点：max(min_a, min_b)
		auto intersection_start = (min_a > min_b) ? min_a : min_b;
		return {intersection_start, intersection_start};
	};

	const auto [ax, bx] = solve_axis(
		rect_a.get_src_x(), rect_a.get_end_x(),
		rect_b.get_src_x(), rect_b.get_end_x()
	);

	const auto [ay, by] = solve_axis(
		rect_a.get_src_y(), rect_a.get_end_y(),
		rect_b.get_src_y(), rect_b.get_end_y()
	);

	// 组合结果
	return {vector2<T>{ax, ay}, vector2<T>{bx, by}};
}

export
template <arithmetic T>
[[nodiscard]] constexpr section<vector2<T>> get_closest_vertex_pair(
	const rect_ortho<T>& r1,
	const rect_ortho<T>& r2) noexcept{
	vector2<T> best_v1;
	vector2<T> best_v2;

	auto min_d2 = std::numeric_limits<T>::max();

	for(int i = 0; i < 4; ++i){
		const auto v1 = r1[i];

		for(int j = 0; j < 4; ++j){
			const auto v2 = r2[j];
			const auto d2 = v1.dst2(v2);

			if(d2 < min_d2){
				min_d2 = d2;
				best_v1 = v1;
				best_v2 = v2;
			}
		}
	}

	return {best_v1, best_v2};
}
}
}
