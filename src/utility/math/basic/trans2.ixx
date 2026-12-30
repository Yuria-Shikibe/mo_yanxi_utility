module;

#include "mo_yanxi/adapted_attributes.hpp"

export module mo_yanxi.math.trans2;

export import mo_yanxi.math.vector2;
export import mo_yanxi.math;
export import mo_yanxi.math.angle;

import mo_yanxi.concepts;
import std;

namespace mo_yanxi::math{
	template <typename AngTy, typename ValTy>
	concept transform_angle = std::floating_point<ValTy> && (
		std::floating_point<AngTy> ||
		(std::convertible_to<AngTy, ValTy> && requires(AngTy a, ValTy v){
			{ -a } noexcept -> std::convertible_to<AngTy>;
			{ a += a } noexcept;
			{ a -= a } noexcept;
			{ a *= v } noexcept;
		})
	);

	export
	template <std::floating_point T>
	[[nodiscard]] FORCE_INLINE constexpr vector2<T> rotate_vec(
		vector2<T> v,
		const cos_sin_result<T> cs
	) noexcept{
		return v.rotate(cs.cos, cs.sin);
	}

	export
	template <std::floating_point T>
	[[nodiscard]] FORCE_INLINE constexpr vector2<T> rotate_vec(
		vector2<T> v,
		const T angle_rad
	) noexcept{
		return v.rotate_rad(angle_rad);
	}

	export
	template <std::floating_point T>
	[[nodiscard]] FORCE_INLINE constexpr vector2<T> rotated_aabb_half_extent(
		const vector2<T> half_extent,
		const cos_sin_result<T> cs
	) noexcept{
		const T c = math::abs(cs.cos);
		const T s = math::abs(cs.sin);
		return {c * half_extent.x + s * half_extent.y, s * half_extent.x + c * half_extent.y};
	}

	export
	template <std::floating_point T>
	[[nodiscard]] FORCE_INLINE constexpr vector2<T> rotated_aabb_half_extent(
		const vector2<T> half_extent,
		const T angle_rad
	) noexcept{
		return math::rotated_aabb_half_extent(half_extent, math::cos_sin(angle_rad));
	}

	export
	template <std::floating_point ValTy, typename AngTy = ValTy>
		requires transform_angle<AngTy, ValTy>
	struct transform2;

	export
	template <std::floating_point ValTy, typename AngTy = ValTy>
		requires transform_angle<AngTy, ValTy>
	struct transform2z;

	template <typename T>
	concept has_z_offset = requires(const std::remove_cvref_t<T>& t){
		t.z_offset;
	};

	template <typename T, typename ValTy>
	concept transform2_of = requires{
		typename std::remove_cvref_t<T>::value_type;
		typename std::remove_cvref_t<T>::angle_t;
		requires std::same_as<typename std::remove_cvref_t<T>::value_type, ValTy>;
		requires std::derived_from<
			std::remove_cvref_t<T>,
			transform2<ValTy, typename std::remove_cvref_t<T>::angle_t>
		>;
	};

	export
	template <std::floating_point ValTy, typename AngTy>
		requires transform_angle<AngTy, ValTy>
	struct transform2{
		using value_type = ValTy;
		using angle_t = AngTy;
		using vec_t = vector2<ValTy>;
		using const_pass_t = mo_yanxi::conditional_pass_type<const transform2, sizeof(vec_t) + sizeof(angle_t)>;

		vec_t vec;
		angle_t rot;

		[[nodiscard]] FORCE_INLINE static constexpr transform2 from_angle(const angle_t angle) noexcept{
			return {{}, angle};
		}

		[[nodiscard]] FORCE_INLINE static constexpr transform2 from_translation(const vec_t translation) noexcept{
			return {translation, {}};
		}

		[[nodiscard]] FORCE_INLINE static constexpr transform2 from_pivot(
			const vec_t world_pivot,
			const vec_t local_pivot,
			const angle_t angle
		) noexcept{
			return {world_pivot - math::rotate_vec(local_pivot, static_cast<value_type>(angle)), angle};
		}

		FORCE_INLINE constexpr void set_zero(this auto& self) noexcept{
			self.vec = {};
			self.rot = {};
			if constexpr(has_z_offset<decltype(self)>){
				self.z_offset = {};
			}
		}

		[[nodiscard]] FORCE_INLINE constexpr bool is_NaN(this const auto& self) noexcept{
			if constexpr(has_z_offset<decltype(self)>){
				return self.vec.is_NaN() || math::isnan(static_cast<value_type>(self.rot)) || math::isnan(self.z_offset);
			} else{
				return self.vec.is_NaN() || math::isnan(static_cast<value_type>(self.rot));
			}
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t rotated_aabb_half_extent(const vec_t half_extent) const noexcept{
			return math::rotated_aabb_half_extent(half_extent, rot_cos_sin());
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t rotated_aabb_half_extent(
			const vec_t half_extent,
			const cos_sin_result<value_type> cs
		) const noexcept{
			return math::rotated_aabb_half_extent(half_extent, cs);
		}

		[[nodiscard]] FORCE_INLINE constexpr cos_sin_result<value_type> rot_cos_sin() const noexcept{
			return math::cos_sin(static_cast<value_type>(rot));
		}

		template <typename Self>
		FORCE_INLINE constexpr Self& inv(this Self& self) noexcept{
			self.vec.reverse();
			if(const auto r = static_cast<value_type>(self.rot); r != value_type{0}){
				self.vec.rotate_rad(-r);
			}
			self.rot = static_cast<angle_t>(-self.rot);
			if constexpr(has_z_offset<Self>){
				self.z_offset = -self.z_offset;
			}
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self inverse(this Self self) noexcept{
			self.inv();
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator~(this Self self) noexcept{
			self.inv();
			return self;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& apply_inv(this Self& self, const Other& debaseTarget) noexcept{
			self.vec.sub(debaseTarget.vec);
			if(const auto r = static_cast<value_type>(debaseTarget.rot); r != value_type{0}){
				self.vec.rotate_rad(-r);
			}
			self.rot -= debaseTarget.rot;
			if constexpr(has_z_offset<Self> && has_z_offset<Other>){
				self.z_offset -= debaseTarget.z_offset;
			}
			return self;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& apply(this Self& self, const Other& rebaseTarget) noexcept{
			if(const auto r = static_cast<value_type>(rebaseTarget.rot); r != value_type{0}){
				self.vec.rotate_rad(r);
			}
			self.vec.add(rebaseTarget.vec);
			self.rot += rebaseTarget.rot;
			if constexpr(has_z_offset<Self> && has_z_offset<Other>){
				self.z_offset += rebaseTarget.z_offset;
			}
			return self;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_inv_to(vec_t target) const noexcept{
			target.sub(vec);
			if(const auto r = static_cast<value_type>(rot); r != value_type{0}){
				target.rotate_rad(-r);
			}
			return target;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_inv_to(vec_t target, const cos_sin_result<value_type> cs) const noexcept{
			return target.sub(vec).rotate(cs.cos, -cs.sin);
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_inv_to_dir(vec_t dir) const noexcept{
			if(const auto r = static_cast<value_type>(rot); r != value_type{0}){
				dir.rotate_rad(-r);
			}
			return dir;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_inv_to_dir(vec_t dir, const cos_sin_result<value_type> cs) const noexcept{
			return dir.rotate(cs.cos, -cs.sin);
		}

		template <typename Self, typename Target>
			requires transform2_of<Target, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Target apply_inv_to(this const Self& self, Target target) noexcept{
			target.apply_inv(self);
			return target;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_to(vec_t target) const noexcept{
			if(const auto r = static_cast<value_type>(rot); r != value_type{0}){
				target.rotate_rad(r);
			}
			target.add(vec);
			return target;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_to(vec_t target, const cos_sin_result<value_type> cs) const noexcept{
			return target.rotate(cs.cos, cs.sin).add(vec);
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_to_dir(vec_t dir) const noexcept{
			if(const auto r = static_cast<value_type>(rot); r != value_type{0}){
				dir.rotate_rad(r);
			}
			return dir;
		}

		[[nodiscard]] FORCE_INLINE constexpr vec_t apply_to_dir(vec_t dir, const cos_sin_result<value_type> cs) const noexcept{
			return dir.rotate(cs.cos, cs.sin);
		}

		template <typename Self, typename Target>
			requires transform2_of<Target, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Target apply_to(this const Self& self, Target target) noexcept{
			target.apply(self);
			return target;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& operator<<=(this Self& self, const Other& parentRef) noexcept{
			return self.apply_inv(parentRef);
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& operator>>=(this Self& self, const Other& parentRef) noexcept{
			return self.apply(parentRef);
		}

		/**
		 * @brief Parent To Local
		 * @param self Transform in parent frame
		 * @param parentRef Parent frame reference transform
		 * @return Transform in parentRef's local frame
		 */
		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Self operator<<(this Self self, const Other& parentRef) noexcept{
			self <<= parentRef;
			return self;
		}

		/**
		 * @brief Local To Parent
		 * @param self Transform in local frame
		 * @param parentRef Parent frame reference transform
		 * @return Transform in parent frame
		 */
		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Self operator>>(this Self self, const Other& parentRef) noexcept{
			self >>= parentRef;
			return self;
		}

		FORCE_INLINE constexpr friend vec_t& operator<<=(vec_t& vec, const_pass_t transform) noexcept{
			vec.sub(transform.vec);
			if(const auto r = static_cast<value_type>(transform.rot); r != value_type{0}){
				vec.rotate_rad(-r);
			}
			return vec;
		}

		FORCE_INLINE constexpr friend vec_t& operator>>=(vec_t& vec, const_pass_t transform) noexcept{
			if(const auto r = static_cast<value_type>(transform.rot); r != value_type{0}){
				vec.rotate_rad(r);
			}
			return vec.add(transform.vec);
		}

		[[nodiscard]] FORCE_INLINE constexpr friend vec_t operator<<(vec_t vec, const_pass_t transform) noexcept{
			return vec <<= transform;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend vec_t operator>>(vec_t vec, const_pass_t transform) noexcept{
			return vec >>= transform;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& operator+=(this Self& self, const Other& other) noexcept{
			self.vec += other.vec;
			self.rot += other.rot;
			if constexpr(has_z_offset<Self> && has_z_offset<Other>){
				self.z_offset += other.z_offset;
			}
			return self;
		}

		template <typename Self>
		FORCE_INLINE constexpr Self& operator+=(this Self& self, const vec_t other) noexcept{
			self.vec += other;
			return self;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		FORCE_INLINE constexpr Self& operator-=(this Self& self, const Other& other) noexcept{
			self.vec -= other.vec;
			self.rot -= other.rot;
			if constexpr(has_z_offset<Self> && has_z_offset<Other>){
				self.z_offset -= other.z_offset;
			}
			return self;
		}

		template <typename Self>
		FORCE_INLINE constexpr Self& operator-=(this Self& self, const vec_t other) noexcept{
			self.vec -= other;
			return self;
		}

		template <typename Self>
		FORCE_INLINE constexpr Self& operator*=(this Self& self, const value_type scl) noexcept{
			self.vec *= scl;
			self.rot *= scl;
			if constexpr(has_z_offset<Self>){
				self.z_offset *= scl;
			}
			return self;
		}

		template <typename Self>
		FORCE_INLINE constexpr Self& operator/=(this Self& self, const value_type scl) noexcept{
			self.vec /= scl;
			self.rot /= scl;
			if constexpr(has_z_offset<Self>){
				self.z_offset /= scl;
			}
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator*(this Self self, const value_type scl) noexcept{
			self *= scl;
			return self;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend transform2 operator*(const value_type scl, transform2 self) noexcept{
			self *= scl;
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator/(this Self self, const value_type scl) noexcept{
			self /= scl;
			return self;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Self operator+(this Self self, const Other& other) noexcept{
			self += other;
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator+(this Self self, const vec_t other) noexcept{
			self += other;
			return self;
		}

		template <typename Self, typename Other = Self>
			requires transform2_of<Other, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr Self operator-(this Self self, const Other& other) noexcept{
			self -= other;
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator-(this Self self, const vec_t other) noexcept{
			self -= other;
			return self;
		}

		template <typename Self>
		[[nodiscard]] FORCE_INLINE constexpr Self operator-(this Self self) noexcept{
			self.vec.reverse();
			self.rot = static_cast<angle_t>(-self.rot);
			if constexpr(has_z_offset<Self>){
				self.z_offset = -self.z_offset;
			}
			return self;
		}

		template <std::floating_point NewVal, typename NewAng = NewVal>
			requires transform_angle<NewAng, NewVal>
		[[nodiscard]] PURE_FN FORCE_INLINE constexpr auto as(this const auto& self) noexcept{
			if constexpr(std::same_as<NewVal, ValTy> && std::same_as<NewAng, AngTy>){
				return self;
			} else if constexpr(has_z_offset<decltype(self)>){
				return transform2z<NewVal, NewAng>{
					{
						self.vec.template as<NewVal>(),
						static_cast<NewAng>(static_cast<NewVal>(static_cast<value_type>(self.rot)))
					},
					static_cast<NewVal>(self.z_offset)
				};
			} else{
				return transform2<NewVal, NewAng>{
					self.vec.template as<NewVal>(),
					static_cast<NewAng>(static_cast<NewVal>(static_cast<value_type>(self.rot)))
				};
			}
		}

		template <std::floating_point NewVal, typename NewAng>
			requires (transform_angle<NewAng, NewVal> &&
			          !(std::same_as<NewVal, ValTy> && std::same_as<NewAng, AngTy>))
		FORCE_INLINE constexpr explicit(!(sizeof(NewVal) >= sizeof(ValTy) && std::convertible_to<angle_t, NewAng>))
		operator transform2<NewVal, NewAng>() const noexcept{
			return as<NewVal, NewAng>();
		}

		constexpr friend bool operator==(const transform2& lhs, const transform2& rhs) noexcept = default;

		[[nodiscard]] constexpr bool within(const_pass_t rhs, const value_type dst_margin, const value_type ang_margin) const noexcept{
			return vec.within(rhs.vec, dst_margin) &&
				math::angles::angle_distance_abs(static_cast<value_type>(rot), static_cast<value_type>(rhs.rot)) < ang_margin;
		}

		friend constexpr transform2 lerp(const_pass_t lhs, const_pass_t rhs, const value_type p) noexcept{
			const auto r0 = static_cast<value_type>(lhs.rot);
			const auto r1 = static_cast<value_type>(rhs.rot);
			return {
				math::lerp(lhs.vec, rhs.vec, p),
				static_cast<angle_t>(r0 + math::angles::angle_distance(r0, r1) * p)
			};
		}
	};

	export
	template <std::floating_point ValTy, typename AngTy>
		requires transform_angle<AngTy, ValTy>
	struct transform2z : transform2<ValTy, AngTy>{
		using value_type = ValTy;
		using angle_t = AngTy;
		using vec_t = vector2<ValTy>;
		using trans_t = transform2<ValTy, AngTy>;
		using const_pass_t = mo_yanxi::conditional_pass_type<const transform2z, sizeof(trans_t) + sizeof(ValTy)>;

		ValTy z_offset;

		[[nodiscard]] FORCE_INLINE constexpr trans_t get_trans() const noexcept{
			return static_cast<const trans_t&>(*this);
		}

		[[nodiscard]] FORCE_INLINE constexpr friend transform2z operator*(const value_type scl, transform2z self) noexcept{
			self *= scl;
			return self;
		}

		constexpr friend bool operator==(const transform2z& lhs, const transform2z& rhs) noexcept = default;
	};

	export
	template <std::floating_point ValTy = float>
	struct pos_transform2z{
		using value_type = ValTy;
		using vec_t = vector2<ValTy>;
		using const_pass_t = mo_yanxi::conditional_pass_type<const pos_transform2z, sizeof(vec_t) + sizeof(ValTy)>;

		vec_t vec;
		ValTy z_offset;

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		FORCE_INLINE constexpr pos_transform2z& operator<<=(const transform2z<ValTy, AngTy>& parentRef) noexcept{
			vec <<= static_cast<const transform2<ValTy, AngTy>&>(parentRef);
			z_offset -= parentRef.z_offset;

			return *this;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		FORCE_INLINE constexpr pos_transform2z& operator>>=(const transform2z<ValTy, AngTy>& parentRef) noexcept{
			vec >>= static_cast<const transform2<ValTy, AngTy>&>(parentRef);
			z_offset += parentRef.z_offset;

			return *this;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator<<(pos_transform2z self, const transform2z<ValTy, AngTy>& parentRef) noexcept{
			return self <<= parentRef;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator>>(pos_transform2z self, const transform2z<ValTy, AngTy>& parentRef) noexcept{
			return self >>= parentRef;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		FORCE_INLINE constexpr pos_transform2z& operator<<=(const transform2<ValTy, AngTy>& rhs) noexcept{
			vec <<= rhs;

			return *this;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		FORCE_INLINE constexpr pos_transform2z& operator>>=(const transform2<ValTy, AngTy>& rhs) noexcept{
			vec >>= rhs;

			return *this;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator<<(pos_transform2z self, const transform2<ValTy, AngTy>& parentRef) noexcept{
			return self <<= parentRef;
		}

		template <typename AngTy>
			requires transform_angle<AngTy, ValTy>
		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator>>(pos_transform2z self, const transform2<ValTy, AngTy>& parentRef) noexcept{
			return self >>= parentRef;
		}

		FORCE_INLINE constexpr pos_transform2z& operator+=(const_pass_t rhs) noexcept{
			vec += rhs.vec;
			z_offset += rhs.z_offset;

			return *this;
		}

		FORCE_INLINE constexpr pos_transform2z& operator-=(const_pass_t rhs) noexcept{
			vec -= rhs.vec;
			z_offset -= rhs.z_offset;

			return *this;
		}

		FORCE_INLINE constexpr pos_transform2z& operator*=(const value_type scl) noexcept{
			vec *= scl;
			z_offset *= scl;

			return *this;
		}

		FORCE_INLINE constexpr pos_transform2z& operator/=(const value_type scl) noexcept{
			vec /= scl;
			z_offset /= scl;

			return *this;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator+(pos_transform2z lhs, const_pass_t rhs) noexcept{
			return lhs += rhs;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator-(pos_transform2z lhs, const_pass_t rhs) noexcept{
			return lhs -= rhs;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator-(pos_transform2z self) noexcept{
			self.vec.reverse();
			self.z_offset = -self.z_offset;
			return self;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator*(pos_transform2z self, const value_type scl) noexcept{
			return self *= scl;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator*(const value_type scl, pos_transform2z self) noexcept{
			return self *= scl;
		}

		[[nodiscard]] FORCE_INLINE constexpr friend pos_transform2z operator/(pos_transform2z self, const value_type scl) noexcept{
			return self /= scl;
		}

		template <std::floating_point NewVal>
		[[nodiscard]] PURE_FN FORCE_INLINE constexpr pos_transform2z<NewVal> as() const noexcept{
			if constexpr(std::same_as<NewVal, ValTy>){
				return *this;
			} else{
				return pos_transform2z<NewVal>{vec.template as<NewVal>(), static_cast<NewVal>(z_offset)};
			}
		}

		template <std::floating_point NewVal>
			requires (!std::same_as<NewVal, ValTy> && sizeof(NewVal) >= sizeof(ValTy))
		FORCE_INLINE constexpr explicit(false) operator pos_transform2z<NewVal>() const noexcept{
			return as<NewVal>();
		}

		template <std::floating_point NewVal>
			requires (!std::same_as<NewVal, ValTy> && sizeof(NewVal) < sizeof(ValTy))
		FORCE_INLINE constexpr explicit operator pos_transform2z<NewVal>() const noexcept{
			return as<NewVal>();
		}

		constexpr friend bool operator==(const pos_transform2z& lhs, const pos_transform2z& rhs) noexcept = default;
	};

	export using trans2 = transform2<float>;
	export using dtrans2 = transform2<double>;
	export using trans2z = transform2z<float>;
	export using dtrans2z = transform2z<double>;
	export using pos_trans2z = pos_transform2z<float>;
	export using dpos_trans2z = pos_transform2z<double>;
	export using uniform_trans2 = transform2<float, angle>;
	export using uniform_dtrans2 = transform2<double, uniformed_angle<double>>;
}
