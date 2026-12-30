module;

#include "mo_yanxi/adapted_attributes.hpp"
#include <cassert>

#define MATH_ATTR CONST_FN FORCE_INLINE inline
#define MATH_ASSERT(expr) CHECKED_ASSUME(expr)

export module mo_yanxi.math;

import std;
import mo_yanxi.concepts;

//TODO clean up

namespace mo_yanxi::math{
namespace cpo_abs{
template <class T>
void abs(const T&) noexcept = delete;

struct impl{
	template <arithmetic T>
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr T operator()(T v) noexcept{
		if constexpr(std::unsigned_integral<T>) return v;
		if consteval{
			return v < 0 ? -v : v;
		}
		return std::abs(v);
	}

	template <typename T>
		requires requires(const T& v){
			requires !arithmetic<T>;
			{ abs(v) } noexcept -> arithmetic;
		}
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr auto operator()(const T& val) noexcept{
		return abs(val);
	}
};
}

namespace cpo_sqr{
template <class T>
void sqr(const T&) noexcept = delete;

struct impl{
	template <arithmetic T>
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr T operator()(T v) noexcept{
		return v * v;
	}

	template <typename T>
		requires requires(const T& v){
			requires !arithmetic<T>;
			{ sqr(v) } -> arithmetic;
		}
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr auto operator()(const T& val) noexcept{
		return sqr(val);
	}
};
}


namespace cpo_fma{

template <class T>
void fma(const T&, const T&, const T&) noexcept = delete;

// 1. 提取 ADL 检查为独立 Concept
template <typename T1, typename T2, typename T3>
concept has_adl_fma = requires(T1 v1, T2 v2, T3 v3){
	{ fma(v1, v2, v3) } noexcept -> std::convertible_to<T1>;
};

// 2. 提取浮点算术检查为独立 Concept
// 注意：加入了 requires { typename ... } 防御，防止因为某些类型没有 common_type 而导致编译错误
template <typename T1, typename T2, typename T3>
concept is_floating_point_fma =
	std::is_arithmetic_v<T1> &&
	std::is_arithmetic_v<T2> &&
	std::is_arithmetic_v<T3> &&
	requires { typename std::common_type_t<T1, T2, T3>; } &&
	std::floating_point<std::common_type_t<T1, T2, T3>>;

struct impl{
	// 优先级 1: 满足 ADL 自定义实现
	template <typename T1, typename T2, typename T3>
	   requires has_adl_fma<T1, T2, T3>
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr auto operator()(
	   const T1& a, const T2& b, const T3& c) noexcept{
		return fma(a, b, c);
	}

	// 优先级 2: 没有 ADL 实现，且满足公共浮点数条件
	template <typename T1, typename T2, typename T3>
	   requires (!has_adl_fma<T1, T2, T3> && is_floating_point_fma<T1, T2, T3>)
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr auto operator()(
	   const T1 a, const T2 b, const T3 c) noexcept{
		using CT = std::common_type_t<T1, T2, T3>;
		if consteval{
			return static_cast<CT>(a) * static_cast<CT>(b) + static_cast<CT>(c);
		}
		return std::fma(static_cast<CT>(a), static_cast<CT>(b), static_cast<CT>(c));
	}

	// 优先级 3: 后备方案（既没有 ADL 匹配，也不满足浮点运算时启用）
	template <typename T1, typename T2, typename T3>
	   requires (!has_adl_fma<T1, T2, T3> && !is_floating_point_fma<T1, T2, T3>)
	[[nodiscard]] CONST_FN FORCE_INLINE static constexpr auto operator()(
	   const T1& a, const T2& b, const T3& c) noexcept{
		using product_type = decltype(a * b);
		return static_cast<product_type>(a * b) + static_cast<product_type>(c);
	}
};

} // namespace cpo_fma

inline namespace cpo{
export inline constexpr cpo_abs::impl abs;
export inline constexpr cpo_sqr::impl sqr;
export inline constexpr cpo_fma::impl fma;
}


/**
 * \return a correCt dst value safe for unsigned numbers, can be negative if params are signed.
 */
export
template <arithmetic T>
MATH_ATTR T constexpr dst_safe(const T src, const T dst) noexcept{
	if constexpr(std::unsigned_integral<T>){
		return src > dst ? src - dst : dst - src;
	} else{
		return dst - src;
	}
}

export
template <arithmetic T>
MATH_ATTR T constexpr dst_abs(const T src, const T dst) noexcept{
	return src > dst ? src - dst : dst - src;
}

namespace cpo_distance{
template <class T>
void distance(const T&, const T&) noexcept = delete;

template <class T>
concept Use_ADL_distance = requires(const T& lhs, const T& rhs){
	{ distance(lhs, rhs) } -> arithmetic;
};

struct impl{
	template <arithmetic T>
	[[nodiscard]] FORCE_INLINE static constexpr T operator()(T lhs, T rhs) noexcept{
		if constexpr(std::unsigned_integral<T>){
			return math::dst_safe(lhs, rhs);
		} else{
			return math::abs(lhs - rhs);
		}
	}

	template <typename T>
		requires (!arithmetic<T>)
	[[nodiscard]] FORCE_INLINE static constexpr auto operator()(const T& lhs, const T& rhs) noexcept{
		if constexpr(Use_ADL_distance<T>){
			return distance(lhs, rhs);
		} else{
			return abs(lhs - rhs);
		}
	}
};
} // namespace _Swap

inline namespace cpo{
export inline constexpr cpo_distance::impl distance;
}
}

namespace mo_yanxi::math{

export constexpr float inline pi = std::numbers::pi_v<float>;

export
template <std::floating_point Fp>
constexpr inline Fp pi_v = std::numbers::pi_v<Fp>;

export
template <std::floating_point Fp>
constexpr inline Fp pi_2_v = std::numbers::pi_v<Fp> * static_cast<Fp>(2);
export
template <std::floating_point Fp>
constexpr inline Fp pi_half_v = std::numbers::pi_v<Fp> / static_cast<Fp>(2);

export constexpr inline float pi_half = pi_half_v<float>;
export constexpr inline float pi_2 = pi_2_v<float>;

export
template <std::floating_point Fp>
constexpr inline Fp e_v = std::numbers::e_v<Fp>;
export
template <std::floating_point Fp>
constexpr inline Fp sqrt2_v = std::numbers::sqrt2_v<Fp>;
export
template <std::floating_point Fp>
constexpr inline Fp sqrt2_inv_v = static_cast<Fp>(1) / std::numbers::sqrt2_v<Fp>;
export
template <std::floating_point Fp>
constexpr inline Fp sqrt3_v = std::numbers::sqrt3_v<Fp>;


export constexpr inline float e = std::numbers::e_v<float>;
export constexpr inline float sqrt2 = std::numbers::sqrt2_v<float>;
export constexpr inline float sqrt2_inv = 1.f / std::numbers::sqrt2_v<float>;
export constexpr inline float sqrt3 = std::numbers::sqrt3_v<float>;

export constexpr inline float circle_deg_full = 360.0f;
export constexpr inline float circle_deg_half = 180.0f;

export
template <std::floating_point Fp>
constexpr Fp inline rad_to_deg_v = static_cast<Fp>(180) / std::numbers::pi_v<Fp>;

export
template <std::floating_point Fp>
constexpr Fp inline deg_to_rad_v = std::numbers::pi_v<Fp> / static_cast<Fp>(180);

export constexpr float inline rad_to_deg = rad_to_deg_v<float>;
export constexpr float inline deg_to_rad = deg_to_rad_v<float>;

constexpr inline int BIG_ENOUGH_INT = 16 * 1024;
constexpr inline double BIG_ENOUGH_FLOOR = BIG_ENOUGH_INT;
constexpr inline double CEIL = 0.99999;
constexpr inline double BIG_ENOUGH_ROUND = static_cast<double>(BIG_ENOUGH_INT) + 0.5f;

/**
 * @brief indicate a floating point generally in [0, 1]
 */
export using progress_t = float;

export
template <arithmetic T>
constexpr bool isinf(T val) noexcept{
	if constexpr(std::floating_point<T>){
		if consteval{
			return abs(val) > std::numeric_limits<T>::max();
		}
	}

	return std::isinf(val);
}

export
template <arithmetic T>
constexpr bool isnan(T val) noexcept{
	if constexpr(std::floating_point<T>){
		if consteval{
			return val != val;
		}
	}

	return std::isnan(val);
}

export
template <typename T>
MATH_ATTR constexpr bool signbit(T val) noexcept{
	if consteval{
		if constexpr (std::floating_point<T>){
			if constexpr (std::is_same_v<T, float>) {
				const std::uint32_t bits = std::bit_cast<std::uint32_t>(val);
				const std::uint32_t mask = 1U << std::numeric_limits<std::int32_t>::digits;
				return static_cast<bool>(bits & mask);
			} else if constexpr (std::is_same_v<T, double>) {
				// double 为 64 位，符号位在第 63 位（最高位）
				const std::uint64_t bits = std::bit_cast<std::uint64_t>(val);
				const std::uint64_t mask = 1ULL << std::numeric_limits<std::int64_t>::digits;
				return static_cast<bool>(bits & mask);
			}else{
				//not accurate for long double, anyway I never use that
				return val < 0;
			}
		}else{
			return val < 0;
		}
	} else{
		return std::signbit(val);
	}
}

export
template <typename T>
MATH_ATTR constexpr T copysign(T val, T sgn) noexcept{
	if consteval{
		val = abs(val);
		return math::signbit(sgn) ? -val : val;
	} else{
		//TODO requires optimize
		return std::copysign(val, sgn);
	}
}

template <typename T>
[[nodiscard]] MATH_ATTR constexpr T conditional_negate(T x, bool flip) noexcept {
	static_assert(!std::is_unsigned_v<T>);

	if constexpr (std::is_floating_point_v<T>){
		assert(!math::isnan(x) && "Input cannot be NaN");
	}else if constexpr (std::is_integral_v<T>){
		assert((x != std::numeric_limits<T>::min() || !flip) && "Input cannot be NaN");
	}

	if constexpr (std::is_same_v<T, float>) {
		static_assert(std::numeric_limits<T>::is_iec559, "Requires IEEE 754 format.");
		const std::uint32_t bits = std::bit_cast<std::uint32_t>(x);
		const std::uint32_t mask = static_cast<std::uint32_t>(flip) << std::numeric_limits<std::int32_t>::digits;
		return std::bit_cast<float>(bits ^ mask);
	} else if constexpr (std::is_same_v<T, double>) {
		static_assert(std::numeric_limits<T>::is_iec559, "Requires IEEE 754 format.");
		const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
		const std::uint64_t mask = static_cast<std::uint64_t>(flip) << std::numeric_limits<std::int64_t>::digits;
		return std::bit_cast<double>(bits ^ mask);
	} else {
		return flip ? -x : x;
	}
}

export
template <typename T>
struct cos_sin_result{
	T cos;
	T sin;
};

template <std::floating_point T>
MATH_ATTR constexpr T poly_sin_impl(T x2) noexcept {
    return T(1.0) + x2 * (T(-0.166666546) + x2 * (T(0.00833216076) + x2 * T(-0.000195152959)));
}

template <std::floating_point T>
MATH_ATTR constexpr T poly_cos_impl(T x2) noexcept {
    return T(1.0) + x2 * (T(-0.5) + x2 * (T(0.0416664568) + x2 * (T(-0.00138873163) + x2 * T(0.0000244331571))));
}

template <std::floating_point T>
MATH_ATTR constexpr T taylor_sin_impl(T x2) noexcept {
	T acc = T(1);
	for(int k = 12; k >= 1; --k){
		acc = T(1) - x2 * acc / static_cast<T>(2 * k * (2 * k + 1));
	}
	return acc;
}

template <std::floating_point T>
MATH_ATTR constexpr T taylor_cos_impl(T x2) noexcept {
	T acc = T(1);
	for(int k = 12; k >= 1; --k){
		acc = T(1) - x2 * acc / static_cast<T>((2 * k - 1) * (2 * k));
	}
	return acc;
}

template <std::floating_point T>
struct reduce_pi_result {
	T x_reduced;
	bool signbit;
};

template <std::floating_point T>
MATH_ATTR constexpr reduce_pi_result<T> reduce_angle_pi(T x) noexcept {
	std::int64_t quotient = static_cast<std::int64_t>(math::fma(x, std::numbers::inv_pi_v<T>, math::copysign(T(0.5), x)));
	T x_reduced = x - static_cast<T>(quotient) * std::numbers::pi_v<T>;
	bool sign = quotient & 1;
	return {x_reduced, sign};
}

export
template <std::floating_point T>
MATH_ATTR constexpr T sin(T x) noexcept {
	if constexpr(sizeof(T) > sizeof(float)){
		if !consteval{
			return std::sin(x);
		}
		auto [x_reduced, sign] = math::reduce_angle_pi(x);
		return math::conditional_negate(x_reduced, sign) * math::taylor_sin_impl(x_reduced * x_reduced);
	}
	auto [x_reduced, sign] = math::reduce_angle_pi(x);
	T x2 = x_reduced * x_reduced;

	return math::conditional_negate(x_reduced, sign) * math::poly_sin_impl(x2);
}

export
template <std::floating_point T>
MATH_ATTR constexpr T cos(T x) noexcept {
	if constexpr(sizeof(T) > sizeof(float)){
		if !consteval{
			return std::cos(x);
		}
		auto [x_reduced, sign] = math::reduce_angle_pi(x);
		return math::conditional_negate(math::taylor_cos_impl(x_reduced * x_reduced), sign);
	}
	auto [x_reduced, sign] = math::reduce_angle_pi(x);
	T x2 = x_reduced * x_reduced;

	return math::conditional_negate(math::poly_cos_impl(x2), sign);
}

export
template <std::floating_point T>
MATH_ATTR constexpr cos_sin_result<T> cos_sin(T x) noexcept {
	if constexpr(sizeof(T) > sizeof(float)){
		if !consteval{
			return {std::cos(x), std::sin(x)};
		}
		auto [x_reduced, sign] = math::reduce_angle_pi(x);
		T x2 = x_reduced * x_reduced;
		return {
			math::conditional_negate(math::taylor_cos_impl(x2), sign),
			math::conditional_negate(x_reduced, sign) * math::taylor_sin_impl(x2)
		};
	}
	auto [x_reduced, sign] = math::reduce_angle_pi(x);
	T x2 = x_reduced * x_reduced;

	T c = math::conditional_negate(math::poly_cos_impl(x2), sign);
	T s = math::conditional_negate(x_reduced, sign) * math::poly_sin_impl(x2);

	return {c, s};
}


export
template <std::floating_point T>
MATH_ATTR cos_sin_result<T> cos_sin_exact(const T radians) noexcept{
	return {std::cos(radians), std::sin(radians)};
}

export
template <std::floating_point T>
MATH_ATTR constexpr T sin(const T radians, const T scl, const T mag) noexcept{
	return math::sin(radians / scl) * mag;
}


export
template <std::floating_point T>
MATH_ATTR constexpr T sin_deg(const T degrees) noexcept{
	return math::sin(degrees * deg_to_rad_v<T>);
}

export
template <std::floating_point T>
MATH_ATTR constexpr T cos_deg(const T degrees) noexcept{
	return math::cos(degrees * deg_to_rad_v<T>);
}

export
template <std::floating_point T>
MATH_ATTR constexpr cos_sin_result<T> cos_sin_deg(const T degree) noexcept{
	return math::cos_sin(degree * deg_to_rad_v<T>);
}

/**
 * @return [0, max] within cycle
 */
export
template <std::floating_point T>
MATH_ATTR constexpr T absin(const T inRad, const T cycle, const T max) noexcept{
	return (math::sin(inRad, cycle / pi_2_v<T>, max) + max) / static_cast<T>(2);
}

export
template <std::floating_point T>
MATH_ATTR constexpr T sin_range(const T inRad, const T cycle, const T min, const T max) noexcept{
	const auto sine = math::absin(inRad, cycle, max - min);
	return min + sine;
}

export
template <std::floating_point T>
MATH_ATTR constexpr T tan(const T radians) noexcept{
	if constexpr(sizeof(T) > sizeof(float)){
		if !consteval{
			return std::tan(radians);
		}
	}
	const auto cs = math::cos_sin(radians);
	return cs.sin / cs.cos;
}

export
template <std::floating_point T>
MATH_ATTR constexpr T tan(const T radians, const T scl, const T mag) noexcept{
	return math::tan(radians / scl) * mag;
}

export
template <std::floating_point T>
MATH_ATTR constexpr T cos(const T radians, const T scl, const T mag) noexcept{
	return math::cos(radians / scl) * mag;
}


/**
 * Returns true if the value is zero.
 * @param value N/A
 * @param tolerance represent an upper bound below which the value is considered zero.
 */

export
template <typename T>
MATH_ATTR constexpr bool zero(const T value, const T tolerance = std::numeric_limits<T>::epsilon()) noexcept{
	return abs(value) <= tolerance;
}


/**
 * Returns true if a is nearly equal to b. The function uses the default floating error tolerance.
 * @param a the first value.
 * @param b the second value.
 */
export
template <typename T, arithmetic V = T>
MATH_ATTR constexpr bool equal(const T& a, const T& b, const V& margin = std::numeric_limits<V>::epsilon()) noexcept{
	return math::zero(distance(a, b), margin);
}


namespace angles{
/** Wraps the given angle to the range [-pi, pi]
 * @param a the angle in radians
 * @return the given angle wrapped to the range [-pi, pi] */
export
template <std::floating_point T>
MATH_ATTR constexpr T uniform_rad(T rad) noexcept{
	if consteval{
		//TODO need optimize
		while(rad >= std::numbers::pi_v<T>){
			rad -= pi_2_v<T>;
		}
		while(rad < -std::numbers::pi_v<T>){
			rad += pi_2_v<T>;
		}
		return rad;
	} else{
		constexpr T pi = std::numbers::pi_v<T>;
		constexpr T two_pi = pi_2_v<T>;
		if(rad >= -pi && rad <= pi){
			return rad;
		}
		if(rad > pi && rad < pi + two_pi){
			return rad - two_pi;
		}
		if(rad < -pi && rad > -(pi + two_pi)){
			return rad + two_pi;
		}
		return std::remainder(rad, two_pi);
	}
}

export
template <std::floating_point T>
MATH_ATTR constexpr T angle_distance(const T from, const T to) noexcept{
	return angles::uniform_rad<T>(to - from);
}

export
template <std::floating_point T>
MATH_ATTR constexpr T angle_distance_abs(const T from, const T to) noexcept{
	return abs(angles::uniform_rad<T>(to - from));
}
}

/** Wraps the given angle in radians to the half-open interval (-pi, pi]. */
export
template <std::floating_point T>
MATH_ATTR constexpr T wrap_angle_rad(T angle) noexcept{
	angle = angles::uniform_rad<T>(angle);
	if(angle <= -std::numbers::pi_v<T>){
		angle += pi_2_v<T>;
	}
	return angle;
}

/** Returns true if target_angle lies within +/-half_arc of facing_angle (in radians). */
export
template <std::floating_point T>
MATH_ATTR constexpr bool within_sector_arc(const T target_angle, const T facing_angle, const T half_arc) noexcept{
	return angles::angle_distance_abs<T>(facing_angle, target_angle) <= half_arc;
}


export
template <typename T>
	requires (std::is_arithmetic_v<T>)
MATH_ATTR constexpr T snap_to(T value, T step, T base_offset = {}) noexcept{
	if(step == T(0)){
		return value;
	}

	if constexpr(std::integral<T>){
		T halfStep = step / 2;
		T remainder = value % step;

		if(remainder <= halfStep){
			return value - remainder + base_offset;
		} else{
			return value + (step - remainder) + base_offset;
		}
	} else{
		return std::round(value / step) * step + base_offset;
	}
}

export
template <std::floating_point T1, std::floating_point T2>
[[deprecated]] MATH_ATTR auto angle_exact_positive(const T1 x, const T2 y) noexcept{
	using Ty = std::common_type_t<T1, T2>;
	auto result = std::atan2(static_cast<Ty>(y), static_cast<Ty>(x)) * rad_to_deg_v<Ty>;
	if(result < 0) result += static_cast<Ty>(circle_deg_full);
	return result;
}

/** A variant on atan that does not tolerate infinite inputs for speed reasons, and because infinite inputs
 * should never occur where this is used (only in {@link atan2(float, float)@endlink}).
 * @param i any finite float
 * @return an output from the inverse tangent function, from pi/-2.0 to pi/2.0 inclusive
 * */
export MATH_ATTR constexpr double atn(const double i) noexcept{
	// We use double precision internally, because some constants need double precision.
	const double n = abs(i);
	// c uses the "equally-good" formulation that permits n to be from 0 to almost infinity.
	const double c = (n - 1.0) / (n + 1.0);
	// The approximation needs 6 odd powers of c.
	const double c2 = c * c, c3 = c * c2, c5 = c3 * c2, c7 = c5 * c2, c9 = c7 * c2, c11 = c9 * c2;
	return
		copysign(std::numbers::pi * 0.25
		         + (0.99997726 * c - 0.33262347 * c3 + 0.19354346 * c5 - 0.11643287 * c7 + 0.05265332 * c9 -
			         0.0117212 * c11), i);
}



/** Close approximation of the frequently-used trigonometric method atan2, with higher precision than libGDX's atan2
 * approximation. Average error is 1.057E-6 radians; maximum error is 1.922E-6. Takes y and x (in that unusual order) as
 * floats, and returns the angle from the origin to that point in radians. It is about 4 times faster than
 * {@link atan2(double, double)@endlink} (roughly 15 ns instead of roughly 60 ns for Math, on Java 8 HotSpot). <br>
 * Credit for this goes to the 1955 research study "Approximations for Digital Computers," by RAND Corporation. This is sheet
 * 11's algorithm, which is the fourth-fastest and fourth-least precise. The algorithms on sheets 8-10 are faster, but only by
 * a very small degree, and are considerably less precise. That study provides an atan method, and that cleanly
 * translates to atan2().
 * @param y y-component of the point to find the angle towards; note the parameter order is unusual by convention
 * @param x x-component of the point to find the angle towards; note the parameter order is unusual by convention
 * @return the angle to the given point, in radians as a float; ranges from [-pi to pi] */
export
template <std::floating_point T>
MATH_ATTR constexpr T atan2(const T y, T x) noexcept{
	if constexpr(sizeof(T) > sizeof(float)){
		if !consteval{
			return std::atan2(y, x);
		}
	}

	T n = y / x;

	if(math::isnan(n)) [[unlikely]] {
		n = y == x ? T{1} : T{-1}; // if both y and x are infinite, n would be NaN
	} else if(math::isinf(n)) [[unlikely]] {
		x = T{0}; // if n is infinite, y is infinitely larger than x.
	}


	if(x > T{0}){
		return static_cast<T>(math::atn(n));
	}
	if(x < T{0}){
		return y >= T{0}
			       ? static_cast<T>(math::atn(n)) + std::numbers::pi_v<T>
			       : static_cast<T>(math::atn(n)) - std::numbers::pi_v<T>;
	}
	if(y > T{0}){
		return x + pi_half_v<T>;
	}
	if(y < T{0}){
		return x - pi_half_v<T>;
	}

	return x + y; // returns 0 for 0,0 or NaN if either y or x is NaN
}

export
template <small_object T>
MATH_ATTR constexpr std::ranges::min_max_result<T> minmax(const T a, const T b) noexcept{
	if(b < a){
		return {b, a};
	}

	return {a, b};
}

export
template <std::floating_point T = float, typename IdxT>
[[nodiscard]] MATH_ATTR constexpr T idx_to_factor(IdxT idx, IdxT total) noexcept{
	assert(idx <= total);
	return static_cast<T>(idx) / static_cast<T>(total);
}

export
template <std::floating_point T = float, typename IdxT>
[[nodiscard]] MATH_ATTR constexpr T idx_to_factor(IdxT idx, IdxT total, IdxT min) noexcept{
	assert(idx <= total);
	if(idx <= min || total <= min)return T{};
	return static_cast<T>(idx - min) / static_cast<T>(total - min);
}

export
template <small_object T>
	requires requires(T t){
		{ t < t } -> std::convertible_to<bool>;
	}
MATH_ATTR constexpr T max(const T v1, const T v2) noexcept(noexcept(v2 < v1)){
	// if constexpr(std::floating_point<T>){
	// 	if !consteval{
	// 		return std::fmax(v1, v2);
	// 	}
	// }

	return v2 < v1 ? v1 : v2;
}

export
template <small_object T>
	requires requires(T t){
		{ t < t } -> std::convertible_to<bool>;
	}
MATH_ATTR constexpr T min(const T v1, const T v2) noexcept(noexcept(v1 < v2)){
	if constexpr(std::floating_point<T>){
		if !consteval{
			return std::fmin(v1, v2);
		}
	}

	return v1 < v2 ? v1 : v2;
}

// ---------------------------------------------------------
// 获取多个数字最大值的变参版本 (要求至少 3 个参数)
// ---------------------------------------------------------
export
template <small_object T, typename... Rest>
	requires requires(T t){
	{ t < t } -> std::convertible_to<bool>;
	} && (std::same_as<T, Rest> && ...)
MATH_ATTR constexpr T max(const T v1, const T v2, const T v3, const Rest... rest) noexcept(noexcept(v2 < v1)){
	// 递归调用：先求前两个的最大值，然后与剩余的参数一起继续求最大值
	return max(max(v1, v2), v3, rest...);
}

// ---------------------------------------------------------
// 获取多个数字最小值的变参版本 (要求至少 3 个参数)
// ---------------------------------------------------------
export
template <small_object T, typename... Rest>
	requires requires(T t){
	{ t < t } -> std::convertible_to<bool>;
	} && (std::same_as<T, Rest> && ...)
MATH_ATTR constexpr T min(const T v1, const T v2, const T v3, const Rest... rest) noexcept(noexcept(v1 < v2)){
	// 递归调用：先求前两个的最小值，然后与剩余的参数一起继续求最小值
	return min(min(v1, v2), v3, rest...);
}

export
template <small_object T, typename... Args>
	requires (small_object<Args> && ...)
MATH_ATTR constexpr std::ranges::min_max_result<T> minmax(T first, T second, Args... args) noexcept{
	const auto [min1, max1] = math::minmax(first, second);

	if constexpr(sizeof ...(Args) == 1){
		return {math::min(min1, args...), math::max(max1, args...)};
	} else{
		const auto [min2, max2] = math::minmax(args...);
		return {math::min(min1, min2), math::max(max1, max2)};
	}
}

export
template <std::integral T>
	requires (sizeof(T) <= 4)
[[deprecated]] MATH_ATTR constexpr int digits(const T n_positive) noexcept{
	return n_positive < 100000
		       ? n_positive < 100
			         ? n_positive < 10
				           ? 1
				           : 2
			         : n_positive < 1000
			         ? 3
			         : n_positive < 10000
			         ? 4
			         : 5
		       : n_positive < 10000000
		       ? n_positive < 1000000
			         ? 6
			         : 7
		       : n_positive < 100000000
		       ? 8
		       : n_positive < 1000000000
		       ? 9
		       : 10;
}

export
template <mo_yanxi::arithmetic T>
[[deprecated]] MATH_ATTR int digits(const T n_positive) noexcept{
	return n_positive == 0 ? 1 : static_cast<int>(std::log10(n_positive) + 1);
}

export
template <std::floating_point T>
MATH_ATTR constexpr T fdim(T to_sub, T sub) noexcept{
	if consteval{
		return math::max<T>(to_sub - sub, 0);
	}else{
		return std::fdim(to_sub, sub);
	}
}

export
template <std::floating_point T>
constexpr T sqrt(const T x) noexcept{
	if consteval{
		if(x < T(0)) return std::numeric_limits<T>::quiet_NaN();
		if(x == T(0)) return T(0);
		if(x == T(1)) return T(1);
		if(x >= std::numeric_limits<T>::infinity()) return x;

		T curr;
		if constexpr(std::same_as<T, float>){
			auto i = std::bit_cast<std::int32_t>(x);
			i = 0x5F375A86u - (i >> 1);
			curr = std::bit_cast<T>(i);
		} else if constexpr(std::same_as<T, double>){
			auto i = std::bit_cast<std::int64_t>(x);
			i = 0x5FE6EB50C7B537A9u - (i >> 1);
			curr = std::bit_cast<T>(i);
		} else{
			curr = x / T(2);
		}

		T prev{};

		while(prev != curr){
			prev = curr;
			curr = (curr + x / curr) / T(2);
		}

		return curr;
	} else{
		return std::sqrt(x);
	}
}

export
template <typename T1, typename T2>
MATH_ATTR constexpr T2 map(
	const T1 value,
	const T1 from, const T1 to,
	const T2 mappedFrom, const T2 mappedTo
) noexcept/*nvm*/{
	const auto rng = (to - from);
	if(math::zero(rng)) return mappedFrom;
	const auto prog = (value - from) / rng;
	if constexpr(std::floating_point<T2> && std::floating_point<decltype(prog)>){
		return math::fma(prog, mappedTo - mappedFrom, mappedFrom);
	} else{
		return prog * (mappedTo - mappedFrom) + mappedFrom;
	}
}

/** Map value from [0, 1].*/
MATH_ATTR constexpr float map(const float value, const float from, const float to) noexcept{
	return map(value, 0.f, 1.f, from, to);
}

/**Returns -1 if f<0, 1 otherwise.*/
MATH_ATTR constexpr bool diff_sign(const arithmetic auto a, const arithmetic auto b) noexcept{
	return a * b < 0;
}

export
template <arithmetic T>
MATH_ATTR constexpr T sign(const T f) noexcept{
	if constexpr(std::floating_point<T>){
		if(f == static_cast<T>(0.0)) [[unlikely]] {
			return static_cast<T>(0.0);
		}

		return f < static_cast<T>(0.0) ? static_cast<T>(-1.0) : static_cast<T>(1.0);
	} else if constexpr(std::unsigned_integral<T>){
		return f == 0 ? 0 : 1;
	} else{
		return f == 0 ? 0 : f < 0 ? -1 : 1;
	}
}


export
template <unsigned Exponent, typename T>
MATH_ATTR constexpr T pow_integral(const T val) noexcept{
	if constexpr(Exponent == 0){
		return 1;
	} else if constexpr(Exponent == 1){
		return val;
	} else if constexpr(Exponent % 2 == 0){
		const T v = math::pow_integral<Exponent / 2, T>(val);
		return v * v;
	} else{
		const T v = math::pow_integral<(Exponent - 1) / 2, T>(val);
		return val * v * v;
	}
}

export
template <typename T, std::unsigned_integral E>
MATH_ATTR constexpr T pow_integral(T val, const E exp) noexcept{
	const auto count = sizeof(E) * 8 - std::countl_zero(exp);

	T rst{1};

	for(auto i = count; i; --i){
		rst *= rst;
		if(exp >> (i - 1) & static_cast<E>(1u)){
			rst *= val;
		}
	}

	return rst;
}

export
template <typename T, std::signed_integral E>
MATH_ATTR constexpr T pow_integral(T val, const E exp) noexcept{
	assert(exp > 0);
	return math::pow_integral(val, static_cast<std::make_unsigned_t<E>>(exp));
}

export
template <typename T, std::unsigned_integral E>
MATH_ATTR constexpr T div_integral(const T val, const T div, const E times) noexcept{
	T rst = val;
	for(E i = 0; i < times; ++i){
		rst /= div;
	}
	return rst;
}

export
template <std::integral T>
MATH_ATTR constexpr T div_ceil(const T val, const T div) noexcept{
	return (val + div - 1) / div;
}

/** Returns the next power of two. Returns the specified value if the value is already a power of two. */
export MATH_ATTR constexpr int next_bit_ceil(std::unsigned_integral auto value) noexcept{
	return std::bit_ceil(value) + 1;
}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T clamp(const T v, const T min = static_cast<T>(0), const T max = static_cast<T>(1)) noexcept{
	MATH_ASSERT(min <= max);
	return v < min ? min : v > max ? max : v;
}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T clamp_sorted(const T v, const T min, const T max) noexcept{
	const auto [l, r] = math::minmax(min, max);
	if(v > r) return max;
	if(v < l) return min;

	return v;
}


export
template <mo_yanxi::arithmetic T>
[[nodiscard]] MATH_ATTR constexpr T clamp_range(const T v, const T absMax) noexcept{
	MATH_ASSERT(absMax >= 0);

	if(math::abs(v) > absMax){
		return math::copysign(absMax, v);
	}

	return v;
}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T max_abs(const T v1, const T v2) noexcept{
	if constexpr(mo_yanxi::non_negative<T>){
		return math::max(v1, v2);
	} else{
		return math::abs(v1) > math::abs(v2) ? v1 : v2;
	}
}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T min_abs(const T v1, const T v2) noexcept{
	if constexpr(mo_yanxi::non_negative<T>){
		return math::min(v1, v2);
	} else{
		return math::abs(v1) < math::abs(v2) ? v1 : v2;
	}
}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T clamp_positive(const T val) noexcept{
	return math::max<T>(val, 0);
}


/** Approaches a value at linear speed. */
export MATH_ATTR constexpr auto approach(const auto from, const auto to, const auto speed) noexcept{
	return from + math::clamp<decltype(from)>(to - from, -speed, speed);
}

/** Approaches a value at linear speed. */
export FORCE_INLINE constexpr void approach_inplace(auto& from, const auto to, const auto speed) noexcept{
	from += math::clamp<std::remove_cvref_t<decltype(from)>>(to - from, -speed, speed);
}

/** Approaches a value at linear speed. */
export FORCE_INLINE constexpr auto approach_inplace_get_delta(auto& from, const auto to, const auto speed) noexcept{
	auto delta = math::clamp<std::remove_cvref_t<decltype(from)>>(to - from, -speed, speed);
	from += delta;
	return delta;
}

export
template <typename T>
struct approach_result{
	T rst;
	bool reached;

	CONST_FN FORCE_INLINE constexpr explicit operator bool() const noexcept{
		return reached;
	}

	CONST_FN FORCE_INLINE constexpr explicit(false) operator const T&() const noexcept{
		return rst;
	}
};

export
template <typename T>
MATH_ATTR constexpr approach_result<T> forward_approach_then(const T current, const T destination,
                                                             const T delta) noexcept{
	MATH_ASSERT(current <= destination);
	const auto rst = current + delta;
	if(rst >= destination){
		return {destination, true};
	} else{
		return {rst, false};
	}
}

export
template <typename T>
MATH_ATTR constexpr float forward_approach(const T current, const T destination, const float delta) noexcept{
	MATH_ASSERT(current <= destination);

	const auto rst = current + delta;
	if(rst >= destination){
		return destination;
	} else{
		return rst;
	}
}

namespace cpo_lerp{
template <typename T, typename Prog>
void lerp(const T&, const T&, Prog) noexcept = delete;

struct impl{
	template <arithmetic T, arithmetic Prog>
	[[nodiscard]] FORCE_INLINE static constexpr T operator()(const T fromValue, const T toValue,
	                                                         const Prog progress) noexcept{
		if constexpr(std::floating_point<T> && std::floating_point<Prog>){
			if !consteval{
				return math::fma((toValue - fromValue), progress, fromValue);
			}
		}

		return fromValue * (1 - progress) + toValue * progress;
	}

	template <typename T, typename Prog>
		requires (!arithmetic<T> && requires(const T& v, const Prog& prog){
			{ lerp(v, v, prog) } noexcept -> std::same_as<T>;
		})
	[[nodiscard]] FORCE_INLINE static constexpr T operator()(const T& fromValue, const T& toValue,
	                                                         const Prog& progress) noexcept{
		return lerp(fromValue, toValue, progress);
	}

	template <typename T, typename Prog>
		requires (!arithmetic<T> && !requires(const T& v, const Prog& prog){
			{ lerp(v, v, prog) } noexcept -> std::same_as<T>;
		})
	[[nodiscard]] FORCE_INLINE static constexpr T operator()(const T& fromValue, const T& toValue,
	                                                         const Prog& progress) noexcept{
		return fromValue + (toValue - fromValue) * progress;
	}
};
}

inline namespace cpo{
export constexpr inline cpo_lerp::impl lerp{};
}


namespace cpo_dot{
template <typename T>
void dot(const T&, const T&) noexcept = delete;

struct impl{
	template <arithmetic T>
	[[nodiscard]] FORCE_INLINE static constexpr T operator()(const T l, const T r) noexcept{
		return l * r;
	}

	template <typename T>
		requires (!arithmetic<T> && requires(const T& v){
			{ dot(v, v) } noexcept -> arithmetic;
		})
	[[nodiscard]] FORCE_INLINE static constexpr auto operator()(const T& fromValue, const T& toValue) noexcept{
		return dot(fromValue, toValue);
	}
};
}

inline namespace cpo{
export constexpr inline cpo_dot::impl dot{};
}

export
template <mo_yanxi::small_object T, typename Prog>
FORCE_INLINE constexpr void lerp_inplace(T& fromValue, const T toValue, const Prog progress) noexcept{
	if constexpr(std::floating_point<T> && std::floating_point<Prog>){
		if !consteval{
			fromValue = math::fma((toValue - fromValue), progress, fromValue);
			return;
		}
	}

	fromValue += (toValue - fromValue) * progress;
}

/**
 * TODO transition
 * Returns the largest integer less than or equal to the specified float. This method will only properly floor floats from
 * -(2^14) to (Float.MAX_VALUE - 2^14).
 */
export
template <std::integral T = int>
MATH_ATTR constexpr T floorLEqual(const float value) noexcept{
	return static_cast<T>(value + BIG_ENOUGH_FLOOR) - BIG_ENOUGH_INT;
}

export
template <arithmetic T>
MATH_ATTR constexpr T trunc(T value) noexcept{
	if constexpr(std::floating_point<T>){
		if consteval{
			if(math::isnan(value)) return value;
			constexpr T max_safe_int = static_cast<T>(9007199254740991LL);
			if(value >= max_safe_int || value <= -max_safe_int){
				return value;
			}
			return static_cast<T>(static_cast<std::int64_t>(value));
		}
		return std::trunc(value);
	} else{
		return value;
	}
}

export
template <arithmetic T>
MATH_ATTR constexpr T trunc(T value, T step) noexcept{
	if(step == 0) [[unlikely]] return value;

	if constexpr(std::floating_point<T>){
		return math::trunc(value / step) * step;
	} else{
		return (value / step) * step;
	}
}

export
template <std::floating_point T>
MATH_ATTR constexpr T frac(T value) noexcept{
	if consteval{
		return value - static_cast<long long>(value);
	} else{
		return value - std::trunc(value);
	}
}


/**
 * Returns the smallest integer greater than or equal to the specified float. This method will only properly ceil floats from
 * -(2^14) to (Float.MAX_VALUE - 2^14).
 */
export
template <typename T = int, std::floating_point Fp>
MATH_ATTR constexpr T ceil(const Fp value) noexcept{
	if consteval{
		if constexpr(std::floating_point<T>){
			if(math::isnan(value)) return static_cast<T>(value);
		}
		constexpr Fp max_safe_int = static_cast<Fp>(9007199254740991LL);
		if(value >= max_safe_int || value <= -max_safe_int){
			return static_cast<T>(value);
		}
		const Fp truncated = static_cast<Fp>(static_cast<std::int64_t>(value));
		return static_cast<T>(truncated < value ? truncated + Fp{1} : truncated);
	} else{
		return static_cast<T>(std::ceil(value));
	}
}

export
template <std::integral T, typename T0>
MATH_ATTR constexpr T round(const T0 value) noexcept{
	if constexpr(std::floating_point<T0>){
		if consteval{
			return static_cast<T>(value + math::copysign(static_cast<T0>(0.5), value));
		}
		if constexpr(sizeof(T) > sizeof(long)){
			return static_cast<T>(std::llround(value));
		} else{
			return static_cast<T>(std::lround(value));
		}
	} else{
		return static_cast<T>(value);
	}
}

export
template <std::floating_point T>
MATH_ATTR constexpr T round(const T value) noexcept{
	if consteval{
		if(math::isnan(value)) return value;
		constexpr T max_safe_int = static_cast<T>(9007199254740991LL);
		if(value >= max_safe_int || value <= -max_safe_int){
			return value;
		}
		return static_cast<T>(static_cast<std::int64_t>(value + math::copysign(static_cast<T>(0.5), value)));
	} else{
		return std::round(value);
	}
}

export MATH_ATTR constexpr auto floor(const std::integral auto value, const std::integral auto step) noexcept{
	return value / step * step;
}

export
template <std::integral T = int, std::floating_point Fp>
MATH_ATTR constexpr T floor(const Fp value, const T step) noexcept{
	return static_cast<T>(value / static_cast<Fp>(step)) * step;
}

export
template <std::integral T = int, std::floating_point Fp>
MATH_ATTR constexpr T floor_to_integral(const Fp value) noexcept{
	return static_cast<T>(value);
}

export
template <std::floating_point FloatType>
constexpr FloatType floor(FloatType x) {
	if consteval{
		if (math::isnan(x)) {
			return x;
		}

		constexpr FloatType max_safe_int = static_cast<FloatType>(9007199254740991LL);
		if (x >= max_safe_int || x <= -max_safe_int) {
			return x;
		}


		std::int64_t i = static_cast<std::int64_t>(x);
		FloatType truncated = static_cast<FloatType>(i);


		if (truncated == x) {
			return x;
		}

		return (x > 0) ? truncated : (truncated - 1);
	}else{
		return std::floor(x);
	}

}

export
template <mo_yanxi::arithmetic T>
MATH_ATTR constexpr T round(const T num, const T step) noexcept{
	if(step == 0){
		return num;
	}
	if constexpr(std::floating_point<T>){
		return math::round(num / step) * step;
	} else{
		return math::round<T>(
			math::round(static_cast<double>(num) / static_cast<double>(step)) * static_cast<double>(step));
	}
}

/**
 * Returns true if a is nearly equal to b.
 * @param a the first value.
 * @param b the second value.
 * @param tolerance represent an upper bound below which the two values are considered equal.
 */
export MATH_ATTR constexpr bool equal(const float a, const float b, const float tolerance) noexcept{
	return abs(a - b) <= tolerance;
}

export
template <arithmetic T>
MATH_ATTR constexpr T mod(const T x, const T n) noexcept{
	if constexpr(std::floating_point<T>){
		if consteval{
			return x - static_cast<T>(static_cast<long long>(x / n)) * n;
		}
		return std::fmod(x, n);
	} else{
		return x % n;
	}
}

export
template <std::floating_point T>
MATH_ATTR constexpr T fmod(const T x, const T n) noexcept{
	return math::mod(x, n);
}

export
template <std::ranges::random_access_range Rng, std::floating_point V>
[[nodiscard]] MATH_ATTR constexpr std::ranges::range_value_t<Rng> lerp_span(const Rng& values, const V time) noexcept{
	assert(!std::ranges::empty(values));

	if(time >= 1){
		return *std::ranges::rbegin(values);
	}

	if(time <= 0){
		return *std::ranges::begin(values);
	}

	auto cur = time * static_cast<V>(std::ranges::size(values));
	V idxv;
	auto rem = std::modf(cur, &idxv);

	auto idx = static_cast<std::ranges::range_size_t<Rng>>(idxv);

	return lerp(values[idx], values[idx + std::ranges::range_size_t<Rng>{1}], rem);
}


export
template <typename T, std::size_t size>
MATH_ATTR constexpr float lerp_span(const std::array<T, size>& values, float time) noexcept{
	if constexpr(size == 0){
		return T{};
	}

	time = clamp(time);
	const auto sizeF = static_cast<float>(size - 1ull);
	const float pos = time * sizeF;

	const auto cur = static_cast<std::size_t>(pos);
	const auto next = math::min(cur + 1ULL, size - 1ULL);
	const float mod = pos - static_cast<float>(cur);
	return math::lerp(values[cur], values[next], mod);
}

/** Hermite smoothstep clamped to [0, 1]: t*t*(3 - 2*t). */
export
template <std::floating_point T>
MATH_ATTR constexpr T smoothstep(const T x) noexcept{
	const T t = math::clamp<T>(x, T{0}, T{1});
	return t * t * (T{3} - T{2} * t);
}

/** GLSL-style Hermite smoothstep supporting both ascending and descending edges. */
export
template <std::floating_point T>
MATH_ATTR constexpr T smoothstep(const T edge0, const T edge1, const T x) noexcept{
	const T span = edge1 - edge0;
	if(span == T{0}) [[unlikely]] {
		return x >= edge1 ? T{1} : T{0};
	}
	return math::smoothstep<T>((x - edge0) / span);
}

export
/** @return the input 0-1 value scaled to 0-1-0. */
template <std::floating_point T>
MATH_ATTR constexpr T slope(const T fin) noexcept{
	return T{1} - abs(fin - static_cast<T>(0.5)) * T{2};
}

/**Converts a 0-1 value to 0-1 when it is in [offset, 1].*/
export
template <std::floating_point Fp>
MATH_ATTR constexpr Fp curve(const Fp f, const Fp offset) noexcept{
	if(f < offset){
		return 0.0f;
	}
	return (f - offset) / (static_cast<Fp>(1.0f) - offset);
}

/**Converts a 0-1 value to 0-1 when it is in [offset, to].*/
export
template <std::floating_point Fp>
MATH_ATTR constexpr Fp curve(const Fp f, const Fp from, const Fp to) noexcept{
	MATH_ASSERT(from < to);

	if(f <= from){
		return 0.0f;
	}
	if(f >= to){
		return 1.0f;
	}
	return (f - from) / (to - from);
}

/** Transforms a 0-1 value to a value with a 0.5 plateau in the middle. When margin = 0.5, this method doesn't do anything. */
export
template <std::floating_point T>
MATH_ATTR constexpr T curve_margin(const T f, const T marginLeft, const T marginRight) noexcept{
	if(f < marginLeft) return f / marginLeft * static_cast<T>(0.5);
	if(f > T{1} - marginRight) return (f - T{1} + marginRight) / marginRight * static_cast<T>(0.5) + static_cast<T>(0.5);
	return static_cast<T>(0.5);
}


/** Transforms a 0-1 value to a value with a 0.5 plateau in the middle. When margin = 0.5, this method doesn't do anything. */
export
template <std::floating_point T>
MATH_ATTR constexpr T curve_margin(const T f, const T margin) noexcept{
	return math::curve_margin(f, margin, margin);
}

export
template <typename T>
MATH_ATTR constexpr T dst(const T x1, const T y1) noexcept{
	if constexpr(std::floating_point<T>){
		return math::sqrt(x1 * x1 + y1 * y1);
	} else{
		const auto fx = static_cast<double>(x1);
		const auto fy = static_cast<double>(y1);
		return static_cast<T>(math::sqrt(fx * fx + fy * fy));
	}
}

export
template <typename T>
MATH_ATTR constexpr T dst2(const T x1, const T y1) noexcept{
	return x1 * x1 + y1 * y1;
}

export
template <typename T>
MATH_ATTR constexpr T dst(const T x1, const T y1, const T x2, const T y2) noexcept{
	return math::dst(math::dst_safe(x2, x1), math::dst_safe(y2, y1));
}

export
template <typename T>
MATH_ATTR constexpr T dst2(const T x1, const T y1, const T x2, const T y2) noexcept{
	const auto xd = math::dst_safe(x1, x2);
	const auto yd = math::dst_safe(y1, y2);
	return xd * xd + yd * yd;
}


/** Manhattan distance. */
export
template <typename T>
MATH_ATTR constexpr T dst_mht(const T x1, const T y1, const T x2, const T y2) noexcept{
	return math::dst_abs(x1, x2) + math::dst_abs(y1, y2);
}


/** @return whether dst(x1, y1, x2, y2) < dst */
export
template <typename T>
MATH_ATTR constexpr bool within(const T x1, const T y1, const T x2, const T y2, const T dst) noexcept{
	return math::dst2(x1, y1, x2, y2) < dst * dst;
}

/** @return whether dst(x, y, 0, 0) < dst */
export
template <typename T>
MATH_ATTR constexpr bool within(const T x1, const T y1, const T dst) noexcept{
	return (x1 * x1 + y1 * y1) < dst * dst;
}


export
template <typename T>
struct section{
	T from;
	T to;

	MATH_ATTR constexpr T mid() const noexcept{
		return (from + to) / T(2);
	}

	MATH_ATTR constexpr T abs_max() const noexcept{
		return math::max(math::abs(from), math::abs(to));
	}

	MATH_ATTR constexpr T delta() const noexcept{
		return to - from;
	}

	MATH_ATTR constexpr bool within_closed(const T& value) const noexcept requires std::totally_ordered<T>{
		return value >= from && value <= to;
	}

	MATH_ATTR constexpr bool within_open(const T& value) const noexcept requires std::totally_ordered<T>{
		return value > from && value < to;
	}

	MATH_ATTR constexpr bool within_lo_rc(const T& value) const noexcept requires std::totally_ordered<T>{
		return value > from && value <= to;
	}

	MATH_ATTR constexpr bool within_lc_ro(const T& value) const noexcept requires std::totally_ordered<T>{
		return value >= from && value < to;
	}

	MATH_ATTR constexpr section get_ordered() const noexcept{
		const auto [min, max] = std::minmax(from, to);
		return {min, max};
	}

	MATH_ATTR constexpr section& expand(const T& value) noexcept{
		from -= value;
		to += value;
		return *this;
	}

	template <typename D>
	explicit(!std::convertible_to<T, D>) operator section<D>() const noexcept requires(std::constructible_from<D, const T&>){
		return section<D>{D(from), D(to)};
	}

	MATH_ATTR constexpr T normalize(const T value) const noexcept requires (std::floating_point<T>){
		return math::curve<T>(value, from, to);
	}

	template <std::floating_point Tgt = float>
	MATH_ATTR constexpr Tgt normalize(const T value) const noexcept requires (!std::floating_point<T>){
		return math::curve<Tgt>(static_cast<Tgt>(value), static_cast<Tgt>(from), static_cast<Tgt>(to));
	}

	MATH_ATTR constexpr T length() const noexcept{
		return math::dst_safe(from, to);
	}

	MATH_ATTR constexpr T clamp(const T val) const noexcept{
		return math::clamp(val, from, to);
	}

	MATH_ATTR constexpr T operator[](std::floating_point auto fp) const noexcept{
		return math::lerp(from, to, fp);
	}

	FORCE_INLINE constexpr section& operator*=(const T val) noexcept{
		from *= val;
		to *= val;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator*(section section, const T val) noexcept{
		section *= val;
		return section;
	}

	FORCE_INLINE constexpr friend section operator*(const T val, section section) noexcept{
		section *= val;
		return section;
	}

	FORCE_INLINE constexpr section& operator/=(const T val) noexcept{
		from /= val;
		to /= val;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator/(section section, const T val) noexcept{
		section /= val;
		return section;
	}

	FORCE_INLINE constexpr section& operator+=(const section& other) noexcept {
		from += other.from;
		to += other.to;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator+(section lhs, const section& rhs) noexcept {
		lhs += rhs;
		return lhs;
	}

	FORCE_INLINE constexpr section& operator-=(const section& other) noexcept {
		from -= other.from;
		to -= other.to;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator-(section lhs, const section& rhs) noexcept {
		lhs -= rhs;
		return lhs;
	}

	// ==========================================
	// Scalar Addition (Translation/Shift)
	// ==========================================

	FORCE_INLINE constexpr section& operator+=(const T val) noexcept {
		from += val;
		to += val;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator+(section sec, const T val) noexcept {
		sec += val;
		return sec;
	}

	FORCE_INLINE constexpr friend section operator+(const T val, section sec) noexcept {
		sec += val;
		return sec;
	}

	// ==========================================
	// Scalar Subtraction (Translation/Shift)
	// ==========================================

	FORCE_INLINE constexpr section& operator-=(const T val) noexcept {
		from -= val;
		to -= val;
		return *this;
	}

	FORCE_INLINE constexpr friend section operator-(section sec, const T val) noexcept {
		sec -= val;
		return sec;
	}

	// 实现 T - section (例如: 1.0 - section)，结果为 {val - from, val - to}
	FORCE_INLINE constexpr friend section operator-(const T val, const section& sec) noexcept {
		return {val - sec.from, val - sec.to};
	}

	template <typename S, typename Fn, typename ...Args>
		requires (std::invocable<const Fn, copy_qualifier_t<S&&, T>, Args...>)
	FORCE_INLINE decltype(auto) constexpr invoke(this S&& self, const Fn fn, const Args& ...args) noexcept(noexcept(std::invoke(fn, std::forward_like<S>(self.from), args...))){
		if constexpr (std::is_void_v<std::invoke_result_t<const Fn, copy_qualifier_t<S&&, T>, const Args&...>>){
			std::invoke(fn, std::forward_like<S>(self.from), args...);
			std::invoke(fn, std::forward_like<S>(self.to), args...);
			return ;
		}else{
			return section{std::invoke(fn, std::forward_like<S>(self.from), args...), std::invoke(fn, std::forward_like<S>(self.to), args...)};
		}
	}

	constexpr bool operator==(const section&) const noexcept = default;
};

export
using range = section<float>;

export
template <std::floating_point T>
constexpr inline section<T> full_circle_rad{-std::numbers::pi_v<T>, std::numbers::pi_v<T>};

export
template <std::floating_point T>
constexpr inline section<T> full_circle_deg{-180, 180};

export
template <typename T>
struct based_section{
	T base;
	T extent;

	MATH_ATTR constexpr T length() const noexcept{
		return math::abs(extent);
	}

	MATH_ATTR constexpr T dst() const noexcept{
		return base + extent;
	}

	MATH_ATTR constexpr T operator[](std::floating_point auto fp) const noexcept{
		return math::fma(fp, extent, base);
	}

	operator section<T>(){
		return section<T>{base, base + extent};
	}
};

export
template <std::floating_point T>
[[deprecated]] MATH_ATTR constexpr T snap(T value, T step){
	MATH_ASSERT(step > 0);
	return std::round(value / step) * step;
}


export
long double operator""_deg_to_rad(const long double val){
	return val * deg_to_rad_v<long double>;
}

export
long double operator""_rad_to_deg(const long double val){
	return val * rad_to_deg_v<long double>;
}


export
template <typename T>
[[nodiscard]] MATH_ATTR constexpr T get_normalized(const T& val) noexcept{
	if constexpr(arithmetic<T>){
		return T{val == 0 ? 0 : math::copysign(1, val)};
	} else{
		const auto abs = math::abs(val);
		if(math::zero(abs)) return T{};

		return val * (1 / abs);
	}
}

export
template <typename T, arithmetic V>
[[nodiscard]] MATH_ATTR constexpr T get_normalized(const T& val, const V scl) noexcept{
	if constexpr(arithmetic<T>){
		return T{val == 0 ? 0 : math::copysign(scl, val)};
	} else{
		const auto abs = math::abs(val);
		if(math::zero(abs)) return T{};

		return val * (scl / abs);
	}
}


export
template <typename T>
[[nodiscard]] MATH_ATTR constexpr T get_normalized_nonzero(const T& val) noexcept{
	if constexpr(arithmetic<T>){
		return math::copysign<T>(1, val);
	} else{
		const auto abs = math::abs(val);
		return val * (1 / abs);
	}
}

export
template <typename T, arithmetic V>
[[nodiscard]] MATH_ATTR constexpr T get_normalized_nonzero(const T& val, const V scl) noexcept{
	if constexpr(arithmetic<T>){
		return math::copysign<T>(scl, val);
	} else{
		const auto abs = math::abs(val);
		return val * (scl / abs);
	}
}

export
template <std::unsigned_integral T>
constexpr T align_up(T size, std::type_identity_t<T> alignment) noexcept {
	assert(std::has_single_bit(alignment));
	return (size + alignment - 1) & ~(alignment - 1);
}

}
