#pragma once

// Is the value one of these? For what would be a long chain of == and ||.
template<typename T, typename First>
inline bool
IsOneOf(const T &value, const First &first)
{
	return value == first;
}

template<typename T, typename First, typename... Others>
inline bool
IsOneOf(const T &value, const First &first, const Others &... others)
{
	return value == first || IsOneOf(value, others...);
}
