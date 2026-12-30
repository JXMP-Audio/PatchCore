/*
 * PatchCore: the float math functions of the Windows build
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The C library that comes with MinGW works these out on the x87 unit: a sinf takes about 40 ns, 15 times what it takes on
 * Linux, and LFOs, envelopes, chorus and reverbs call them for every sample. These work in double precision with SSE2 and
 * round once at the end. As they are linked before the C library, all the modules use them. No table, no state.
 * (Not sincosf: the C library keeps it in one object with sincos, and the two would collide.)
 */

#if defined(_WIN32) || defined(WINMATH)

// The two steps of quarter() must stay in their order
#pragma GCC push_options
#pragma GCC optimize ("no-associative-math")

#include <cstdint>
#include <cstring>
#include <emmintrin.h>

#ifndef WINMATH
#define WINMATH(name) name
#endif

namespace {

inline uint32_t bitsOf(float x) { uint32_t i; std::memcpy(&i, &x, 4); return i; }
inline float floatOf(uint32_t i) { float x; std::memcpy(&x, &i, 4); return x; }
inline double doubleOf(uint64_t i) { double x; std::memcpy(&x, &i, 8); return x; }
/** The exponent and the sign are looked at as bits: the compiler may assume that no NaN exists (-ffast-math) */
inline bool notFinite(uint32_t i) { return (i & 0x7f800000u) == 0x7f800000u; }
inline bool isNan(uint32_t i) { return (i & 0x7fffffffu) > 0x7f800000u; }
constexpr uint32_t kInf = 0x7f800000u, kNan = 0x7fc00000u, kSign = 0x80000000u;

/** 2^x for -1000 < x < 1000 */
inline double exp2d(double x) {
	const int k = _mm_cvtsd_si32(_mm_set_sd(x));  // to the nearest
	const double r = (x - k) * 0.693147180559945309417;
	const double r2 = r * r;
	const double p = 1. + r + r2 * (1. / 2 + r * (1. / 6)) + r2 * r2 * (1. / 24 + r * (1. / 120) + r2 * (1. / 720 + r * (1. / 5040)) + r2 * r2 * (1. / 40320 + r * (1. / 362880)));
	return p * doubleOf((uint64_t) (k + 1023) << 52);
}

/** The natural logarithm of a positive finite number */
inline double logd(float x) {
	uint32_t i = bitsOf(x);
	int e = 0;
	if (i < 0x00800000u) {  // subnormal
		i = bitsOf(x * 8388608.f);
		e = -23;
		if (i == 0 || i < 0x00800000u) {  // the denormals-are-zero mode is on
			return -103.;
		}
	}
	const uint32_t t = i - 0x3f3504f3u;  // the mantissa from 0.7071 to 1.4142
	e += (int32_t) t >> 23;
	const double m = floatOf((t & 0x007fffffu) + 0x3f3504f3u);
	const double s = (m - 1.) / (m + 1.), z = s * s, z2 = z * z;
	const double p = (1. / 3 + z * (1. / 5)) + z2 * (1. / 7 + z * (1. / 9)) + z2 * z2 * (1. / 11 + z * (1. / 13) + z2 * (1. / 15 + z * (1. / 17)));
	return e * 0.693147180559945309417 + 2. * (s + s * z * p);
}

/** From an exponent of 2 to a float, with its overflow and underflow */
inline float exp2Float(double x) {
	if (x >= 128.)
		return floatOf(kInf);
	if (x < -150.)
		return 0.f;
	return (float) exp2d(x);
}

/** x less the nearest multiple of pi / 2; which quarter turn it is */
inline double quarter(float x, int& q) {
	const double d = x;
	double n;
	if (d > -1e9 && d < 1e9) {
		q = _mm_cvtsd_si32(_mm_set_sd(d * 0.636619772367581343076));
		n = q;
	}
	else {
		// Nobody hears the phase of such numbers; what matters is that the result stays between -1 and 1
		q = 0;
		return 0.;
	}
	return (d - n * 1.57079632673412561417) - n * 6.07710050650619224932e-11;
}
inline double sinPoly(double r) {
	const double z = r * r;
	return r + r * z * (-1. / 6 + z * (1. / 120 + z * (-1. / 5040 + z * (1. / 362880 - z * (1. / 39916800)))));
}
inline double cosPoly(double r) {
	const double z = r * r;
	return 1. + z * (-1. / 2 + z * (1. / 24 + z * (-1. / 720 + z * (1. / 40320 + z * (-1. / 3628800 + z * (1. / 479001600))))));
}
inline float turn(double r, int q) {
	const double y = q & 1 ? cosPoly(r) : sinPoly(r);
	return (float) (q & 2 ? -y : y);
}

} // namespace

extern "C" {

float WINMATH(sinf)(float x) {
	const uint32_t i = bitsOf(x);
	if (notFinite(i))
		return floatOf(kNan);
	if ((i & ~kSign) < 0x39000000u)  // tiny: x itself, -0 too
		return x;
	int q;
	const double r = quarter(x, q);
	return turn(r, q);
}

float WINMATH(cosf)(float x) {
	if (notFinite(bitsOf(x)))
		return floatOf(kNan);
	int q;
	const double r = quarter(x, q);
	return turn(r, q + 1);
}

float WINMATH(expf)(float x) {
	const uint32_t i = bitsOf(x);
	if (notFinite(i))
		return isNan(i) ? floatOf(kNan) : i & kSign ? 0.f : floatOf(kInf);
	return exp2Float(x * 1.44269504088896340736);
}

float WINMATH(exp2f)(float x) {
	const uint32_t i = bitsOf(x);
	if (notFinite(i))
		return isNan(i) ? floatOf(kNan) : i & kSign ? 0.f : floatOf(kInf);
	return exp2Float(x);
}

static inline float logScaled(float x, double scale) {
	const uint32_t i = bitsOf(x);
	if ((i & ~kSign) == 0)
		return floatOf(kInf | kSign);
	if (i & kSign || isNan(i))
		return floatOf(kNan);
	if (i == kInf)
		return x;
	return (float) (logd(x) * scale);
}
float WINMATH(logf)(float x) { return logScaled(x, 1.); }
float WINMATH(log2f)(float x) { return logScaled(x, 1.44269504088896340736); }
float WINMATH(log10f)(float x) { return logScaled(x, 0.434294481903251827651); }

float WINMATH(powf)(float x, float y) {
	const uint32_t ix = bitsOf(x), iy = bitsOf(y), ax = ix & ~kSign, ay = iy & ~kSign;
	if (ay == 0 || ix == 0x3f800000u)
		return 1.f;
	if (isNan(ix) || isNan(iy))
		return floatOf(kNan);
	if (ay == kInf) {
		if (ax == 0x3f800000u)
			return 1.f;
		return (ax > 0x3f800000u) == !(iy & kSign) ? floatOf(kInf) : 0.f;
	}
	// Whether y is a whole number, and an odd one
	uint32_t sign = 0;
	if (ix & kSign) {
		const int e = (int) (ay >> 23) - 127;
		bool whole = e >= 23, odd = false;
		if (e >= 0 && e <= 23) {
			const uint32_t m = (ay & 0x007fffffu) | 0x00800000u;
			whole = (m & ((1u << (23 - e)) - 1)) == 0;
			odd = whole && (m >> (23 - e) & 1);
		}
		if (!whole && ax != 0 && ax != kInf)
			return floatOf(kNan);
		sign = odd ? kSign : 0;
	}
	if (ax == 0 || ax == kInf)
		return floatOf(((ax == 0) == !(iy & kSign) ? 0 : kInf) | sign);
	const float r = exp2Float(y * (logd(floatOf(ax)) * 1.44269504088896340736));
	return floatOf(bitsOf(r) | sign);
}

float WINMATH(tanhf)(float x) {
	const uint32_t i = bitsOf(x), a = i & ~kSign;
	if (isNan(i))
		return floatOf(kNan);
	if (a >= 0x41200000u)  // from 10 on it is 1
		return i & kSign ? -1.f : 1.f;
	const double d = x;
	if (a < 0x3e000000u) {  // below 0.125 the difference of two almost equal numbers would lose digits
		const double z = d * d;
		return a < 0x39000000u ? x : (float) (d + d * z * (-1. / 3 + z * (2. / 15 + z * (-17. / 315 + z * (62. / 2835 - z * (1382. / 155925))))));
	}
	const double e = exp2d(d * 2.88539008177792681472);
	return (float) ((e - 1.) / (e + 1.));
}

} // extern "C"

#pragma GCC pop_options

#endif
