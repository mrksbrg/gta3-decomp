#pragma once

// A list of keys and their values, for what would be a switch that only gives constants.
template<typename Key, typename Value>
struct ValueRow
{
	Key key;
	Value value;
};

template<typename Key, typename Value, size_t count>
inline Value
FindValue(const ValueRow<Key, Value> (&rows)[count], Key key, Value otherwise)
{
	for (const ValueRow<Key, Value> &row : rows) {
		if (row.key == key)
			return row.value;
	}
	return otherwise;
}
