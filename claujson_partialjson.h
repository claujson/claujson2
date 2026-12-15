#pragma once

#include "claujson.h"
namespace claujson {
	// class PartialJson, only used in class LoadData.
	class PartialJson {
	protected:
		my_vector<_Value> arr_vec;
		//
		my_vector<Pair<_Value, _Value>> obj_data;

		_Value virtualJson = _Value();

		static _Value data_null; // valid is false..
		static const uint64_t npos; // 
	public:

		~PartialJson();

	private:
		friend class LoadData;
		friend class LoadData2;
		friend class Object;
		friend class Array;
		friend class StructuredPtr;
		friend class _Value;

		PartialJson(Arena* pool);

	public:

		static _Value Make(Arena* pool);
		
		bool is_partial_json() const;

		bool is_object() const;

		bool is_array() const;

		uint64_t get_data_size() const;

		_Value& get_value_list(uint64_t idx);

	private:
		_Value& get_key_list(uint64_t idx);
	public:

		const _Value& get_value_list(uint64_t idx) const;


		const _Value& get_key_list(uint64_t idx) const;

		const _Value& get_const_key_list(uint64_t idx);

		const _Value& get_const_key_list(uint64_t idx) const;

		void clear(uint64_t idx);

		bool is_virtual() const;

		void clear();

		void reserve_data_list(Arena* pool, uint64_t len);

		bool add_object_element(Arena* pool, Value key, Value val);
		bool add_array_element(Arena* pool, Value val);

	public:
		bool MergeWith(Arena* pool, Array* j, int start_offset);
		bool MergeWith(Arena* pool, Object* j, int start_offset);
		bool MergeWith(Arena* pool, PartialJson* j, int start_offset);

	};


}
