#pragma once
#include <type_traits>

typedef wchar_t wchar;
typedef char i8;
typedef short i16;
typedef int i32;
typedef long long i64;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
typedef bool b8;

#define default_alignment 32

#ifdef __clang__
#define forceinline __forceinline __attribute__((always_inline))
#else
#define forceinline __forceinline
#endif

#define _try __try
#define _except __except

template<typename T> constexpr T __align_up(T value, T alignment) { return (value + alignment - 1) / alignment * alignment; }
template<typename T> constexpr T __align_down(T value, T alignment) { return value / alignment * alignment; }
template<typename T> constexpr bool __is_aligned(T value, T alignment) { return (value % alignment) == 0; }

template<typename T> forceinline T align_up(T value, T alignment) { return (value + alignment - 1) & ~(alignment - 1); }
template<typename T> forceinline T align_down(T value, T alignment) { return value & ~(alignment - 1); }
template<typename T> forceinline bool is_aligned(T value, T alignment) { return (value & (alignment - 1)) == 0; }

template<typename T> forceinline b8 is_bit_set(T value, u8 bit_index) { return (value & (T(1) << bit_index)) != 0; }
template<typename T> __forceinline void set_bit(T& value, u8 bit_index) { value |= (T(1) << bit_index); }

template<typename T>
constexpr u8 bit_count() {
	static_assert(std::is_integral<T>::value, "bit_count can only be used with integral types");
	return sizeof(T) * 8;
}

template<typename T>
constexpr u64 struct_bit_count() { return sizeof(T) * 8; }

template<typename T> forceinline b8 is_bit_set_safe(T value, u64 bit_index, u8& out_of_bounds)
{
	if (bit_index >= bit_count<T>()) {
		out_of_bounds = bit_index;
		return false;
	}
	return (value & (T(1) << bit_index)) != 0;
}

template<typename T> forceinline void set_bit_safe(T& value, u64 bit_index, u8& out_of_bounds)
{
	if (bit_index >= bit_count<T>()) {
		out_of_bounds = bit_index;
		return;
	}
	value |= (T(1) << bit_index);
}




