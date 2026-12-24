#pragma once

// Four independent shadow rays. Keep the scalar path for other targets.
#if defined(__SSE__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
#define FOG_SIMD
#include <xmmintrin.h>

typedef __m128 Num4;
typedef __m128 Mask4;
#define Num4_Set _mm_setr_ps
#define Num4_Splat _mm_set1_ps
#define Num4_Add _mm_add_ps
#define Num4_Sub _mm_sub_ps
#define Num4_Mul _mm_mul_ps
#define Num4_Div _mm_div_ps
#define Num4_Sqrt _mm_sqrt_ps
#define Num4_Abs(v) _mm_andnot_ps(_mm_set1_ps(-0.0f), v)
#define Num4_Less _mm_cmplt_ps
#define Num4_LessEqual _mm_cmple_ps
#define Num4_Mask _mm_and_ps
#define Num4_Exclude(v, mask) _mm_andnot_ps(mask, v)
#define Num4_Store _mm_storeu_ps
#define Mask4_And _mm_and_ps
#define Mask4_Or _mm_or_ps
#define Mask4_None(mask) (_mm_movemask_ps(mask) == 0)
#define Mask4_All(mask) (_mm_movemask_ps(mask) == 15)

#elif (defined(__aarch64__) && defined(__ARM_NEON)) || defined(_M_ARM64)
#define FOG_SIMD
#if defined(_MSC_VER) && !defined(__clang__)
#include <arm64_neon.h>
#else
#include <arm_neon.h>
#endif

typedef float32x4_t Num4;
typedef uint32x4_t Mask4;
static inline
Num4 Num4_Set(float a, float b, float c, float d)
{
	float values[4] = {a, b, c, d};
	return vld1q_f32(values);
}

#define Num4_Splat vdupq_n_f32
#define Num4_Add vaddq_f32
#define Num4_Sub vsubq_f32
#define Num4_Mul vmulq_f32
#define Num4_Div vdivq_f32
#define Num4_Sqrt vsqrtq_f32
#define Num4_Abs vabsq_f32
#define Num4_Less vcltq_f32
#define Num4_LessEqual vcleq_f32
#define Num4_Mask(v, mask) vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(v), mask))
#define Num4_Exclude(v, mask) vreinterpretq_f32_u32(vbicq_u32(vreinterpretq_u32_f32(v), mask))
#define Num4_Store vst1q_f32
#define Mask4_And vandq_u32
#define Mask4_Or vorrq_u32
#define Mask4_None(mask) (vmaxvq_u32(mask) == 0)
#define Mask4_All(mask) (vminvq_u32(mask) != 0)
#endif

#ifdef FOG_SIMD
typedef struct Vec3x4
{
	Num4 x, y, z;
}Vec3x4;

static inline
Vec3x4 Vec3x4_Splat(float x, float y, float z)
{
	Vec3x4 v = {Num4_Splat(x), Num4_Splat(y), Num4_Splat(z)};
	return v;
}

static inline
Vec3x4 Vec3x4_Sub(Vec3x4 p1, Vec3x4 p2)
{
	Vec3x4 v = {Num4_Sub(p1.x, p2.x), Num4_Sub(p1.y, p2.y), Num4_Sub(p1.z, p2.z)};
	return v;
}

static inline
Num4 Vec3x4_Dot(Vec3x4 p1, Vec3x4 p2)
{
	return Num4_Add(Num4_Add(Num4_Mul(p1.x, p2.x), Num4_Mul(p1.y, p2.y)), Num4_Mul(p1.z, p2.z));
}

static inline
Mask4 Fog_SphereShadow(Vec3x4 point, Vec3x4 direction, Num4 a, Vec3x4 center, float radiusSquared)
{
	Vec3x4 d = Vec3x4_Sub(point, center);
	Num4 b = Vec3x4_Dot(d, direction);
	Num4 c = Num4_Sub(Vec3x4_Dot(d, d), Num4_Splat(radiusSquared));
	Num4 disc = Num4_Sub(Num4_Mul(b, b), Num4_Mul(a, c));
	Num4 zero = Num4_Splat(0);
	Mask4 hit = Mask4_And(Num4_Less(b, zero), Num4_LessEqual(zero, disc));
	if (Mask4_None(hit)) return hit;

	// Mask misses before taking the square root.
	Num4 numerator = Num4_Sub(Num4_Sub(zero, b), Num4_Sqrt(Num4_Mask(disc, hit)));
	return Mask4_And(hit, Num4_LessEqual(Num4_Abs(numerator), a));
}

static inline
Mask4 Fog_PlaneShadow(Vec3x4 point, Vec3x4 direction, Num4 a, Vec3x4 center, Vec3x4 normal, float threshold)
{
	Num4 zero = Num4_Splat(0);
	Num4 denom = Vec3x4_Dot(normal, direction);
	Num4 limit = Num4_Mul(a, Num4_Splat(threshold * threshold));
	Mask4 facing = Mask4_And(Num4_Less(denom, zero), Num4_Less(limit, Num4_Mul(denom, denom)));
	if (Mask4_None(facing)) return facing;

	Num4 offset = Vec3x4_Dot(Vec3x4_Sub(center, point), normal);
	return Mask4_And(facing, Mask4_And(Num4_LessEqual(offset, zero), Num4_LessEqual(denom, offset)));
}

static inline
float Fog_AddBrightness(float brightness, Num4 a, Mask4 shadow)
{
	Num4 one = Num4_Splat(1);
	Num4 value = Num4_Add(Num4_Sqrt(a), one);
	Num4 squared = Num4_Mul(value, value);
	Num4 samples = Num4_Div(one, Num4_Mul(squared, squared));

	// Accumulate in ray order to preserve the scalar rounding.
	float values[4];
	Num4_Store(values, Num4_Exclude(samples, shadow));
	return brightness + values[0] + values[1] + values[2] + values[3];
}
#endif
