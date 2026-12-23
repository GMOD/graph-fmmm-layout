/** \file
 * \brief Repulsive forces between particles held in contiguous arrays, two at a
 * time.
 *
 * Not part of upstream OGDF: see native/README.md, "Vendored OGDF".
 *
 * Every operation here is one IEEE add, multiply, divide or square root, in the
 * order numexcept::f_rep_u_on_v and its callers did them one pair at a time, so
 * the forces are the same to the last bit with or without SIMD.
 */

#pragma once

#include <ogdf/energybased/fmmm/numexcept.h>

#include <cmath>
#include <cstring>

namespace ogdf {
namespace energybased {
namespace fmmm {

//! Two doubles; a wasm f64x2 under -msimd128, SSE2 or two scalars elsewhere
typedef double Double2 __attribute__((vector_size(16)));

inline Double2 load2(const double* p) {
	Double2 v;
	std::memcpy(&v, p, sizeof v);
	return v;
}

inline void store2(double* p, Double2 v) { std::memcpy(p, &v, sizeof v); }

inline bool both_within(Double2 v, double low, double high) {
	const auto within = (v >= low) & (v <= high);
#ifdef __clang__
	return __builtin_reduce_and(within) != 0;
#else
	return (within[0] & within[1]) != 0;
#endif
}

inline Double2 sqrt2(Double2 v) {
#ifdef __clang__
	return __builtin_elementwise_sqrt(v);
#else
	return Double2 {std::sqrt(v[0]), std::sqrt(v[1])};
#endif
}

//! Which side of f_rep_u_on_v(u, v) the particles of the array are on; it
//! matters only where f_rep_u_on_v draws random numbers, which displace u
enum class ArraySide { U, V };

//! Adds the repulsion between the particle at \p p and the \p n particles at
//! (\p x, \p y) to \p f_p and, when \p Mutual, to (\p fx, \p fy)
template<ArraySide side, bool Mutual>
inline void add_pair_forces(const DPoint& p, DPoint& f_p, const double* x, const double* y,
		double* fx, double* fy, int n) {
	// Pairs outside these go through f_rep_u_on_v, which draws random numbers for
	// two particles that DPoint's == calls equal, up to 1e-6 apart in x and in y,
	// and for those beyond f_rep_near_machine_precision's limits
	const double farthest = 1e+300 * 1e-190;
	const double nearest = 1e-5;

	double f_p_x = f_p.m_x;
	double f_p_y = f_p.m_y;

	auto one = [&](int i) {
		const DPoint q(x[i], y[i]);
		const double d_x = p.m_x - q.m_x;
		const double d_y = p.m_y - q.m_y;
		const double d = std::sqrt(d_x * d_x + d_y * d_y);
		const double scalar = 1 / d / d;
		DPoint f_p_i = d >= nearest && d <= farthest ? DPoint(scalar * d_x, scalar * d_y)
				: side == ArraySide::U ? numexcept::f_rep_u_on_v(q, p)
										: DPoint(0, 0) - numexcept::f_rep_u_on_v(p, q);
		f_p_x += f_p_i.m_x;
		f_p_y += f_p_i.m_y;
		if (Mutual) {
			fx[i] -= f_p_i.m_x;
			fy[i] -= f_p_i.m_y;
		}
	};

	const Double2 p_x = {p.m_x, p.m_x};
	const Double2 p_y = {p.m_y, p.m_y};
	const Double2 ones = {1, 1};
	int i = 0;
	for (; i + 2 <= n; i += 2) {
		const Double2 d_x = p_x - load2(x + i);
		const Double2 d_y = p_y - load2(y + i);
		const Double2 d = sqrt2(d_x * d_x + d_y * d_y);
		if (__builtin_expect(!both_within(d, nearest, farthest), 0)) {
			one(i);
			one(i + 1);
			continue;
		}
		const Double2 scalar = ones / d / d;
		const Double2 f_x = scalar * d_x;
		const Double2 f_y = scalar * d_y;
		f_p_x = f_p_x + f_x[0] + f_x[1];
		f_p_y = f_p_y + f_y[0] + f_y[1];
		if (Mutual) {
			store2(fx + i, load2(fx + i) - f_x);
			store2(fy + i, load2(fy + i) - f_y);
		}
	}
	if (i < n) {
		one(i);
	}
	f_p.m_x = f_p_x;
	f_p.m_y = f_p_y;
}

//! Adds the repulsion between every two of the \p n particles
inline void add_forces_among(const double* x, const double* y, double* fx, double* fy, int n) {
	for (int i = 0; i + 1 < n; i++) {
		DPoint f(fx[i], fy[i]);
		add_pair_forces<ArraySide::V, true>(DPoint(x[i], y[i]), f, x + i + 1, y + i + 1, fx + i + 1,
				fy + i + 1, n - i - 1);
		fx[i] = f.m_x;
		fy[i] = f.m_y;
	}
}

}
}
}
