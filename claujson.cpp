
#include "claujson.h"


#include <thread>
//#include <tbb/tbb.h>

#include <set>
#include <execution>
#include <array>

//#include "fmt/format.h"
//#include "fmt/compile.h"
//#include <charconv>


#if __cpp_lib_string_view

#else


#endif

	namespace claujson {


		struct CleanupGuard {
			std::vector<StructuredPtr>& g;
			StructuredPtr& global;
			State* s;
			std::vector<Arena*>& memory_pool;

			~CleanupGuard() {
				for (auto& x : g) if (x) { x.Delete(); }
				if (!s && global) { global.Delete(); }
				if (!s) {
					for (uint64_t i = 0; i < memory_pool.size(); ++i) {
						if (memory_pool[i]) {
							delete memory_pool[i];
						}
					}
				}
			}
		};


		//int64_t Arena::counter = 0;

		// todo? make Document class? like simdjson?
		_Value _Value::empty_value{ nullptr, false }; // valid is false..
		const uint64_t _Value::npos = -1; // 

#if __cpp_lib_string_view

#else
		const uint64_t StringView::npos = -1;
#endif

		Log::Info info;
		Log::Warning warn;



		const uint64_t StructuredPtr::npos = -1;
		_Value StructuredPtr::empty_value{ nullptr, false };

		Log log;

		StructuredPtr::StructuredPtr(_Value& x) {
			arr = x.as_array();
			if (arr) {
				type = 1;
				return;
			}
			obj = x.as_object();
			if (obj) {
				type = 2;
				return;
			}
			pj = x.as_partial_json();
			if (pj) {
				type = 3;
				return;
			}
		}


		StructuredPtr::StructuredPtr(const _Value& x) {
			arr = const_cast<Array*>(x.as_array());
			if (arr) {
				type = 1;
				return;
			}
			obj = const_cast<Object*>(x.as_object());
			if (obj) {
				type = 2;
				return;
			}
			pj = const_cast<PartialJson*>(x.as_partial_json());
			if (pj) {
				type = 3;
				return;
			}
		}

		uint64_t StructuredPtr::get_data_size() const {
			if (type == 1) {
				return arr->get_data_size();
			}
			if (type == 2) {
				return obj->get_data_size();
			}
			if (type == 3) {
				return pj->get_data_size();
			}
			return 0; // make npos!
		}
		uint64_t StructuredPtr::size() const {
			if (type == 1) {
				return arr->size();
			}
			if (type == 2) {
				return obj->size();
			}
			if (type == 3) {
				return pj->get_data_size();
			}
			return 0;
		}
		bool StructuredPtr::empty() const {
			if (type == 1) {
				return arr->empty();
			}
			if (type == 2) {
				return obj->empty();
			}
			return true;
		}
	
		_Value& StructuredPtr::get_value_list(uint64_t idx) {
			if (type == 1) {
				return arr->get_value_list(idx);
			}
			if (type == 2) {
				return obj->get_value_list(idx);
			}
			if (type == 3) {
				return pj->get_value_list(idx);
			}
			return empty_value;
		}
		_Value& StructuredPtr::get_key_list(uint64_t idx) {
			if (type == 2) {
				return obj->get_key_list(idx);
			}
			else if (type == 3) {
				return pj->get_key_list(idx);
			}
			return empty_value;
		}
		const _Value& StructuredPtr::get_value_list(uint64_t idx) const {
			if (type == 1) {
				return arr->get_value_list(idx);
			}
			if (type == 2) {
				return obj->get_value_list(idx);
			}
			if (type == 3) {
				return pj->get_value_list(idx);
			}
			return empty_value;
		}
		const _Value& StructuredPtr::get_key_list(uint64_t idx) const {
			if (type == 2) {
				return obj->get_key_list(idx);
			}
			else if (type == 3) {
				return pj->get_key_list(idx);
			}
			return empty_value;
		}
		bool StructuredPtr::insert(Arena* pool, uint64_t idx, Value val) { // from Array
			if (type == 1) {
				return arr->insert(pool, idx, std::move(val));
			}
			return false;
		}

		const _Value& StructuredPtr::get_const_key_list(uint64_t idx) {
			if (type == 2) {
				return obj->get_const_key_list(idx);
			}
			return empty_value;
		}

		const _Value& StructuredPtr::get_const_key_list(uint64_t idx) const {
			if (type == 2) {
				return obj->get_const_key_list(idx);
			}
			return empty_value;
		}

		bool StructuredPtr::change_key(const _Value& key, Value&& next_key) {
			if (type == 2) {
				return obj->change_key(key, std::move(next_key));
			}
			return false;
		}
		bool StructuredPtr::change_key(uint64_t idx, Value&& next_key) {
			if (type == 2) {
				return obj->change_key(idx, std::move(next_key));
			}
			return false;
		}


		bool StructuredPtr::chk_key_dup(uint64_t* idx) const {
			if (type == 2) {
				return obj->chk_key_dup(idx);
			}
			return false;
		}
		
		uint64_t StructuredPtr::find_by_key(const _Value & key) const{ // find without key`s converting ( \uxxxx )
			if (type == 2) {
				return obj->find(key);
			}
			return npos;
		}

		_Value& StructuredPtr::operator[](const _Value& key) { // if not exist key, then _Value <- is not valid.
			if (type == 2) {
				return obj->operator[](key);
			}
			return empty_value;
		}
		const _Value& StructuredPtr::operator[](const _Value& key) const {// if not exist key, then _Value <- is not valid.
			if (type == 2) {
				return obj->operator[](key);
			}
			return empty_value;
		}

		bool StructuredPtr::add_array_element(Arena* pool, Value v) {
			if (type == 1) {
				return arr->add_element(pool, std::move(v));
			}
			if (type == 2) {
				return false;
			}
			if (type == 3) {
				return pj->add_array_element(pool, std::move(v));
			}
			return false;
		}
		bool StructuredPtr::add_object_element(Arena* pool, Value key, Value v) {
			if (type == 1) {
				return false;
			}
			if (type == 2) {
				return obj->add_element(pool, std::move(key), std::move(v));
			}
			if (type == 3) {
				return pj->add_object_element(pool, std::move(key), std::move(v));
			}
			return false;
		}

		uint64_t StructuredPtr::find_by_value(const _Value& value, uint64_t start) const { // find without key`s converting ( \uxxxx )
			if (type == 1) {
				return arr->find(value, start);
			}
			return npos;
		}
		_Value& StructuredPtr::operator[](uint64_t idx) {
			if (type == 1) {
				return arr->operator[](idx);
			}
			if (type == 2) {
				return obj->operator[](idx);
			}
			return empty_value;
		}

		const _Value& StructuredPtr::operator[](uint64_t idx) const {
			if (type == 1) {
				return arr->operator[](idx);
			}
			if (type == 2) {
				return obj->operator[](idx);
			}
			return empty_value;
		}

		void StructuredPtr::erase(uint64_t idx, bool real) {
			if (type == 1) {
				return arr->erase(idx, real);
			}
			if (type == 2) {
				return obj->erase(idx, real);
			}
			if (type == 3) {
				return;
			}
			return;
		}
		void StructuredPtr::erase(const _Value& key, bool real) {
			if (type == 2) {
				return obj->erase(key, real);
			}
			return;
		}

		void StructuredPtr::Delete() {
			if (type == 1) {
				delete arr;
				arr = nullptr;
			}
			else if (type == 2) {
				delete obj;
				obj = nullptr;
			}
			else if (type == 3) {
				delete pj;
				pj = nullptr;
			}
			type = 0;
		}
		void StructuredPtr::clear() {
			if (type == 1) {
				return arr->clear();
			}
			if (type == 2) {
				return obj->clear();
			}
			if (type == 3) {
				return pj->clear();
			}
			return;
		}

		void StructuredPtr::clear(uint64_t idx) {
			if (type == 1) {
				return arr->clear(idx);
			}
			if (type == 2) {
				return obj->clear(idx);
			}
			return;
		}

		bool StructuredPtr::assign_value(Arena* pool, uint64_t idx, Value val) {
			if (type == 1) {
				return arr->assign_element(pool, idx, std::move(val));
			}
			if (type == 2) {
				return obj->assign_value_element(pool, idx, std::move(val));
			}
			return false;
		}


		bool StructuredPtr::MergeWith(Arena* pool, StructuredPtr j, int start_offset) {
			if (type == 1) {
				if (j.is_array()) {
					return arr->MergeWith(pool, j.arr, start_offset);
				}
				if (j.is_object()) {
					return arr->MergeWith(pool, j.obj, start_offset);
				}
				if (j.is_partial_json()) {
					return arr->MergeWith(pool, j.pj, start_offset);
				}
			}
			if (type == 2) {
				if (j.is_array()) {
					return obj->MergeWith(pool, j.arr, start_offset);
				}
				if (j.is_object()) {
					return obj->MergeWith(pool, j.obj, start_offset);
				}
				if (j.is_partial_json()) {
					return obj->MergeWith(pool, j.pj, start_offset);
				}
			}
			if (type == 3) {
				if (j.is_array()) {
					return pj->MergeWith(pool, j.arr, start_offset);
				}
				if (j.is_object()) {
					return pj->MergeWith(pool, j.obj, start_offset);
				}
				if (j.is_partial_json()) {
					return pj->MergeWith(pool, j.pj, start_offset);
				}
			}
			return false;
		}

		void StructuredPtr::reserve_data_list(Arena* pool, uint64_t sz) {
			if (type == 1) {
				return arr->reserve_data_list(pool, sz);
			}
			if (type == 2) {
				return obj->reserve_data_list(pool, sz);
			}
			return;
		}

		// need rename param....!
		/*
		void StructuredPtr::add_item_type(int64_t key_buf_idx, int64_t key_next_buf_idx, int64_t val_buf_idx, int64_t val_next_buf_idx,
			char* buf, uint64_t key_token_idx, uint64_t val_token_idx, Arena* pool) {
			if (type == 1) {
				return arr->add_item_type(key_buf_idx, key_next_buf_idx, val_buf_idx, val_next_buf_idx, buf, key_token_idx, val_token_idx);
			}
			if (type == 2) {
				return obj->add_item_type(key_buf_idx, key_next_buf_idx, val_buf_idx, val_next_buf_idx, buf, key_token_idx, val_token_idx, pool);
			}
			if (type == 3) {
				return pj->add_item_type(key_buf_idx, key_next_buf_idx, val_buf_idx, val_next_buf_idx, buf, key_token_idx, val_token_idx);
			}
			////std::cout << "chk 1";
			return;
		}

		void StructuredPtr::add_item_type(int64_t val_buf_idx, int64_t val_next_buf_idx,
			char* buf, uint64_t val_token_idx, Arena* pool) {
			if (type == 1) {
				return arr->add_item_type(val_buf_idx, val_next_buf_idx, buf, val_token_idx, pool);
			}
			if (type == 2) {
				return obj->add_item_type(val_buf_idx, val_next_buf_idx, buf, val_token_idx);
			}
			if (type == 3) {
				return pj->add_item_type(val_buf_idx, val_next_buf_idx, buf, val_token_idx);
			}
			////std::cout << "chk 2";
			return;
		}

		void StructuredPtr::add_user_type(int64_t key_buf_idx, int64_t key_next_buf_idx, char* buf,
			_ValueType type, uint64_t key_token_idx, Arena* pool) {
			if (this->type == 1) {
				return arr->add_user_type(key_buf_idx, key_next_buf_idx, buf, type, key_token_idx, pool);
			}
			if (this->type == 2) {
				return obj->add_user_type(key_buf_idx, key_next_buf_idx, buf, type, key_token_idx, pool);
			}
			if (this->type == 3) {
				return pj->add_user_type(key_buf_idx, key_next_buf_idx, buf, type, key_token_idx, pool);
			}
			////std::cout << "chk 3";
			return;
		}

		void StructuredPtr::add_user_type(_ValueType type, Arena* pool) {
			if (this->type == 1) {
				return arr->add_user_type(type, pool);
			}
			if (this->type == 2) {
				return obj->add_user_type(type, pool);
			}
			if (this->type == 3) {
				return pj->add_user_type(type, pool);
			}
			////std::cout << "chk 4";
			return;
		}
		*/
		bool StructuredPtr::is_virtual() const {
			if (type == 1) {
				return arr->is_virtual();
			}
			if (type == 2) {
				return obj->is_virtual();
			}
			return false;
		}
		void StructuredPtr::set_parent(StructuredPtr p) {
			if (type == 1) {
				arr->set_parent(p);
			}
			else if (type == 2) {
				obj->set_parent(p);
			}
		}

		StructuredPtr StructuredPtr::get_parent() {
			StructuredPtr p;

			if (type == 1) {
				p = arr->get_parent();
			}
			if (type == 2) {
				p = obj->get_parent();
			}

			return p;
		}	
		
		void StructuredPtr::null_parent() {
			if (type == 1) {
				arr->null_parent();
			}
			if (type == 2) {
				obj->null_parent();
			}
		}

		std::ostream& operator<<(std::ostream& stream, const claujson::_Value& data) {

			if (false == data.is_valid()) {
				//std::cout << (int)data.type() << "\n";

				stream << "--not valid\n";
				return stream;
			}

			switch (data._type) {
			case claujson::_ValueType::INT:
				stream << data._int_val;
				break;
			case claujson::_ValueType::UINT:
				stream << data._uint_val;
				break;
			case claujson::_ValueType::FLOAT:
				stream << data._float_val;
				break;
			case claujson::_ValueType::STRING:
			case claujson::_ValueType::SHORT_STRING:
				stream << "\"" << (data._str_val.data()) << "\"";
				break;
			case claujson::_ValueType::BOOL:
				stream << data._bool_val;
				break;
			case claujson::_ValueType::NULL_:
				stream << "null";
				break;
			case claujson::_ValueType::ARRAY:
			{
				//	stream << "array_or_object";
				auto* x = data.as_array();
				if (x) {
					stream << "[ ";
					uint64_t sz = x->get_data_size();
					for (uint64_t i = 0; i < sz; ++i) {
						stream << x->get_value_list(i) << " ";
						if (i < sz - 1) {
							stream << " , ";
						}
					}
					stream << "]\n";
				}
				break;
			}
			case claujson::_ValueType::OBJECT:
			{
				auto* x = data.as_object();
				if (x) {
					stream << "{ ";
					uint64_t sz = x->get_data_size();
					for (uint64_t i = 0; i < sz; ++i) {
						stream << x->get_key_list(i) << " : ";
						stream << x->get_value_list(i) << " ";
						if (i < sz - 1) {
							stream << " , ";
						}
					}
					stream << "}\n";
				}
			}
			break;
			}

			return stream;
		}
	}

namespace claujson {


	claujson_inline StringView sub_route(StringView route, uint64_t found_idx, uint64_t new_idx) {
		if (found_idx + 1 == new_idx) {
			return ""sv;
		}
		return route.substr(found_idx + 1, new_idx - found_idx - 1);
	}
#if __cpp_lib_char8_t
	claujson_inline std::u8string_view sub_route(std::u8string_view route, uint64_t found_idx, uint64_t new_idx) {
		if (found_idx + 1 == new_idx) {
			return u8""sv;
		}
		return route.substr(found_idx + 1, new_idx - found_idx - 1);
	}
#endif
	claujson_inline bool to_uint_for_json_pointer(StringView x, uint64_t* val, _simdjson::internal::dom_parser_implementation* simdjson_imple) {
		const char* buf = x.data();
		uint64_t idx = 0;
		uint64_t idx2 = x.size();

		switch (x[0]) {
		case '0':
		case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
		{
			std::unique_ptr<uint8_t[]> copy;

			uint64_t temp[2] = { 0 };

			const uint8_t* value = reinterpret_cast<const uint8_t*>(buf + idx);

			{ // chk code...
				copy = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[idx2 - idx + _simdjson::_SIMDJSON_PADDING]); // x.size() + padding
				if (copy.get() == nullptr) { return false; } // cf) new Json?
				std::memcpy(copy.get(), &buf[idx], idx2 - idx);
				std::memset(copy.get() + idx2 - idx, ' ', _simdjson::_SIMDJSON_PADDING);
				value = copy.get();
			}
			auto x = simdjson_imple->parse_number(value, temp);

			if (x != _simdjson::SUCCESS) {
				log << warn << "parse number error. " << x << "\n";
				return false;
			}

			long long int_val = 0;
			unsigned long long uint_val = 0;
			//double float_val = 0;

			switch (static_cast<_simdjson::internal::tape_type>(temp[0] >> 56)) {
			case _simdjson::internal::tape_type::INT64:
				memcpy(&int_val, &temp[1], sizeof(uint64_t));
				*val = int_val;

				return true;
				break;
			case _simdjson::internal::tape_type::UINT64:
				memcpy(&uint_val, &temp[1], sizeof(uint64_t));
				*val = uint_val;

				return true;
				break;
			case _simdjson::internal::tape_type::DOUBLE:
				// error.
				return false;
				break;
			}
		}
		break;
		}

		return false;
	}
#if __cpp_lib_char8_t
	bool to_uint_for_json_pointer(std::u8string_view x, uint64_t* val, _simdjson::internal::dom_parser_implementation* simdjson_imple) {
		auto* buf = x.data();
		uint64_t idx = 0;
		uint64_t idx2 = x.size();

		switch (x[0]) {
		case '0':
		case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
		{
			std::unique_ptr<uint8_t[]> copy;

			uint64_t temp[2] = { 0 };

			const uint8_t* value = reinterpret_cast<const uint8_t*>(buf + idx);

			{ // chk code...
				copy = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[idx2 - idx + _simdjson::_SIMDJSON_PADDING]); // x.size() + padding
				if (copy.get() == nullptr) { return false; } // cf) new Json?
				std::memcpy(copy.get(), &buf[idx], idx2 - idx);
				std::memset(copy.get() + idx2 - idx, ' ', _simdjson::_SIMDJSON_PADDING);
				value = copy.get();
			}

			if (auto x = simdjson_imple->parse_number(value, temp)
				; x != _simdjson::SUCCESS) {
				log << warn << "parse number error. " << x << "\n";
				return false;
			}

			long long int_val = 0;
			unsigned long long uint_val = 0;
			//double float_val = 0;

			switch (static_cast<_simdjson::internal::tape_type>(temp[0] >> 56)) {
			case _simdjson::internal::tape_type::INT64:
				memcpy(&int_val, &temp[1], sizeof(uint64_t));
				*val = int_val;

				return true;
				break;
			case _simdjson::internal::tape_type::UINT64:
				memcpy(&uint_val, &temp[1], sizeof(uint64_t));
				*val = uint_val;

				return true;
				break;
			case _simdjson::internal::tape_type::DOUBLE:
				// error.
				return false;
				break;
			}
		}
		break;
		}

		return false;
	}
#endif

	Value::~Value() noexcept {
		//claujson::clean(x);
	}

	Document::~Document() noexcept {
		//claujson::clean(x);
		if (pool) {
			delete pool;
		}
	}

	claujson_inline 
	bool ConvertString(Arena* pool, claujson::_Value& data, const char* text, uint64_t len) {
		uint8_t sbuf[1024 + 1 + _simdjson::_SIMDJSON_PADDING];
		thread_local std::unique_ptr<uint8_t[]> ubuf; // todo - chk! thread_local?
		thread_local uint64_t ubuf_len = 0;
		uint8_t* string_buf = nullptr;

		if (len <= 1024) {
			string_buf = sbuf;
		}
		else {
			if (ubuf_len < len) {
				ubuf_len = len;
				ubuf = std::make_unique<uint8_t[]>(len + _simdjson::_SIMDJSON_PADDING);
			}
			string_buf = &ubuf[0];
		}
		auto* x = _simdjson::parse_string((const uint8_t*)text + 1, string_buf, false);
		if (x == nullptr) {
			return false; // CLAUJSON_FAIL(false, "Error in Convert for string");
		}
		else {
			*x = '\0';
			auto string_length = uint32_t(x - string_buf);
			data.set_str_in_parse(pool, reinterpret_cast<char*>(string_buf), string_length);
		}
		return true;
	}

	claujson_inline bool ConvertNumber(claujson::_Value& data, const char* text, uint64_t len, bool isFirst) {
		
		thread_local uint64_t copy_len = 0;
		thread_local std::unique_ptr<uint8_t[]> copy;

		uint64_t temp[2] = { 0 };

		const uint8_t* value = reinterpret_cast<const uint8_t*>(text);


		// todo : number -> fixed size? -> len <- limit... -> no new!
		if (isFirst) { // if this case may be root number -> chk.. visit_root_number. in tape_builder in simdjson.cpp
			if (copy_len < len) {
				copy = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[len + _simdjson::_SIMDJSON_PADDING]);
				copy_len = len;
			}
			if (copy.get() == nullptr) { return false; } // CLAUJSON_FAIL(false, "Error in Convert for new"); } // cf) new Json?
			std::memcpy(copy.get(), text, len);
			std::memset(copy.get() + len, ' ', _simdjson::_SIMDJSON_PADDING);
			value = copy.get();
		}

		auto x = _simdjson::parse_number(value, temp);

		if (x != _simdjson::SUCCESS) {
			log << warn << StringView((char*)value, 20) << "\n";
			log << warn << "parse number error. " << x << "\n";
			return false; //CLAUJSON_FAIL("parse number error. ");
			//throw "Error in Convert to parse number";
		}

		long long int_val = 0;
		unsigned long long uint_val = 0;
		double float_val = 0;

		switch (static_cast<_simdjson::internal::tape_type>(temp[0] >> 56)) {
		case _simdjson::internal::tape_type::INT64:
			memcpy(&int_val, &temp[1], sizeof(int64_t));

			data.set_int(int_val);
			break;
		case _simdjson::internal::tape_type::UINT64:
			memcpy(&uint_val, &temp[1], sizeof(uint64_t));

			data.set_uint(uint_val);
			break;
		case _simdjson::internal::tape_type::DOUBLE:
			memcpy(&float_val, &temp[1], sizeof(double));

			data.set_float(float_val);
			break;
		}

		return true;
	}

	claujson_inline
	claujson::_Value& Convert(Arena* pool, claujson::_Value& data, uint64_t buf_idx, uint64_t next_buf_idx, bool key,
		char* buf, uint64_t token_idx, bool& err) {
		
		//data.clear(true);

		int ch = buf[buf_idx];
		
		switch (ch) {
		case '"':
			if (ConvertString(pool, data, &buf[buf_idx], next_buf_idx - buf_idx)) {}
			else {
				goto ERR;
			}
			break;
		case '-':
		case '0':
		case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
		{
			if (ConvertNumber(data, &buf[buf_idx], next_buf_idx - buf_idx, token_idx == 0)) {}
			else {
				goto ERR;
			}

			break;
		}
		case 't':
		{
			if (!_simdjson::is_valid_true_atom(reinterpret_cast<uint8_t*>(&buf[buf_idx]), next_buf_idx - buf_idx)) {
				goto ERR; //CLAUJSON_FAIL(false, "Error in Convert for true");
			}

			data.set_bool(true);
		}
		break;
		case 'f':
			if (!_simdjson::is_valid_false_atom(reinterpret_cast<uint8_t*>(&buf[buf_idx]), next_buf_idx - buf_idx)) {
				goto ERR; //CLAUJSON_FAIL(false, "Error in Convert for false");
			}

			data.set_bool(false);
			break;
		case 'n':
			if (!_simdjson::is_valid_null_atom(reinterpret_cast<uint8_t*>(&buf[buf_idx]), next_buf_idx - buf_idx)) {
				goto ERR; //CLAUJSON_FAIL(false, "Error in Convert for null");
			}

			data.set_null();
			break;

		default:
			log << warn << "convert error : " << (int)buf[buf_idx] << " " << buf[buf_idx] << "\n";
			goto ERR; //CLAUJSON_FAIL("convert Error");
			//throw "Error in Convert : not expected";
		}

		//

		return data;
		//}

		//catch (const char* str) {
	ERR:
		//log << warn << str << "\n";
		//CLAUJSON_FAIL(str);
		err = true;
		return data;
	}

	//bool Structured::is_valid() const {
	//	return valid;
	//}

	//Structured::Structured(bool valid) : valid(valid) { }
	/*
	Structured::Structured() { }


	Structured::~Structured() {

	}

	
	uint64_t Structured::find(const _Value& key) const {
		if (!is_object() || !key.is_str()) { // } || !is_valid()) {
			return npos;
		}

		uint64_t len = get_data_size();
		for (uint64_t i = 0; i < len; ++i) {
			if (get_key_list(i) == key) {
				return i;
			}
		}

		return -1;
	}

	_Value& Structured::operator[](uint64_t idx) {
		if (idx >= get_data_size()) {
			return data_null;
		}
		return get_value_list(idx);
	}

	const _Value& Structured::operator[](uint64_t idx) const {
		if (idx >= get_data_size()) {
			return data_null;
		}
		return get_value_list(idx);
	}

	_Value& Structured::operator[](const _Value& key) { // if not exist key, then nothing.
		uint64_t idx = npos;
		if ((idx = find(key)) == npos) {
			return data_null;
		}

		return get_value_list(idx);
	}
	const _Value& Structured::operator[](const _Value& key) const { // if not exist key, then nothing.
		uint64_t idx = npos;
		if ((idx = find(key)) == npos) {
			return data_null;
		}

		return get_value_list(idx);
	}

	PtrWeak<Structured> Structured::get_parent() const {
		return parent;
	}

	bool Structured::change_key(const _Value& key, Value new_key) { // chk test...
		if (this->is_object() && key.is_str() && new_key.Get().is_str()) {
			auto idx = find(key);
			if (idx == npos) {
				return false;
			}

			get_key_list(idx) = std::move(new_key.Get());

			return true;
		}
		return false;
	}

	bool Structured::change_key(uint64_t idx, Value new_key) {
		if (this->is_object() && new_key.Get().is_str()) {
			if (idx == npos) {
				return false;
			}

			get_key_list(idx) = std::move(new_key.Get());

			return true;
		}
		return false;
	}

	_Value& Structured::get_value() {
		return data_null;
	}

	bool Structured::is_partial_json() const { return false; }

	bool Structured::is_user_type() const {
		return is_object() || is_array() || is_partial_json();
	}

	void Structured::set_parent(PtrWeak<Structured> j) {
		parent = j;
	}

	*/

	//Object::Object(bool valid) : Structured(valid) { }
		
	// class PartialJson, only used in class LoadData2.
		// todo - rename? PartialNode ?

	class StrStream {
	private:
		//std::string m_buffer;
		//fmt::memory_buffer m_buffer;
		_simdjson::builder::string_builder m_buffer;
		//char temp[4096];
	public:
		StrStream() {
			//
		}

	public:

		const char* buf() const {
			return m_buffer.view()->data();
		}

		uint64_t buf_size() const {
			return m_buffer.view()->size();
		}

		StrStream& add_start_object(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.start_object();
				m_buffer.append(' ');
			}
			else {
				m_buffer.start_object();
			}
			return *this;
		}

		StrStream& add_start_array(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.start_array();
				m_buffer.append(' ');
			}
			else {
				m_buffer.start_array();
			}
			return *this;
		}
		StrStream& add_end_object(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.end_object();
				m_buffer.append('\n');
			}
			else {
				m_buffer.end_object();
			}
			return *this;
		}
		StrStream& add_end_array(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.end_array();
				m_buffer.append('\n');
			}
			else {
				m_buffer.end_array();
			}
			return *this;
		}
		StrStream& add_colon(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.append_colon();
				m_buffer.append(' ');
			}
			else {
				m_buffer.append_colon();
			}
			return *this;
		}
		StrStream& add_comma(bool pretty) {
			if (pretty) {
				m_buffer.append(' ');
				m_buffer.append_comma();
				m_buffer.append(' ');
			}
			else {
				m_buffer.append_comma();
			}
			return *this;
		}

		void add_float(double x) {
			m_buffer.append(x);
		}

		StrStream& add_int(int64_t x) {
			m_buffer.append(x);

			//fmt::format_int fi(x);
			//m_buffer.append(fi.data(), fi.data() + fi.size());
			return *this;
		}

		StrStream& add_uint(uint64_t x) {
			m_buffer.append(x);

			//fmt::format_int fi(x);
			//m_buffer.append(fi.data(), fi.data() + fi.size());
			return *this;
		}

		StrStream& add_bool(bool x) {
			m_buffer.append(x);

			return *this;
		}

		StrStream& add_null() {
			m_buffer.append_null();

			return *this;
		}

		StrStream& add_str(const char* str, uint64_t len) {
			m_buffer.append('\"');
			m_buffer.escape_and_append({ str, len });
			m_buffer.append('\"');
			return *this;
		}
	};

	class LoadData2 {
	private:
		ThreadPool* pool;
	public:
		LoadData2(ThreadPool* pool) : pool(pool) {
			//
		}
	public:
		friend class LoadData;

		 uint64_t Size(Array* root) {
			if (root == nullptr) { return 0; }
			return _Size(root) + 1;
		 }
		 uint64_t Size(Object* root) {
			 if (root == nullptr) { return 0; }
			 return _Size(root) + 1;
		 }


		 uint64_t _Size(Array* root) {
			if (root == nullptr) {
				return 0;
			}
			

			uint64_t len = root->get_data_size();
			uint64_t x = 0;

			for (uint64_t i = 0; i < len; ++i) {
				{
					auto* ptr = root->get_value_list(i).as_array();
					if (ptr) {
						x += Size(ptr);
					}
				}
				{
					auto* ptr = root->get_value_list(i).as_object();
					if (ptr) {
						x += Size(ptr);
					}
				}
			}

			return x;

		}
		 uint64_t _Size(Object* root) {
			 if (root == nullptr) {
				 return 0;
			 }

			 uint64_t len = root->get_data_size();
			 uint64_t x = 0;

			 for (uint64_t i = 0; i < len; ++i) {
				 {
					 auto* ptr = root->get_value_list(i).as_array();
					 if (ptr) {
						 x += Size(ptr);
					 }
				 }
				 {
					 auto* ptr = root->get_value_list(i).as_object();
					 if (ptr) {
						 x += Size(ptr);
					 }
				 }
			 }

			 return x;

		 }

		 uint64_t Size2(const _Value& root) {
			if (!root.as_array() && !root.as_object()) {
				return 0;
			}

			// root is usertype. (is not primitive.)
			uint64_t len = 0;
			if (root.is_array()) {
				len = root.as_array()->get_data_size();
			}
			else if (root.is_object()) {
				len = root.as_object()->get_data_size();
			}
			uint64_t x = len;

			if (root.is_array() && len > 0) {
				x = x; // VALUE VALUE VALUE
			}
			else if (root.is_object() && len > 0) {
				x = x * 2; // KEY VALUE KEY VALUE
			}

			x += 2; // (ARRAY or OBJECT), END
			
			if (root.is_array()) {
				for (uint64_t i = 0; i < len; ++i) {
					if (root.as_array()->get_value_list(i).as_array()) {
						x -= 1;
						x += Size2(root.as_array()->get_value_list(i));
					}
					else if (root.as_array()->get_value_list(i).as_object()) {
						x -= 1;
						x += Size2(root.as_array()->get_value_list(i));
					}
				}
			}
			else if (root.is_object()) {
				for (uint64_t i = 0; i < len; ++i) {
					if (root.as_object()->get_value_list(i).as_array()) {
						x -= 1;
						x += Size2(root.as_object()->get_value_list(i));
					}
					else if (root.as_object()->get_value_list(i).as_object()) {
						x -= 1;
						x += Size2(root.as_object()->get_value_list(i));
					}
				}
			}

			return x;
		}

		// find n node.. , need rename..
		 void Find2(const _Value& root, const uint64_t n, uint64_t& idx, bool chk_hint, uint64_t& _len, std::vector<uint64_t>& offset,
			 std::vector<uint64_t>& offset2, std::vector<StructuredPtr>& out, std::vector<int>& hint) {
			if (idx >= n) {
				return;
			}

			offset[idx]--; // initial offset must >= 1

			if (offset[idx] == 0) {

				if (!out[idx]) {
					if (root.is_array()) {
						out[idx] = StructuredPtr(root.as_array());
					}
					else  if (root.is_object()) {
						out[idx] = StructuredPtr(root.as_object());
					}

					if (chk_hint) {
						hint[idx] = 1;
					}

					++idx;
					if (idx >= n) {
						return;
					}

					uint64_t sz = 0;
					if (root.is_array()) {
						sz = Size(out[idx - 1].arr);
					}
					else  if (root.is_object()) {
						sz = Size(out[idx - 1].obj);
					}

					if (_len < offset2[idx - 1] + sz - 1) {
						return;
					}

					_len = _len - (offset2[idx - 1] + sz - 1); // chk...

					if (_len <= 0) {
						return;
					}

					for (uint64_t k = idx; k < n; ++k) {
						offset[k] = _len / (n - idx + 1);
					}
					offset[n - 1] = _len - _len / (n - idx + 1) * (n - idx);

					for (uint64_t k = idx; k < n; ++k) {
						offset2[k] = offset[k];
					}
				}

				return;
			}

			uint64_t len = 0;
			if (root.is_array()) {
				len = root.as_array()->get_data_size();
			}
			else  if (root.is_object()) {
				len = root.as_object()->get_data_size();
			}

			for (uint64_t i = 0; i < len; ++i) {
				if (root.is_array() && root.as_array()->get_value_list(i).is_structured()) {

					Find2(root.as_array()->get_value_list(i), n, idx, i < len - 1, _len, offset, offset2, out, hint);

					if (idx >= n) {
						return;
					}
				}
				else if (root.is_object() && root.as_object()->get_value_list(i).is_structured()) {

					Find2(root.as_object()->get_value_list(i), n, idx, i < len - 1, _len, offset, offset2, out, hint);

					if (idx >= n) {
						return;
					}
				}
			}
		}


		 void Divide(Arena* pool, StructuredPtr pos, StructuredPtr& result) { // after pos.. -> to result.
			if (!pos.is_array() && !pos.is_object()) {
				return;
			}

			StructuredPtr pos_ = pos;

			StructuredPtr parent(pos.get_parent());
			
			PartialJson* out = new (std::nothrow) PartialJson(pool); //

			if (out == nullptr) {
				log << warn << "new error";
				return;
			}

			while (parent && !parent.is_partial_json()) { // parent && parent->is_partial_json() == false) {
				long long idx = 0;
				uint64_t len = parent.get_data_size();
				for (uint64_t i = 0; i < len; ++i) {
					if (parent.get_value_list(i).is_structured() && parent.get_value_list(i).as_structured() == pos_) {
						idx = i;
						break;
					}
				}
				
				//int a = clock();
				if (parent.is_array()) {
					out->arr_vec = parent.arr->arr_vec.Divide(idx + 1);
				}
				else {
					out->obj_data = parent.obj->obj_data.Divide(idx + 1);
				}
				/*
				for (uint64_t i = idx + 1; i < len; ++i) {
					if (parent.get_value_list(i).is_structured()) {
						if (parent.is_array()) {
							out->add_array_element(pool, std::move(parent.get_value_list(i)));
						}
						else {
							out->add_object_element(pool, std::move(parent.get_key_list(i)), std::move(parent.get_value_list(i)));
						}
					}
					else {
						if (parent.get_key_list(i).is_str() == false) {
							out->add_array_element(pool, std::move(parent.get_value_list(i)));
						}
						else { // out->is_object
							out->add_object_element(pool, std::move(parent.get_key_list(i)), std::move(parent.get_value_list(i)));
						}
					}
				}*/

				////std::cout << "chk.. " << clock() - a << "ms\n";
				{
					_Value vrt;
					if (parent.is_object()) {
						vrt = Object::MakeVirtual(pool);
						
						if (vrt.as_object() == nullptr) {
							delete out;
							log << warn << "new error";
							return;
						}
					}
					else if (parent.is_array()) { // parent->is_array()
						vrt = Array::MakeVirtual(pool);
					
						if (vrt.as_array() == nullptr) {
							delete out;
							log << warn << "new error";
							return;
						}
					}
					else { // PartialJson
						// none
					}

					StructuredPtr temp = vrt;

					uint64_t len = out->get_data_size();
					bool flag = false;
					if (len > 0 && out->get_value_list(0).is_virtual()) {
						if (temp.is_array()) {
							temp.add_array_element(pool, std::move(out->get_value_list(0)));
						}
						else {
							temp.add_object_element(pool, _Value(), std::move(out->get_value_list(0)));
						}
						--len;
						flag = true;
					}
					
					//

					if (temp.is_array()) {
						if (flag) {
							temp.arr->arr_vec.insert(pool, out->arr_vec.begin(), out->arr_vec.end());
						}
						else {
							temp.arr->arr_vec = std::move(out->arr_vec);
						}

						if (temp.arr->arr_vec.size() > 0) {
							uint64_t sz = temp.arr->arr_vec.size();
							for (uint64_t i = 0; i < sz; ++i) {
								auto p = temp.arr->arr_vec[i].as_structured_ptr();
								if (p) {
									p.set_parent(temp);
								}
							}
						}
					}
					else { // is_object
						if (flag) {
							temp.obj->obj_data.insert(pool, out->obj_data.begin(), out->obj_data.end());
						}
						else {
							temp.obj->obj_data = std::move(out->obj_data);
						}

						if (temp.obj->obj_data.size() > 0) {
							uint64_t sz = temp.obj->obj_data.size();
							for (uint64_t i = 0; i < sz; ++i) {
								auto p = temp.obj->obj_data[i].second.as_structured_ptr();
								if (p) {
									p.set_parent(temp);
								}
							}
						}
					}


					/*
					for (uint64_t i = 0; i < len; ++i) {
						if (out->get_value_list(i).is_structured()) {

							if (temp.is_array()) {
								temp.add_array_element(pool, std::move(out->get_value_list(i)));
							}
							else {
								if (out->get_value_list(i).is_virtual()) {
									temp.add_object_element(_Value(), std::move(out->get_value_list(i)));
								}
								else {
									temp.add_object_element(pool, std::move(out->get_key_list(i)), std::move(out->get_value_list(i)));
								}
							}
						}
						else {
							if (temp.is_object()) {
								temp.add_object_element(pool, std::move(out->get_key_list(i)),
									std::move(out->get_value_list(i)));
							}
							else {
								temp.add_array_element(pool, std::move(out->get_value_list(i)));
							}
						}
					}
					*/

					out->clear();
					out->add_array_element(pool, std::move(vrt));
				}

				//for (long long i = (long long)parent.get_data_size() - 1; i > idx; --i) {
				//	parent.erase(i);
				//}

				pos_ = parent;
				parent = parent.get_parent();
			}

			result = StructuredPtr(out);
		}

		std::vector<claujson::StructuredPtr> Divide2(Arena* pool, uint64_t n, claujson::_Value& j, my_vector<claujson::StructuredPtr>& result,
			 std::vector<int>& hint) {
			if (j.is_structured() == false) {
				return { };
			}

			if (n == 0) {
				return { };
			}
			auto a = std::chrono::steady_clock::now();
			uint64_t len = 0;
			
			if (j.is_array()) { len = Size(j.as_array()); }
			else if(j.is_object()) { len = Size(j.as_object()); }

			auto b= std::chrono::steady_clock::now();
			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a); 
			log << info << "size is " << dur.count() << "ms\n";
			if (len / n == 0) {
				return { };
			}

			std::vector<uint64_t> offset(n - 1);

			for (uint64_t i = 0; i < offset.size(); ++i) {
				offset[i] = len / n;
			}
			offset.back() = len - len / n * (n - 1);

			hint = std::vector<int>(n - 1);

			std::vector<claujson::StructuredPtr> pos(n);

			a = std::chrono::steady_clock::now();
			{
				uint64_t idx = 0;
				auto offset2 = offset;

				Find2(j, n - 1, idx, false, len, offset, offset2, pos, hint);
			}
			b = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
			log << info << "Find2 is " << dur.count() << "ms\n";

			for (uint64_t i = 0; i < n - 1; ++i) {
				if (!pos[i]) {
					return { };
				}
			}


			std::vector<StructuredPtr> temp_parent(n);
			{
				uint64_t i = 0;
				for (; i < n - 1; ++i) {

					if (i > 0 && temp_parent[i - 1] == nullptr) {
						for (uint64_t j = 0; j < i; ++j) {
							int op = 0;
							
							Merge2(pool, temp_parent[j], result[j], &temp_parent[j + 1], op);

						}

						for (uint64_t j = 0; j < result.size(); ++j) {
							if (result[j]) {
								result[j].Delete();
							}
						}

						return { };
					}

					Divide(pool, pos[i], result[i]);

					temp_parent[i] = pos[i].get_parent();

				}

				if (i > 0 && temp_parent[i - 1] == nullptr) {
					for (uint64_t j = 0; j < i; ++j) {
						int op = 0;
						
						Merge2(pool, temp_parent[j], result[j], &temp_parent[j + 1], op);
					}

					for (uint64_t j = 0; j < result.size(); ++j) {
						if (result[j]) {
							result[j].Delete();
						}
					}

					return { };
				}
			}


			return pos;
		}

		static MergeStatus Merge(Arena* pool, StructuredPtr next, StructuredPtr ut, StructuredPtr* ut_next)
		{
			// check!!
			while (ut.get_data_size() >= 1
				&& ut.get_value_list(0).is_structured() && (ut.get_value_list(0).is_virtual()))
			{
				ut = StructuredPtr(ut.get_value_list(0));
			}

			while (true) {

				class StructuredPtr _ut = ut;
				class StructuredPtr _next = next;

				//log << warn  << "chk\n";
				if (ut_next && _ut == *ut_next) { // chk_next_ut
					*ut_next = _next;

					log << info << "chked in merge...\n"; // special case!
				}

				if (_next.is_array() && _ut.is_object()) {
					log << warn << ("Error in Merge, next is array but child? is object");
					return MergeStatus::MERGE_ERROR;
				}
				if (_next.is_object() && _ut.is_array()) {
					log << warn << ("Error in Merge, next is object but child? is array");
					return MergeStatus::MERGE_ERROR;
				}

				int start_offset = 0;
				if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
					++start_offset;
				}

				bool e = !_next.MergeWith(pool, _ut, start_offset);
				if (e) {
					return MergeStatus::MERGE_ERROR;
				}

				if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
					//clean(_ut.get_value_list(0));
				}

				_ut.clear();

				ut = ut.get_parent();
				next = next.get_parent();


				if (next && ut) {
					//
				}
				else {
					// right_depth > left_depth
					if (!next && ut) {
						return MergeStatus::MERGE_RIGHT_DEEPER;
					}
					else if (next && !ut) {
						return MergeStatus::MERGE_LEFT_DEEPER;
					}

					return MergeStatus::MERGE_SAME;
				}
			}
		}

		MergeStatus Merge2(Arena* pool, StructuredPtr next, StructuredPtr ut, StructuredPtr* ut_next, int& op)
		{

			if (!ut) {
				*ut_next = next;
				return MergeStatus::MERGE_SAME;
			}

			// check!!
			while (ut.get_data_size() >= 1
				&& ut.get_value_list(0).is_structured() && (ut.get_value_list(0).is_virtual()))
			{
				ut = StructuredPtr(ut.get_value_list(0));
			}


			while (true) {
				//log << warn  << "chk\n";

				class StructuredPtr _ut = ut;
				class StructuredPtr _next = next;

				if (_next.is_array() && _ut.is_object()) {
					log << warn << ("Error in Merge2, next is array but child? is object");
					return MergeStatus::MERGE_ERROR;
				}
				if (_next.is_object() && _ut.is_array()) {
					log << warn << ("Error in Merge2, next is object but child? is array");
					return MergeStatus::MERGE_ERROR;
				}

				if (ut_next && _ut == (*ut_next)) {
					*ut_next = _next;
					log << info << "chked in merge2...\n";
				}

				int start_offset = 0;
				if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
					++start_offset;
				}

				bool e = !_next.MergeWith(pool, _ut, start_offset);
				if (e) {
					return MergeStatus::MERGE_ERROR;
				}
				if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
					//clean(_ut.get_value_list(0)); // chk?
				}

				_ut.clear();

				ut = ut.get_parent();
				next = next.get_parent();


				if (next && ut) {
					//
				}
				else {
					// right_depth > left_depth
					if (!next && ut) {
						return MergeStatus::MERGE_RIGHT_DEEPER;
					}
					else if (next && !ut) {
						return MergeStatus::MERGE_LEFT_DEEPER;
					}

					return MergeStatus::MERGE_SAME;
				}
			}
		}


		struct TokenTemp { // need to rename.
			// 
			int64_t buf_idx;  // buf_idx?
			int64_t next_buf_idx; // next_buf_idx?
			//Json
			uint64_t token_idx; // token_idx?
			//
			bool is_key = false;
		};

		static bool __LoadData(char* buf, uint64_t buf_len,
			_simdjson::internal::dom_parser_implementation* imple,
			int64_t token_arr_start, uint64_t token_arr_len, StructuredPtr _global,
			int start_state, int last_state, // this line : now not used..
			class StructuredPtr* next, uint64_t* count_vec,

			int* err, uint64_t no, Arena* pool)
		{
			if (token_arr_len <= 0) {
				return false;
			}

			// token_arr_len >= 1

			uint64_t left_no = token_arr_start;

			class StructuredPtr global = _global;

			uint64_t braceNum = 0;

			StructuredPtr nowUT = global; // use get_parent(), not my_vector<StructuredPtr>

			TokenTemp key;

			auto* p_0 = &imple->structural_indexes[0];
			auto* p_start = &imple->structural_indexes[token_arr_start];
			auto* p_end = &imple->structural_indexes[token_arr_start + token_arr_len];
			auto* p = &imple->structural_indexes[token_arr_start];

		chunk_start:

		start:
			{
				const char type = (buf[*p]);

				switch (type) {
				case ',':
				{
					++p; // pass comma.

					if (p >= p_end) {
						goto chunk_end;
					}

					bool is_key = p + 1 < p_end && buf[*(p + 1)] == ':';
					if (is_key) {
						goto object_element;
					}
					else {
						goto array_element;
					}
				}
				case '[':
					goto array_start;
				case '{':
					goto object_start;
				case ']':
					goto array_end;
				case '}':
					goto object_end;

				default: // first chunk!, only one item.
				{
					TokenTemp data;

					data.buf_idx = *p;
					data.token_idx = token_arr_start + (p - p_start);
					// p - p_0 <- idx
					if ((p + 1 - p_0) < imple->n_structural_indexes) {
						data.next_buf_idx = *(p + 1);
					}
					else {
						data.next_buf_idx = buf_len;
					}

					bool e = false;
					_Value _data;
					Convert(pool, _data, data.buf_idx, data.next_buf_idx, false, buf, data.token_idx, e);
					if (e) {
						CLAUJSON_FAIL(false, "not valid value");
					}
					nowUT.add_array_element(pool, std::move(_data));

					//nowUT.add_item_type(data.buf_idx, data.next_buf_idx, buf, data.token_idx, use_lex_string);

					++p;
				}
				goto chunk_end;
				}
			}
		array_start:
			{
				++p; // pass [

				if (key.is_key) {
					_Value _key;
					bool e = false;
					Convert(pool, _key, key.buf_idx, key.next_buf_idx, true, buf, key.token_idx, e);
					if (e) {
						CLAUJSON_FAIL(false, "not valid key");
					}

					_Value obj;
					obj = Array::Make(pool);

					nowUT.add_object_element(pool, std::move(_key), std::move(obj));

					key.is_key = false;
				}
				else {
					nowUT.add_array_element(pool, Array::Make(pool));
				}

				class StructuredPtr pTemp = nowUT.get_value_list(nowUT.get_data_size() - 1);

				braceNum++;

				/// initial new nestedUT.
				nowUT = pTemp;
				nowUT.reserve_data_list(pool, count_vec[left_no++]);
			}

			if (buf[*p] == ']') {
				goto array_end;
			}

		array_element:

			switch (buf[*p]) {
			case '{':
				goto object_start;
			case '[':
				goto array_start;
			default:
			{
				TokenTemp data;

				data.buf_idx = *p;
				data.token_idx = token_arr_start + (p - p_start);
				// p - p_0 <- idx
				if ((p + 1 - p_0) < imple->n_structural_indexes) {
					data.next_buf_idx = *(p + 1);
				}
				else {
					data.next_buf_idx = buf_len;
				}

				bool e = false;
				_Value _data;
				Convert(pool, _data, data.buf_idx, data.next_buf_idx, false, buf, data.token_idx, e);
				if (e) {
					CLAUJSON_FAIL(false, "not valid value");
				}
				nowUT.add_array_element(pool, std::move(_data));

				++p; // pass value

				// continue?
				const char type = (buf[*p]);

				switch (type) {
				case ',':
					++p; // pass comma 

					if (p >= p_end) {
						goto chunk_end;
					}

					goto array_element;
				case ']': goto array_end;
				default:
					goto error;
				}
			}
			}

		array_end:
			++p; // pass ]

			{
				if (braceNum == 0) {

					_Value _ut; // is v_array or v_object.

					_ut = Array::MakeVirtual(pool);

					StructuredPtr ut = _ut;
					uint64_t len = nowUT.get_data_size();
					ut.reserve_data_list(pool, len);

					if (len > 0 && nowUT.get_value_list(0).is_virtual()) {
						ut.add_array_element(pool, std::move(nowUT.get_value_list(0)));
						--len;
					}

					for (uint64_t i = 0; i < len; ++i) {
						if (nowUT.get_value_list(i).is_structured()) {
							ut.add_array_element(pool, std::move(nowUT.get_value_list(i)));
						}
						else {
							ut.add_array_element(pool, std::move(nowUT.get_value_list(i)));
						}
					}

					nowUT.clear();
					nowUT.add_array_element(pool, std::move(_ut)); // this nowUT is always PartialJson?
				}
				else {
					braceNum--;

					nowUT = nowUT.get_parent();
				}
			}

			if (p != p_end) {
				goto start;
			}
			else {
				goto chunk_end;
			}

		object_start:
			{
				++p; // pass {
				if (key.is_key) {
					_Value _key;
					bool e = false;
					Convert(pool, _key, key.buf_idx, key.next_buf_idx, true, buf, key.token_idx, e);
					if (e) {
						CLAUJSON_FAIL(false, "not valid key");
					}

					_Value obj;
					obj = Object::Make(pool);

					nowUT.add_object_element(pool, std::move(_key), std::move(obj));

					key.is_key = false;
				}
				else {
					nowUT.add_array_element(pool, Object::Make(pool));
				}



				class StructuredPtr pTemp = nowUT.get_value_list(nowUT.get_data_size() - 1);

				braceNum++;

				/// initial new nestedUT.
				nowUT = pTemp;
				nowUT.reserve_data_list(pool, count_vec[left_no++]);
			}

			if (buf[*p] == '}') {
				goto object_end;
			}

		object_element:
			// key
			{
				TokenTemp data;

				data.buf_idx = *p;
				data.token_idx = token_arr_start + (p - p_start);
				// p - p_0 <- idx
				if ((p + 1 - p_0) < imple->n_structural_indexes) {
					data.next_buf_idx = *(p + 1);
				}
				else {
					data.next_buf_idx = buf_len;
				}

				data.is_key = true;

				key = std::move(data);

				++p; // pass key
				++p; // pass :
			}
			// value
			switch (buf[*p]) {
			case '{':
				goto object_start;
			case '[':
				goto array_start;
			default:
			{
				TokenTemp data;

				data.buf_idx = *p;
				data.token_idx = token_arr_start + (p - p_start);
				// p - p_0 <- idx
				if ((p + 1 - p_0) < imple->n_structural_indexes) {
					data.next_buf_idx = *(p + 1);
				}
				else {
					data.next_buf_idx = buf_len;
				}

				_Value _key;
				{
					bool e = false;
					Convert(pool, _key, key.buf_idx, key.next_buf_idx, true, buf, key.token_idx, e);
					if (e) {
						CLAUJSON_FAIL(false, "not valid key");
					}
				}

				key.is_key = false;

				_Value _data;
				{
					bool e = false;
					Convert(pool, _data, data.buf_idx, data.next_buf_idx, false, buf, data.token_idx, e);
					if (e) {
						CLAUJSON_FAIL(false, "not valid value");
					}
				}
				nowUT.add_object_element(pool, std::move(_key), std::move(_data));

				//nowUT.add_item_type(key.buf_idx, key.next_buf_idx, data.buf_idx, data.next_buf_idx, buf, key.token_idx, data.token_idx, use_lex_string);
				key.is_key = false;
				++p; // pass value
			}
			}

		object_continue:
			// continue?
			{
				const char type = (buf[*p]);

				switch (type) {
				case ',':
					++p; // pass comma

					if (p >= p_end) {
						goto chunk_end;
					}
					goto object_element;
				case '}': goto object_end;
				default:
					goto error;
				}
			}

		object_end:
			++p;  // pass }

			{
				if (braceNum == 0) {

					_Value _ut; // is v_array or v_object.

					_ut = Object::MakeVirtual(pool);

					StructuredPtr ut = _ut;
					uint64_t len = nowUT.get_data_size();
					ut.reserve_data_list(pool, len);

					if (len > 0 && nowUT.get_value_list(0).is_virtual()) {
						ut.add_object_element(pool, _Value(), std::move(nowUT.get_value_list(0)));
						--len;
					}

					for (uint64_t i = 0; i < len; ++i) {
						if (nowUT.get_value_list(i).is_structured()) {
							if (nowUT.get_value_list(i).is_virtual()) {
								ut.add_object_element(pool, _Value(), std::move(nowUT.get_value_list(i)));
							}
							else {
								ut.add_object_element(pool, std::move(nowUT.get_key_list(i)), std::move(nowUT.get_value_list(i)));
							}
						}
						else {
							ut.add_object_element(pool, std::move(nowUT.get_key_list(i)),
								std::move(nowUT.get_value_list(i)));
						}
					}

					nowUT.clear();
					nowUT.add_array_element(pool, std::move(_ut)); // this nowUT is always PartialJson?
				}
				else {
					braceNum--;

					nowUT = nowUT.get_parent();
				}
			}

			if (p != p_end) {
				goto start;
			}
			else {
				goto chunk_end;
			}

		chunk_end:
			if (next) {
				*next = nowUT;
			}
			return true;

		error:
			*err = -100;

			log << warn << "error in Parse1\n";

			return false;
			/*
			for (auto* p = &imple->structural_indexes[token_arr_start]; p != p_end; ++p) {
				const char type = (buf[*p]);

				switch (type) {
				case ',':
					continue;
				default:
				{
					bool is_key = p + 1 < p_end && buf[*(p + 1)] == ':';

					{
						TokenTemp data;

						data.buf_idx = *p;
						data.token_idx = token_arr_start + (p - p_start);

						if ((p - p_0) + 1 < imple->n_structural_indexes) {
							data.next_buf_idx = *(p + 1); // input : valid json ( size > 1 ) <- so, p + 1 is also valid.
						}
						else {
							data.next_buf_idx = buf_len;
						}

						if (is_key) {
							data.is_key = true;

							key = std::move(data);

							++p; // pass key
						}
						else {

							if (key.is_key) {
								_Value _key;
								bool e = false;
								Convert(pool, _key, key.buf_idx, key.next_buf_idx, true, buf, key.token_idx, e);
								if (e) {
									CLAUJSON_FAIL(false, "not valid key");
								}
								_Value _data;
								Convert(pool, _data, data.buf_idx, data.next_buf_idx, false, buf, data.token_idx, e);
								if (e) {
									CLAUJSON_FAIL(false, "not valid value");
								}
								nowUT.add_object_element(pool, std::move(_key), std::move(_data));
								key.is_key = false;
							}
							else {
								bool e = false;
								_Value _data;
								Convert(pool, _data, data.buf_idx, data.next_buf_idx, false, buf, data.token_idx, e);
								if (e) {
									CLAUJSON_FAIL(false, "not valid value");
								}
								nowUT.add_array_element(pool, std::move(_data));
							}
						}
					}
				}
				break;
				case '{':
				case '[':
					// Left 1
				{ // object start, array start

					if (key.is_key) {
						_Value _key;
						bool e = false;
						Convert(pool, _key, key.buf_idx, key.next_buf_idx, true, buf, key.token_idx, e);
						if (e) {
							CLAUJSON_FAIL(false, "not valid key");
						}

						_Value arr_or_obj;
						if (type == '{') {
							arr_or_obj = Object::Make(pool);
						}
						else {
							arr_or_obj = Array::Make(pool);
						}
						nowUT.add_object_element(pool, std::move(_key), std::move(arr_or_obj));
						key.is_key = false;
					}
					else {
						_Value arr_or_obj;
						if (type == '{') {
							arr_or_obj = Object::Make(pool);
						}
						else {
							arr_or_obj = Array::Make(pool);
						}

						nowUT.add_array_element(pool, std::move(arr_or_obj)); // add_user_type(type == '{' ? _ValueType::OBJECT : _ValueType::ARRAY, pool);
					}

					class StructuredPtr pTemp = nowUT.get_value_list(nowUT.get_data_size() - 1);

					braceNum++;

					/// initial new nestedUT.
					nowUT = pTemp;
					nowUT.reserve_data_list(count_vec[left_no++]);
				}
				break;
				// Right 2
				case '}':
				case ']':
				{
					if (braceNum == 0) {

						_Value _ut; // is v_array or v_object.

						if (type == '}') {
							_ut = Object::MakeVirtual(pool);
						}
						else {
							_ut = Array::MakeVirtual(pool);
						}
						StructuredPtr ut = _ut;
						uint64_t len = nowUT.get_data_size();
						ut.reserve_data_list(len);

						if (len > 0 && nowUT.get_value_list(0).is_virtual()) {
							if (ut.is_array()) {
								ut.add_array_element(pool, std::move(nowUT.get_value_list(0)));
							}
							else { // ut->is_object()
								ut.add_object_element(_Value(), std::move(nowUT.get_value_list(0)));
							}
							--len;
						}

						for (uint64_t i = 0; i < len; ++i) {
							if (nowUT.get_value_list(i).is_structured()) {
								if (ut.is_array()) {
									ut.add_array_element(pool, std::move(nowUT.get_value_list(i)));
								}
								else { // ut->is_object()
									if (nowUT.get_value_list(i).is_virtual()) {
										ut.add_object_element(_Value(), std::move(nowUT.get_value_list(i)));
									}
									else {
										ut.add_object_element(pool, std::move(nowUT.get_key_list(i)), std::move(nowUT.get_value_list(i)));
									}
								}
							}
							else {
								if (ut.is_object()) {
									ut.add_object_element(pool, std::move(nowUT.get_key_list(i)),
										std::move(nowUT.get_value_list(i)));
								}
								else {
									ut.add_array_element(pool, std::move(nowUT.get_value_list(i)));
								}
							}
						}

						nowUT.clear();
						nowUT.add_array_element(pool, std::move(_ut)); // this nowUT is always PartialJson.
					}
					else {
						braceNum--;

						nowUT = nowUT.get_parent();

					}
				}
				break;

				}
			}

			if (next) {
				*next = nowUT;
			}

			return true; */

		}
		
		

		 int64_t FindDivisionPlace(char* buf, _simdjson::internal::dom_parser_implementation* imple, int64_t start, int64_t last)
		{
			for (int64_t a = start; a <= last; ++a) {
				auto& x = imple->structural_indexes[a]; //  token_arr[a];
				const _simdjson::internal::tape_type type = (_simdjson::internal::tape_type)buf[x];

				switch ((int)type) {
				case ',':
					return a ;
				default:
					break;
				}
			}
			return -1;
		}
		 // _global_memory_pool is not nullptr
		 bool _LoadData(_Value& global, Arena* _global_memory_pool, char* buf, uint64_t buf_len,

			_simdjson::internal::dom_parser_implementation* imple, int64_t& length,
			std::vector<int64_t>& start, uint64_t* count_vec,

			 uint64_t parse_num, State* s) // first, strVec.empty() must be true!!
		{	

			
			 int error_no = 0;

			 StructuredPtr _global;

			 if (s) {
				 //
			 }
			 else {
				 _global = new PartialJson(_global_memory_pool);
			 }

			 bool is_first = !s || s->is_first();
			 bool is_last = !s || s->is_last();

			std::vector<StructuredPtr> __global;
			std::vector<Arena*> memory_pool;
 
			CleanupGuard guard{ __global, _global, s, memory_pool };

			 {

				{
					uint64_t pivot_num = parse_num;
					
					{ 
					std::vector<int64_t> pivots;
					//const int64_t num = token_arr_len; //

					if (pivot_num > 0) {
						pivots.reserve(pivot_num + 1);

						pivots.push_back(start[0]);

						for (uint64_t i = 1; i < parse_num; ++i) {
							pivots.push_back(FindDivisionPlace(buf, imple, start[i], start[i + 1] - 1));
						}

						pivots.push_back(length);
					}
					else {
						pivots.push_back(start[0]);
						pivots.push_back(length);
					}

					std::sort(pivots.begin(), pivots.end());
					pivots.erase(std::unique(pivots.begin(), pivots.end()), pivots.end());

					std::vector<StructuredPtr> next(pivots.size() - 1);
					{
						memory_pool = std::vector<Arena*>(pivots.size() - 1);
						
						if (!s) {
							std::vector<std::vector<BlockManager<Arena::Block>>> divided = _global_memory_pool->DivideBlock();
							uint64_t i = 0;

							for (auto*& x : memory_pool) {
								if (i < divided[0].size()) {
									x = new Arena(divided[0][i].start_block, divided[0][i].last_block,
										divided[1][i].start_block, divided[1][i].last_block);
								}
								else {
									x = new Arena();
								}
								++i;
							}
						}
						else {
							memory_pool = s->get_pool(memory_pool.size());
						}

						__global = std::vector<StructuredPtr>(pivots.size() - 1);
						for (uint64_t i = 0; i < __global.size(); ++i) {
							__global[i] = (new PartialJson(memory_pool[i]));
						}

						std::vector<std::future<bool>> result(pivots.size() - 1);
						std::vector<int> err(pivots.size() - 1);

						auto a = std::chrono::steady_clock::now();
											
						for (size_t i = 0; i < result.size(); ++i) {
							int64_t _token_arr_len = pivots[i + 1] - pivots[i];

							result[i] = pool->enqueue(__LoadData, (buf), buf_len, (imple), pivots[i], _token_arr_len, (__global[i]), 0, 0,
								&next[i], count_vec,
								&err[i], i, memory_pool[i]);
						}

						bool error = false;

						for (size_t i = 0; i < result.size(); ++i) {
							error |= !result[i].get();
						}
						if (error) {
							CLAUJSON_FAIL(false, "error in parse1");
						}

						auto b = std::chrono::steady_clock::now();
						auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
						log << info << "parse1 " << dur.count() << "ms\n";

						// check..
						for (uint64_t i = 0; i < err.size(); ++i) {
							switch (err[i]) {
							case 0:
								break;
							default:
								CLAUJSON_FAIL(false, "error in parse1");
							}
						}

						// Merge

						{
							/*int i = 0;
							
							my_vector<int> chk(parse_num);
							auto x = next.begin();
							auto y = __global.begin();
							while (true) {
								if ((y)->get_data_size() == 0) {
									chk[i] = 1;
								}

								++x;
								++y;
								++i;

								if (x == next.end()) {
									break;
								}
							}
							*/
							uint64_t start = 0;
							uint64_t last = pivots.size() - 1 - 1;
							/*
							for (uint64_t i = 0; i < pivots.size() - 1; ++i) {
								if (chk[i] == 0) {
									start = i;
									break;
								}
							}

							for (uint64_t i = pivots.size() - 1; i > 0; --i) {
								if (chk[i - 1] == 0) {
									last = i - 1;
									break;
								}
							}
							*/

							if (is_first && __global[start].get_data_size() > 0 && __global[start].get_value_list(0).is_structured()
								&& (__global[start].get_value_list(0).is_virtual())) {
								log << warn << "not valid file1\n";
								CLAUJSON_FAIL(false, "error in merge");
							}
							if (is_last && next[last] && !(next[last].get_parent() == nullptr)) {
								log << warn << "not valid file2\n";
								CLAUJSON_FAIL(false, "error in merge");
							}

							if (!s) {
								MergeStatus err = Merge(_global_memory_pool, _global, __global[start], &next[start]);

								if (MergeStatus::MERGE_ERROR == err) {
									CLAUJSON_FAIL(false, "error in merge");
								}

								if ((MergeStatus::MERGE_RIGHT_DEEPER == err || (pivots.size() == 0 && MergeStatus::MERGE_LEFT_DEEPER == err))) {
									log << warn << "not valid file3\n";
									CLAUJSON_FAIL(false, "error in merge");
								}

								for (uint64_t i = start + 1; i <= last; ++i) {
									// linearly merge and error check...
									uint64_t before = i - 1;

									MergeStatus err = Merge(_global_memory_pool, next[before], __global[i], &next[i]);

									if (MergeStatus::MERGE_ERROR == err) {
										CLAUJSON_FAIL(false, "error in merge");
									}

									if (MergeStatus::MERGE_RIGHT_DEEPER == err) {
										log << warn << "chk " << i << " " << __global.size() << "\n";
										log << warn << "not valid file4\n";
										CLAUJSON_FAIL(false, "error in merge");
									}
									else if (i == last && MergeStatus::MERGE_LEFT_DEEPER == err) {
										log << warn << "not valid file5\n";
										CLAUJSON_FAIL(false, "error in merge");
									}
								}
							}
							else { // when s is not nullptr!
								MergeStatus err = s->merge(__global[start], &next[start]);

								if (MergeStatus::MERGE_ERROR == err) {
									CLAUJSON_FAIL(false, "error in merge");
								}

								if (is_first && (MergeStatus::MERGE_RIGHT_DEEPER == err || (pivots.size() == 0 && MergeStatus::MERGE_LEFT_DEEPER == err))) {
									log << warn << "not valid data1\n";
									CLAUJSON_FAIL(false, "error in merge");
								}

								for (uint64_t i = start + 1; i <= last; ++i) {
									// linearly merge and error check...
									uint64_t before = i - 1;

									MergeStatus err = s->merge(__global[i], &next[i]);

									if (MergeStatus::MERGE_RIGHT_DEEPER == err) {
										log << warn << "chk " << i << " " << __global.size() << "\n";
										log << warn << "not valid data2\n";
										CLAUJSON_FAIL(false, "error in merge");
									}
									else if (is_last && i == last && MergeStatus::MERGE_LEFT_DEEPER == err) {
										log << warn << "not valid data3\n";
										CLAUJSON_FAIL(false, "error in merge");
									}
								}
							}

							if (!s && _global.get_data_size() > 1) { // bug fix..
								log << warn << "not valid file6\n";
								CLAUJSON_FAIL(false, "error in merge");
							}

							if (!s) {
								_global_memory_pool->link_from(memory_pool[start]);
								memory_pool[start] = nullptr;
								//memory_pool[start] = nullptr;
								for (uint64_t i = start + 1; i <= last; ++i) {
									/* if (chk[i]) { delete memory_pool[i]; memory_pool[i] = nullptr; continue; } */
									_global_memory_pool->link_from(memory_pool[i]);
									memory_pool[i] = nullptr;
								}
							}
							else {
								s->set_pool(memory_pool);
							}

						}

						//catch (...) {
							//throw "in Merge, error";
						//	return false;
						//}
						//

						auto c = std::chrono::steady_clock::now();
						auto dur2 = std::chrono::duration_cast<std::chrono::milliseconds>(c - b);
						log << info << "parse2 " << dur2.count() << "ms\n";
						}
					}
					auto a = std::chrono::steady_clock::now();

					if (!s) {
						if (_global.get_value_list(0).is_structured()) {
							StructuredPtr x = _global.get_value_list(0);
							x.set_parent({});
						}

						global = std::move(_global.get_value_list(0));
						_global.clear();
					}

					auto b = std::chrono::steady_clock::now();
					auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);

					log << info << "chk " << dur.count() << "ms\n";

					//	log << warn  << std::chrono::steady_clock::now() - a__ << "ms\n";
				}
				//	log << warn  << std::chrono::steady_clock::now() - a__ << "ms\n";
				/*
				for (uint64_t i = 0; i < __global.size(); ++i) {
					if (__global[i]) {
						__global[i].Delete();
					}
				}
				if (!s && _global) {
					_global.Delete();
				}
				*/
				return true;
			}
			
			/*
				log << warn << "merge error " << err << "\n";
				//CLAUJSON_FAIL("Merge Error"sv);
				for (uint64_t i = 0; i < __global.size(); ++i) {
					if (__global[i]) {
						__global[i].Delete();
					}
				}
				if (!s && _global) {
					_global.Delete();
				}
				for (uint64_t i = 0; i < memory_pool.size(); ++i) {
					if (memory_pool[i]) {
						delete memory_pool[i];
					}
				}
				return false;
				*/
		}
		 bool parse(_Value& global, Arena* _global_memory_pool ,char* buf, uint64_t buf_len,

			_simdjson::internal::dom_parser_implementation* imple,
			int64_t length, std::vector<int64_t>& start, uint64_t* count_vec, 

			 uint64_t thr_num, State* s) {

			return _LoadData(global, _global_memory_pool, buf, buf_len, imple, length, start, count_vec,

				thr_num, s);
		}

	private:
		//                         
		 static void _write(StrStream& stream, const _Value& data, std::vector<StructuredPtr>& chk_list, const int depth, bool pretty);
		 static void _write(StrStream& stream, const _Value& data, const int depth, bool pretty); 
		 static void _write2(StrStream& stream, const _Value& data, std::vector<StructuredPtr>& chk_list, const int depth, bool pretty); // for test

		 static void write_(StrStream& stream, const _Value& global, StructuredPtr temp, bool pretty, bool hint);

	public:
		// test?... just Data has one element 
		 void write(const std::string& fileName, const _Value& global, bool pretty, bool hint = false);

		 void write(std::ostream& stream, const _Value& data, bool pretty);

		 std::string write_to_str(const _Value& data, bool pretty);
		 std::string write_to_str2(const _Value& data, bool pretty);

		 void write_parallel(Arena* pool, const std::string& fileName, _Value& j, uint64_t thr_num, bool pretty);
		 void write_parallel2(const std::string& fileName, const _Value& j, uint64_t thr_num, bool pretty);

	};

	/*
	claujson_inline void _write_string(StrStream& stream, char ch) {


		switch (ch) {
		case '\\':
			stream.add_3("\\\\", 2);
			break;
		case '\"':
			stream.add_3("\\\"", 2);
			break;
		case '\n':
			stream.add_3("\\n", 2);
			break;
		case '\b':
			stream.add_3("\\b", 2);
			break;
		case '\f':
			stream.add_3("\\f", 2);
			break;
		case '\r':
			stream.add_3("\\r", 2);
			break;
		case '\t':
			stream.add_3("\\t", 2);
			break;
		default:
		{
			int code = ch;
			if ((code >= 0 && code < 0x20) || code == 0x7F)
			{
				char buf[] = "\\uDDDD";
				snprintf(buf + 2, 5, "%04X", code);
				stream.add_3(buf, 6);
			}
			else {
				char buf[] = { ch, '\0' };
				stream.add_3(buf, 1);
			}
		}
		}
	}*/

	claujson_inline void write_string(StrStream& stream, const StringView str) {
		stream.add_str(str.data(), str.size());
	}

	static  const StringView str_open_array[] = { "["sv, " [ \n"sv,  };
	static     const StringView str_open_object[] = { "{"sv, " { \n"sv,  };
	static    const StringView str_close_array[] = { "]"sv, " ] \n"sv, };
	static     const StringView str_close_object[] = { "}"sv, " } \n"sv, };
	static     const StringView str_comma[] = { ","sv, " , "sv };
	static     const StringView str_colon[] = { ":"sv, " : "sv };
	static     const StringView str_space[] = { ""sv, " "sv };

	claujson_inline void write_primitive(StrStream& stream, const _Value& x) {
		// todo - change to switch case
		if (x.is_str()) {
			write_string(stream, StringView(x.str_val().data(), x.str_val().size()));
		}
		else {
			switch (x.type()) {
			case _ValueType::BOOL:
				stream.add_bool(x.bool_val());
				break;
			case _ValueType::FLOAT:
				stream.add_float(x.float_val());
				break;
			case _ValueType::INT:
				stream.add_int(x.int_val());
				break;
			case _ValueType::UINT:
				stream.add_uint(x.uint_val());
				break;
			case _ValueType::NULL_:
				stream.add_null();
				break;
			default:
				break;
			}
		}
	}
	std::string LoadData2::write_to_str(const _Value& global, bool pretty) {
		StrStream stream;

		if (global.is_structured()) {
			bool is_arr = global.is_array();

			if (is_arr) {
				stream.add_start_array(pretty);
				//stream.add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty? 1 : 0].size());
			}
			else {
				stream.add_start_object(pretty);
				
				//stream.add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size());
			}

			_write(stream, global, 0, pretty);

			if (is_arr) {
				stream.add_end_array(pretty);
				//stream.add_3(str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size());
			}
			else {
				stream.add_end_object(pretty);
				
				//stream.add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size());
			}

		}
		else {
			auto& x = global;
			write_primitive(stream, x);
		}

		return std::string(stream.buf(), stream.buf_size());
	}

		//                           
	void LoadData2::_write(StrStream& stream, const _Value& data, std::vector<StructuredPtr>& chk_list, const int depth, bool pretty) {
		StructuredPtr ut;

		if (data.is_structured()) {
			ut = StructuredPtr(data);
		}
		else {
			return;
		}

		if (ut && ut.is_object()) {
			uint64_t len = ut.get_data_size();
			for (uint64_t i = 0; i < len; ++i) {
				if (ut.get_value_list(i).is_structured()) {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {
						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));

						{
							stream.add_colon(pretty); // (':'); // add_3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size());
						}
					}
					else {
						//log << warn  << "Error : no key\n";
					}

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty);
						//stream.add_3(str_open_object[pretty? 1 : 0].data(), str_open_object[pretty? 1 : 0].size()); // "{";
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty);
						//stream.add_3(str_open_array[pretty? 1 : 0].data(), str_open_array[pretty? 1 : 0].size()); // "[";
					}

					_write(stream, ut.get_value_list(i), chk_list, depth + 1, pretty);

					if (y.is_object() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
						stream.add_end_object(pretty);
						//stream.add_3(str_close_object[pretty? 1 : 0].data(), str_close_object[pretty? 1 : 0].size()); // "}";
					}
					else if (y.is_array() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
						stream.add_end_array(pretty);
						//stream.add_3(str_close_array[pretty? 1 : 0].data(), str_close_array[pretty? 1 : 0].size()); // "]";
					}
				}
				else {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {
						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));

						{
							stream.add_colon(pretty); // (':'); // add_3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size()); // " : ";
						}
					}

					{
						auto& x = ut.get_value_list(i);

						write_primitive(stream, x);
					}
				}

				if (i < ut.get_data_size() - 1) {
					stream.add_comma(pretty); // add_char([add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size()); // ",";
				}
			}
		}
		else if (ut && ut.is_array()) {
			uint64_t len = ut.get_data_size();
			for (uint64_t i = 0; i < len; ++i) {
				if (ut.get_value_list(i).is_structured()) {

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size()); // "{";
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size()); // "[";
					}

					_write(stream, ut.get_value_list(i), chk_list, depth + 1, pretty);

					y = ((StructuredPtr)(ut.get_value_list(i)));


					if (y.is_object() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
						stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size()); // "}";
					}
					else if (y.is_array() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
						stream.add_end_array(pretty); // add_3(str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size()); // "]";
					}

				}
				else {
					auto& x = ut.get_value_list(i);


					write_primitive(stream, x);
				}

				if (i < ut.get_data_size() - 1) {
					stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size()); // ",";
				}
			}
		}
		else if (data.is_valid()) { // valid
			auto& x = data;

			write_primitive(stream, x);
		}
	}

	void LoadData2::_write(StrStream& stream, const _Value& data, const int depth, bool pretty) {
		StructuredPtr ut;

		if (data.is_structured()) {
			ut = StructuredPtr(data);
		}
		else {
			return;
		}

		if (ut && ut.is_object()) {
			uint64_t len = ut.get_data_size();
			for (uint64_t i = 0; i < len; ++i) {
				if (ut.get_value_list(i).is_structured()) {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {


						uint64_t len = x.str_val().size();

						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));


						{
							stream.add_colon(pretty); // add_3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size()); // " : ";
						}
					}
					else {
						//log << warn  << "Error : no key\n"; // chk...
					}

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size());
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size());
					}

					_write(stream, ut.get_value_list(i), depth + 1, pretty);

					if (y.is_object()) {
						stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size());
					}
					else if (y.is_array()) {
						stream.add_end_array(pretty); // (str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size());
					}
				}
				else {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {
				

						uint64_t len = x.str_val().size();
						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));




						{
							stream.add_colon(pretty); // _3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size());
						}
					}

					{
						auto& x = ut.get_value_list(i);

						write_primitive(stream, x);
					}
				}

				if (i < ut.get_data_size() - 1) {
					stream.add_comma(pretty); // 3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
				}
			}
		}
		else if (ut && ut.is_array()) {
			uint64_t len = ut.get_data_size();
			for (uint64_t i = 0; i < len; ++i) {
				if (ut.get_value_list(i).is_structured()) {

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size());
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size());
					}

					_write(stream, ut.get_value_list(i), depth + 1, pretty);

					y = StructuredPtr(ut.get_value_list(i));


					if (y.is_object()) {
						stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size());
					}
					else if (y.is_array()) {
						stream.add_end_array(pretty); // add_3(str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size());
					}

				}
				else {
					auto& x = ut.get_value_list(i);

					write_primitive(stream, x);
				}

				if (i < ut.get_data_size() - 1) {
					stream.add_comma(pretty); // 3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
				}
			}
		}
		else if (data.is_valid()) { // valid
			auto& x = data;

			write_primitive(stream, x);
		}
	}

	void LoadData2::_write2(StrStream& stream, const _Value& data, std::vector<StructuredPtr>& chk_list, const int depth, bool pretty) {
		StructuredPtr _ut;

		if (data.is_structured()) {
			_ut = StructuredPtr(data);
		}
		else {
			write_primitive(stream, data);
			return;
		}

		std::vector<int64_t> _idx_stack; _idx_stack.reserve(1024);
		std::vector<StructuredPtr> _stack; _stack.reserve(1024);
		_stack.push_back(_ut); _idx_stack.push_back(0);

		while (_stack.empty() == false) {
			StructuredPtr ut = _stack.back();
			_idx_stack.back()++;
			if (_idx_stack.back() > ut.get_data_size()) {
				_idx_stack.pop_back();
				_stack.pop_back();

				if (_stack.empty()) {
					break;
				}

				const auto& y = _stack.back().get_value_list(_idx_stack.back() - 1);

				if (y.is_object() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
					stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size()); // "}";
				}
				else if (y.is_array() && std::find(chk_list.begin(), chk_list.end(), y) == chk_list.end()) {
					stream.add_end_array(pretty); // add_3(str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size()); // "]";
				}

				const int64_t i = _idx_stack.back() - 1;
				if (i < _stack.back().get_data_size() - 1) {
					stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
				}

				continue;
			}

			if (ut && ut.is_object()) {
				uint64_t len = ut.get_data_size();
				const int64_t i = _idx_stack.back() - 1;
				if (ut.get_value_list(i).is_structured()) {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {
						uint64_t len = x.str_val().size();

						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));

						{
							stream.add_colon(pretty); // add_3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size()); // " : ";
						}
					}
					else {
						//log << warn  << "Error : no key\n"; // chk...
					}

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size()); // "{";
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size()); // "[";
					}

					_stack.push_back(ut.get_value_list(i));
					_idx_stack.push_back(0);
				}
				else {
					auto& x = ut.get_key_list(i);

					if (x.is_str()) {

						uint64_t len = x.str_val().size();
						write_string(stream, StringView(x.str_val().data(), x.str_val().size()));

						{
							stream.add_colon(pretty); // add_3(str_colon[pretty ? 1 : 0].data(), str_colon[pretty ? 1 : 0].size());
						}
					}

					{
						auto& x = ut.get_value_list(i);

						write_primitive(stream, x);

						if (i < ut.get_data_size() - 1) {
							stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
						}
					}
				}

			}
			else if (ut && ut.is_array()) {
				uint64_t len = ut.get_data_size();
				const int64_t i = _idx_stack.back() - 1;
				if (ut.get_value_list(i).is_structured()) {

					auto y = (StructuredPtr(ut.get_value_list(i)));

					if (y.is_object() && y.is_virtual() == false) {
						stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size()); // "{";
					}
					else if (y.is_array() && y.is_virtual() == false) {
						stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size()); // "[";
					}

					_stack.push_back(ut.get_value_list(i));
					_idx_stack.push_back(0);
				}
				else {
					auto& x = ut.get_value_list(i);

					write_primitive(stream, x);

					if (i < ut.get_data_size() - 1) {
						stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
					}
				}
			}
			else {
				//
			}
		}
	}

	// todo... just Data has one element 
	void LoadData2::write(const std::string& fileName, const _Value& global, bool pretty, bool hint) {
		StrStream stream;

		if (global.is_structured()) {
			if (hint) {
				stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
			}
			bool is_arr = global.is_array();

			if (is_arr) {
				stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size());
			}
			else {
				stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size());
			}

			_write(stream, global, 1, pretty);

			if (is_arr) {
				stream.add_end_array(pretty); // (str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size());
			}
			else {
				stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size());
			}

		}
		else {
			if (hint) {
				stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
			}
			auto& x = global;

			write_primitive(stream, x);
		}

		std::ofstream outFile;
		outFile.open(fileName, std::ios::binary); // binary!
		if (outFile) {
			outFile.write(stream.buf(), stream.buf_size());
			outFile.close();
		}
	}

	void LoadData2::write(std::ostream& stream, const _Value& data, bool pretty) {
		StrStream str_stream;
		_write(str_stream, data, 0, pretty);
		stream << StringView(str_stream.buf(), str_stream.buf_size());
	}

	void LoadData2::write_(StrStream& _stream, const _Value& global, StructuredPtr temp, bool pretty, bool hint) {
		StrStream stream = std::move(_stream);
		std::vector<StructuredPtr> chk_list; // point for division?, virtual nodes? }}}?

		{
			while (temp) {
				chk_list.push_back(temp);
				temp = temp.get_parent();
			}
		}

		if (global.is_structured()) {
			if (hint) {
				stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size()); // stream << ",";
			}

			StructuredPtr j = global;


			if (j.is_array() && j.is_virtual() == false) {
				stream.add_start_array(pretty); // add_3(str_open_array[pretty ? 1 : 0].data(), str_open_array[pretty ? 1 : 0].size());
			}
			else if (j.is_object() && j.is_virtual() == false) {
				stream.add_start_object(pretty); // add_3(str_open_object[pretty ? 1 : 0].data(), str_open_object[pretty ? 1 : 0].size());
			}

			_write2(stream, global, chk_list, 1, pretty);

			if (j.is_array() && std::find(chk_list.begin(), chk_list.end(), j) == chk_list.end()) {
				stream.add_end_array(pretty); // add_3(str_close_array[pretty ? 1 : 0].data(), str_close_array[pretty ? 1 : 0].size());
			}
			else if (j.is_object() && std::find(chk_list.begin(), chk_list.end(), j) == chk_list.end()) {
				stream.add_end_object(pretty); // add_3(str_close_object[pretty ? 1 : 0].data(), str_close_object[pretty ? 1 : 0].size());
			}
		}
		else {
			if (hint) {
				stream.add_comma(pretty); // add_3(str_comma[pretty ? 1 : 0].data(), str_comma[pretty ? 1 : 0].size());
			}

			auto& x = global;

			write_primitive(stream, x);
		}

		_stream = std::move(stream);
	}


	void LoadData2::write_parallel(Arena* memory_pool, const std::string& fileName, _Value& j, uint64_t thr_num, bool pretty) {

		if (!j.is_structured()) {
			write(fileName, j, pretty, false);
			return;
		}

		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);

		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		if (thr_num == 1) {
			write(fileName, j, pretty, false);
			return;
		}

		//my_vector<claujson::StructuredPtr> temp(thr_num, nullptr); //
		std::vector<claujson::StructuredPtr> temp_parent(thr_num);
		
		auto a = std::chrono::steady_clock::now();
		
		std::vector<claujson::StructuredPtr> result(thr_num - 1);

		std::vector<int> hint(thr_num - 1);
		bool quit = false;

		std::vector<claujson::StructuredPtr> pos(thr_num);

		std::vector<claujson::StrStream> stream(thr_num);

		//my_vector<std::thread> thr(thr_num);
		std::vector<std::future<void>> thr_result(thr_num);

		//temp = Divide2(thr_num, j, result, hint);
		
		{	
			auto n = thr_num;
			while (true) {
				if (j.is_structured() == false) {
					quit = true;
					break;
				}

				auto a = std::chrono::steady_clock::now();
				uint64_t len = 0;
				if (j.is_array()) {
					len = Size(j.as_array());
				}
				else if (j.is_object()) {
					len = Size(j.as_object());
				}
				auto b = std::chrono::steady_clock::now();
				auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
				log << info << "size is " << dur.count() << "ms\n";
				a = std::chrono::steady_clock::now();
				if (len / n == 0) {
					quit = true;
					break;
				}

				std::vector<uint64_t> offset(n - 1);

				for (uint64_t i = 0; i < offset.size(); ++i) {
					offset[i] = len / n;
				}
				offset.back() = len - len / n * (n - 1);

				hint = std::vector<int>(n - 1);

				std::vector<claujson::StructuredPtr> pos(n);

				a = std::chrono::steady_clock::now();
				{
					uint64_t idx = 0;
					auto offset2 = offset;

					Find2(j, n - 1, idx, false, len, offset, offset2, pos, hint);
				}
				b = std::chrono::steady_clock::now();
				dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
				log << info << "Find2 is " << dur.count() << "ms\n";

				for (uint64_t i = 0; i < n - 1; ++i) {
					if (!pos[i]) {
						quit = true;
					}
				}

				if (quit) {
					break;
				}
				a = std::chrono::steady_clock::now();
				{
					uint64_t i = 0;
					for (; i < n - 1; ++i) {

						if (i > 0 && temp_parent[i - 1] == nullptr) {

							for (uint64_t j = 0; j < i; ++j) {
								thr_result[j].get();
							}

							for (uint64_t j = 0; j < i; ++j) {
								int op = 0;

								Merge2(memory_pool, temp_parent[j], result[j], &temp_parent[j + 1], op);

							}

							for (uint64_t j = 0; j < result.size(); ++j) {
								if (result[j]) {
									result[j].Delete();
								}
							}
							quit = true;
							break;
						}

						Divide(memory_pool, pos[i], result[i]);

						temp_parent[i] = pos[i].get_parent();

						// chk....-2024.04.21 with json explorer?
						if (pos[i] == j) {
							temp_parent[i] = nullptr;
						}

						if (i == 0) {
							thr_result[0] = pool->enqueue(write_, std::ref(stream[0]), std::cref(j), temp_parent[0], pretty, (false));
						}
						else {
							thr_result[i] = pool->enqueue(write_, std::ref(stream[i]), std::cref(result[i - 1].get_value_list(0)), temp_parent[i], pretty, (hint[i - 1]));
						}
					}

					if (quit) {
						break;
					}

					if (i > 0 && temp_parent[i - 1] == nullptr) {
						for (uint64_t j = 0; j < i; ++j) {
							for (uint64_t j = 0; j < i; ++j) {
								thr_result[j].get();
							}

							int op = 0;

							Merge2(memory_pool, temp_parent[j], result[j], &temp_parent[j + 1], op);


						}

						for (uint64_t j = 0; j < result.size(); ++j) {
							if (result[j]) {
								result[j].Delete();
							}
						}

						quit = true;
						break;
					}

					thr_result[i] = pool->enqueue(write_, std::ref(stream[i]), 
						std::cref(result[i - 1].get_value_list(0)), temp_parent[i], pretty, (hint[i - 1]));
				}

				break;
			}
		}
		if (quit) {
			write(fileName, j, pretty, false);
			return;
		}

		auto b = std::chrono::steady_clock::now();
		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);

		log << info << "divide... " << dur.count() << "ms\n";
		//if (temp.size() == 1 && temp[0] == nullptr) {
		//	write(fileName, j, pretty, false);
		//	return;
		//}
		//auto& temp  = result;
		//for (uint64_t i = 0; i < temp.size() - 1; ++i) {
		//	temp_parent[i] = temp[i]->get_parent();
		//}

		a = std::chrono::steady_clock::now();

		//	thr_result[0] = pool->enqueue(write_, std::ref(stream[0]), std::cref(j), temp_parent[0], pretty, (false));

		//	for (uint64_t i = 1; i < thr_num; ++i) {
		//		thr_result[i] = pool->enqueue(write_, std::ref(stream[i]), std::cref(result[i - 1]->get_value_list(0)), temp_parent[i], pretty, (hint[i - 1]));
		//	}

		for (uint64_t i = 0; i < thr_num; ++i) {
			thr_result[i].get();
		}

		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);

		log << info << "write_ " << dur.count() << "ms\n";
		a = std::chrono::steady_clock::now();
		int op = 0;

		Merge2(memory_pool, temp_parent[0], result[0], &temp_parent[1], op);

		for (uint64_t i = 1; i < thr_num - 1; ++i) {
			Merge2(memory_pool, temp_parent[i], result[i], &temp_parent[i + 1], op);
			op = 0;
		}
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);

		log << info << "merge " << dur.count() << "ms\n";

		for (uint64_t i = 0; i < result.size(); ++i) {
			if (result[i]) {
				result[i].Delete();
			}
		}
		a = std::chrono::steady_clock::now();
		std::ofstream outFile(fileName, std::ios::binary);
		if (outFile) {
			for (uint64_t i = 0; i < stream.size(); ++i) {
				outFile.write(stream[i].buf(), stream[i].buf_size());
			}

			outFile.close();
		}
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "write to file " << dur.count() << "ms\n";
	}

	class JsonView {
	public:
		Pointer value;
		//const _Value* value;
		//int32_t type; // enum? 0 - ARRAY, 1 - OBJECT, 2 - KEY, 3 - VALUE, 4 - END_ARRAY, 5 - END_OBJECT, 6 - -1
	};

	JsonView* _run(JsonView* view_arr, const _Value* x);

	JsonView* run(JsonView* view_arr, const _Value* x) {
		auto* view_arr2 = _run(view_arr, x);
		if (view_arr == view_arr2) {
			return nullptr;
		}
		view_arr2->value = Pointer(view_arr2->value.use(), 1, 2);
		return view_arr2;
	}
	JsonView* _run(JsonView* view_arr, const _Value* x) {
		if (x == nullptr) {
			return view_arr;
		}

		if (x->is_array()) {
			// ARRAY
			JsonView* start = view_arr;
			(*view_arr).value = Pointer((void*)x, 0, 0);
			++view_arr;
			uint64_t sz = x->as_array()->get_data_size();
			for (uint64_t i = 0; i < sz; ++i) {
				if (x->as_array()->get_value_list(i).is_structured()) {
					view_arr = _run(view_arr, &x->as_array()->get_value_list(i));
				}
				else {
					(*view_arr).value = Pointer{ (void*)&x->as_array()->get_value_list(i), 0, 3 };
					++view_arr;
				}
			}
			(*view_arr).value = Pointer{ nullptr, 1, 0 };
			++view_arr;
		}
		else if (x->is_object()) {
			// OBJECT
			JsonView* start = view_arr;
			(*view_arr).value = Pointer{ (void*)x, 0, 1 };
			++view_arr;
			uint64_t sz = x->as_object()->get_data_size();
			for (uint64_t i = 0; i < sz; ++i) {
				(*view_arr).value = Pointer{ (void*)&x->as_object()->get_const_key_list(i), 0, 2 };
				++view_arr;

				if (x->as_object()->get_value_list(i).is_structured()) {
					view_arr = _run(view_arr, &x->as_object()->get_value_list(i));
				}
				else {
					(*view_arr).value = Pointer{ (void*)&x->as_object()->get_value_list(i), 0, 3 };
					++view_arr;
				}
			}
			(*view_arr).value = Pointer{ nullptr, 1, 1 };
			++view_arr;
		}
		else {
			(*view_arr).value = Pointer{ (void*)x, 0, 3 };
			++view_arr;
		}

		return view_arr;
	}

	void print(JsonView* json_view, JsonView* end, claujson::StrStream& _strStream) {
		StrStream strStream = std::move(_strStream);

		const bool pretty = false;
		
		int type = json_view->value.left_type() * 4 + json_view->value.right_type();
		int next_type = (json_view + 1)->value.left_type() * 4 + (json_view + 1)->value.right_type();
		while (type != 6) {
			if (json_view == end) {
				_strStream = std::move(strStream);
				return;
			}

			switch (type) {
			case 0: // ARRAY
				strStream.add_start_array(pretty);
				//strStream.add_char(' ');
				break;
			case 1: // OBJECT
				strStream.add_start_object(pretty);
				//strStream.add_char(' ');
				break;
			case 2: // KEY
				write_primitive(strStream, *(_Value*)json_view->value.use()); //strStream.add_1(json_view->value->get_string().data(), json_view->value->get_string().size());
				//strStream.add_char(' '); 
				strStream.add_colon(pretty); // add_char(':');
				//strStream.add_char(' '); 
				break;
			case 3: // VALUE
				write_primitive(strStream, *(_Value*)json_view->value.use());

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty);// add_char(',');
					//strStream.add_char(' ');
				}
				break;
			case 4: // END_ARRAY
				strStream.add_end_array(pretty); // add_char(']');
				//strStream.add_char('\n');

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty); // add_char(',');
					//strStream.add_char(' ');
				}

				break;
			case 5: // END_OBJECT
				strStream.add_end_object(pretty); // add_char('}');
				//strStream.add_char('\n');

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty); // add_char(',');
					//strStream.add_char(' ');
				}
				break;
			}

			++json_view;
			type = json_view->value.left_type() * 4 + json_view->value.right_type();
			next_type = (json_view + 1)->value.left_type() * 4 + (json_view + 1)->value.right_type();
		}

		_strStream = std::move(strStream);
	}

	void print_pretty(JsonView* json_view, JsonView* end, claujson::StrStream& _strStream) {
		
		StrStream strStream = std::move(_strStream);

		const bool pretty = true;

		int type = json_view->value.left_type() * 4 + json_view->value.right_type();
		int next_type = (json_view + 1)->value.left_type() * 4 + (json_view + 1)->value.right_type();

		while (type != 6) {
			if (json_view == end) {
				_strStream = std::move(strStream);
				return;
			}

			switch (type) {
			case 0: // ARRAY
				strStream.add_start_array(pretty); // ('[');
				//strStream.add_char(' ');
				break;
			case 1: // OBJECT
				strStream.add_start_object(pretty); // add_char('{');
				//strStream.add_char(' ');
				break;
			case 2: // KEY
				write_primitive(strStream, *(_Value*)(json_view->value.use()));
				//strStream.add_char(' '); 
				strStream.add_colon(pretty); // add_char(':');
				//strStream.add_char(' '); 
				break;
			case 3: // VALUE
				write_primitive(strStream, *(_Value*)(json_view->value.use()));

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty); // add_char(',');
					//strStream.add_char(' ');
				}
				break;
			case 4: // END_ARRAY
				strStream.add_end_array(pretty); // add_char(']');
				//strStream.add_char('\n');

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty);
					//strStream.add_char(' ');
				}

				break;
			case 5: // END_OBJECT
				strStream.add_end_object(pretty); // add_char('}');
			//	strStream.add_char('\n');

				if (next_type != 4 && next_type != 5 && next_type != 6) {

					strStream.add_comma(pretty); // add_char(',');
					//strStream.add_char(' ');
				}
				break;
			}

			++json_view;

			type = json_view->value.left_type() * 4 + json_view->value.right_type();
			next_type = (json_view + 1)->value.left_type() * 4 + (json_view + 1)->value.right_type();

		}

		_strStream = std::move(strStream);
	}

	void LoadData2::write_parallel2(const std::string& fileName, const _Value& j, uint64_t thr_num, bool pretty) {
		if (!j.is_structured()) {
			write(fileName, j, pretty, false);
			return;
		}

		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);

		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		if (thr_num == 1) {
			write(fileName, j, pretty, false);
			return;
		}

		auto a = std::chrono::steady_clock::now();
		auto b = std::chrono::steady_clock::now();

		std::vector<claujson::StrStream> stream(thr_num);

		a = std::chrono::steady_clock::now();
		uint64_t size = Size2(j);
		b = std::chrono::steady_clock::now();
		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "Size2 " << size << " " << dur.count() << "\n";

		a = std::chrono::steady_clock::now();
		JsonView* view_arr = (JsonView*)calloc(size + 1, sizeof(JsonView));
		JsonView* view_end = run(view_arr, &j);
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "run " << dur.count() << "\n";

		size = view_end - view_arr;
		log << info << "size... " << size << "\n";
		a = std::chrono::steady_clock::now();
		
		std::vector<uint64_t> start(thr_num + 1);
		std::vector<uint64_t> last(thr_num);
		
		{
			std::vector<uint64_t> _set; // remove dup.

			for (uint64_t i = 1; i < thr_num; ++i) {
				uint64_t middle = size / thr_num * i;
				_set.push_back(middle);
			}

			_set.push_back(0);
			
			std::sort(_set.begin(), _set.end());
			_set.erase(std::unique(_set.begin(), _set.end()), _set.end());


			start.resize(1 + _set.size());
			last.resize(_set.size());

			uint64_t count = 0;
			for (auto x : _set) { // order is important.
				start[count] = x;
				++count;
			}
			
			start.back() = size;

			for (uint64_t i = 0; i < count; ++i) {
				last[i] = start[i + 1];
			}

			thr_num = start.size() - 1;
		}

		std::vector<std::future<void>> thr_result(thr_num);
		if (pretty) {
			std::vector<std::thread> thread_print(thr_num);

			for (uint64_t i = 0; i < thread_print.size(); ++i) {  // end[i] ?
				thr_result[i] = pool->enqueue(print_pretty, view_arr + start[i], view_arr + last[i], std::ref(stream[i]));
			}

			for (uint64_t i = 0; i < thread_print.size(); ++i) {
				thr_result[i].get();
			}
		}
		else {
			std::vector<std::thread> thread_print(thr_num);
			
			for (uint64_t i = 0; i < thread_print.size(); ++i) {
				thr_result[i] = pool->enqueue(print, view_arr + start[i], view_arr + last[i], std::ref(stream[i]));
			}
			
			for (uint64_t i = 0; i < thread_print.size(); ++i) {
				thr_result[i].get();
			}
		}
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "print " << dur.count() << "\n";

		a = std::chrono::steady_clock::now();
		std::ofstream outFile(fileName, std::ios::binary);
		if (outFile) {
			for (uint64_t i = 0; i < thr_num; ++i) {
				outFile.write(stream[i].buf(), stream[i].buf_size());
			}

			outFile.close();
		}
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "write to file " << dur.count() << "ms\n";
	
		free(view_arr);
	}

	std::string LoadData2::write_to_str2(const _Value& j, bool pretty) {
		if (j.is_primitive()) {
			return write_to_str(j, pretty);
		}

		auto a = std::chrono::steady_clock::now();
		auto b = std::chrono::steady_clock::now();

		claujson::StrStream stream;

		a = std::chrono::steady_clock::now();
		uint64_t size = Size2(j);
		b = std::chrono::steady_clock::now();
		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "Size2 " << dur.count() << "\n";

		a = std::chrono::steady_clock::now();
		JsonView* view_arr = (JsonView*)calloc(size + 1, sizeof(JsonView));
		JsonView* view_end = run(view_arr, &j);
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "run " << dur.count() << "\n";

		size = view_end - view_arr;

		a = std::chrono::steady_clock::now();
		if (pretty) {
			print_pretty(view_arr, view_arr + size, stream);
		}
		else {
			print(view_arr, view_arr + size, stream);
		}
		b = std::chrono::steady_clock::now();
		dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
		log << info << "print " << dur.count() << "\n";

		free(view_arr);

		return std::string(stream.buf(), stream.buf_size());
	}

	bool is_valid2(_simdjson::dom::parser_for_claujson& dom_parser, uint64_t start, uint64_t last,
		int* _start_state, int* _last_state,
		Vector<int8_t>* _is_array, Vector<int8_t>* _is_virtual_array, bool is_first,
		uint64_t* count = nullptr, int64_t* _max_depth = nullptr, int64_t* _count_ = nullptr
		) {

		const auto& buf = dom_parser.raw_buf();

		auto* simdjson_imple = dom_parser.raw_implementation().get();
		uint64_t idx = start;
		uint64_t depth = 0;

		Vector<int8_t> is_array;
		Vector<int8_t> is_virtual_array;
		Vector<uint64_t> _stack;
	
		int64_t max_depth = 0;
		int64_t count_ = 0;

		int state = 0;
		uint64_t no = start;

		if (start > last) {
			return false;
		}

		if (start > 0 && start == last) {
			return false; // 
		}
		//
// Start the document
//
		///if (at_eof()) { return EMPTY; }

		if (simdjson_imple->n_structural_indexes == 0) {
			return true; // chk?
		}

		//log_start_value("document");
		//SIMDJSON_TRY(visitor.visit_document_start(*this));

		//
		// Read first value
		//
		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]]; //advance();

			// Make sure the outer object or array is closed before continuing; otherwise, there are ways we
			// could get into memory corruption. See https://github.com/simdjson/simdjson/issues/906
			//if (!STREAMING) {
			switch (value) {
			case '{': if (buf[simdjson_imple->structural_indexes[simdjson_imple->n_structural_indexes - 1]] != '}') {
				log << warn << ("starting brace unmatched");

				//if (err) {
				//	*err = 1;
				//}

				//return false;
			}
					break;
			case '[': if (buf[simdjson_imple->structural_indexes[simdjson_imple->n_structural_indexes - 1]] != ']') {
				log << warn << ("starting bracket unmatched");
				//if (err) {
				//	*err = 1;
				//}
				//return false;
			}
					break;
			}
			//	}

			switch (value) { // start == 0
			case '{': 
				max_depth = std::max(max_depth, ++count_);
			{ if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
				++idx; --count_; log << warn << ("empty object"); count[no++] = 0;
				break;
			} *_start_state = 0;  goto object_begin;
			}
			case '[':
				max_depth = std::max(max_depth, ++count_); 
			{ if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
				++idx; --count_; log << warn << ("empty array"); count[no++] = 0;
				break;
			} *_start_state = 4;  goto array_begin;
			}

			default: break;
			}


			if ((is_first && start > 0 && value == ',') || (!is_first && value == ',')) {
				if (idx < simdjson_imple->n_structural_indexes - 1) {
					if (buf[simdjson_imple->structural_indexes[idx + 1]] == ':') {
						--idx;
						*_start_state = 2;
						goto object_continue;
					}
					else {
						--idx;
						*_start_state = 6;
						goto array_continue;
					}
				}
				else { // idx >= n_~~  // error
					//*err = true;
					return false;
				}
			}

			switch (value) {
			case ':':
			case ',':
			case '}':
			case ']':
			{ log << warn << "not primitive"; return false; } break;
			}
		}
		goto document_end;

		//
		// Object parser states
		//
	object_begin:
		//log_start_value("object");
		depth++;
		count[no] = 0;
		{
			if (idx > last) {
				goto document_end;
			}
			//if (err && *err) {
			//	return false;
			//}
		}
		state = 0;
		if (is_array.size() < depth) {
			is_array.push_back(0);
		}

		_stack.push_back(no++); 
		//dom_parser.is_array[depth] = false;
		is_array[depth - 1] = 0;
		//SIMDJSON_TRY(visitor.visit_object_start(*this));

		{
			auto key = buf[simdjson_imple->structural_indexes[idx++]]; // advance();
			if (key != '"') {
				log << warn << ("Object does not start with a key");
				//if (err) {
				//	*err = 1;
				//}
				return false;
			}
			//SIMDJSON_TRY(visitor.increment_count(*this));
			//SIMDJSON_TRY(visitor.visit_key(*this, key));
		}

	object_field:

		{
			if (idx > last) {
				goto document_end;
			}
			//if (err && *err) {
			//	return false;
			//}
		}

		state = 1;

		if (_simdjson_unlikely(buf[simdjson_imple->structural_indexes[idx++]] != ':')) { log << warn << ("Missing colon after key in object"); return false; }
		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]];
			switch (value) {
			case '{':
				max_depth = std::max(max_depth, ++count_);
				if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
				++idx; --count_; count[no++] = 0;
				break;
			}
					goto object_begin;
			case '[':
				max_depth = std::max(max_depth, ++count_); 
				if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
				++idx; --count_; count[no++] = 0;
				break;
			} 
					goto array_begin;
			case ',': { log << warn << "wrong comma.";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			case ':': { log << warn << "wrong colon.";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			case '}': { log << warn << "wrong }.";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			case ']': { log << warn << "wrong ].";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			default: //SIMDJSON_TRY(visitor.visit_primitive(*this, value)); 
				break;
			}
		}

	object_continue:


		if (!_stack.empty()) {
			count[_stack.back()]++;
		}
		//else {
			//if (virtual_count == 0) {
			//	virtual_idx = idx - 1;
			//}
			//virtual_count++;
		//}

		{
			if (idx > last) {
				goto document_end;
			}
			//if (err && *err) {
			//	return false;
			//}
		}
		state = 2;
		switch (buf[simdjson_imple->structural_indexes[idx++]]) {
		case ',':
			//SIMDJSON_TRY(visitor.increment_count(*this));
		{
			auto key = buf[simdjson_imple->structural_indexes[idx++]]; // advance();
			if (_simdjson_unlikely(key != '"')) {
				log << warn << ("Key string missing at beginning of field in object");
				//if (err) {
				//	*err = 1;
				//}
				return false;
			}
			//SIMDJSON_TRY(visitor.visit_key(*this, key));
		}
		goto object_field;
		case '}': goto scope_end;
		case ':': { log << warn << "wrong colon.";
			//if (err) {
			//	*err = 1;
			//}
			return false; }
		default: log << warn << ("No comma between object fields"); return false;
		}

	scope_end:
		{
			--count_; // chk
			state = 3;
			if (depth > 0) {
				depth--; is_array.pop_back(); _stack.pop_back(); // if (_stack.empty()) { virtual_count = 0; }
			}
			else {
				// depth <= 0.. virtual array or virtual object..
				switch (buf[simdjson_imple->structural_indexes[idx - 1]]) {
				case ']': 
					is_virtual_array.push_back(1); //count[virtual_idx] = virtual_count; virtual_count = 0;
					break;
				case '}':
					is_virtual_array.push_back(0); //count[virtual_idx] = virtual_count;  virtual_count = 0;
					break;
				}
			}

			if (idx > last || (is_first && start == 0 && depth == 0)) {
				goto document_end;
			}

			if (depth == 0) {
				// is in array or object ?
				if (buf[simdjson_imple->structural_indexes[idx]] == ',') {
					++idx;
					if (idx < simdjson_imple->n_structural_indexes - 1) {
						if (buf[simdjson_imple->structural_indexes[idx + 1]] == ':') {
							--idx;
							goto object_continue;
						}
						else {
							--idx;
							goto array_continue;
						}
					}
					else { // idx >= n_~~  // error
				//		*err = true;
						return false;
					}
				}
				else {
					switch (buf[simdjson_imple->structural_indexes[idx]]) {
					case ']':
					case '}':
						++idx;
						goto scope_end;
						break;
					default:
						// error
				//		*err = true;
						return false;
					}
				}
			}

			if (is_array[depth - 1]) { goto array_continue; }
			goto object_continue;
		}

		//
		// Array parser states
		//
	array_begin:
		
		count[no] = 0;
		{
			if (idx > last) {
				goto document_end;
			}
			//if (err && *err) {
			//	return false;
			//}
		}
		state = 4;
		//log_start_value("array");
		depth++;
		if (is_array.size() < depth) { is_array.push_back(1); }
		is_array[depth - 1] = 1;

		_stack.push_back(no++);

		//SIMDJSON_TRY(visitor.visit_array_start(*this));
	//	SIMDJSON_TRY(visitor.increment_count(*this));

	array_value:
		{
			if (idx > last) {
				goto document_end;
			}
			//if (err && *err) {
			//	return false;
			//}
		}

		state = 5;
		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]];
			switch (value) {
			case '{':
				max_depth = std::max(max_depth, ++count_); 
				if (buf[simdjson_imple->structural_indexes[idx]] == '}') { ++idx;  --count_; count[no++] = 0;
				break; } goto object_begin;
			case '[':
				max_depth = std::max(max_depth, ++count_); 
				if (buf[simdjson_imple->structural_indexes[idx]] == ']') { ++idx; --count_; count[no++] = 0;
				break; } goto array_begin;
			case ',': { log << warn << "wrong comma.";
				//if (err) {
				//	*err = 1;
			//	}
				return false; }
			case ':': { log << warn << "wrong colon.";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			case '}': { log << warn << "wrong }.";
				//if (err) {
				///	*err = 1;
				//}
				return false; }
			case ']': { log << warn << "wrong ].";
				//if (err) {
				//	*err = 1;
				//}
				return false; }
			default: break;
			}
		}

	array_continue:
		if (!_stack.empty()) {
			count[_stack.back()]++;
		}
		//else {
			//if (virtual_count == 0) {
			//	virtual_idx = idx - 1;
			//}
			//virtual_count++;
		//}

		{
			if (idx > last) {
				goto document_end;
			}
		//	if (err && *err) {
			//	return false;
		//	}
		}

		state = 6;
		switch (buf[simdjson_imple->structural_indexes[idx++]]) {
		case ',': goto array_value;
		case ']': goto scope_end;
		case ':': { log << warn << "wrong colon.";
			//if (err) {
			//	*err = 1;
			//}
			return false; }
		default: log << warn << ("Missing comma between array values");
			//if (err) {
			//	*err = 1;
			//}
			return false;
		}

	document_end:

		*_last_state = state;

		// If we didn't make it to the end, it's an error
		if (idx <= last) {
			log << warn << ("More than one JSON value at the root of the document, or extra characters at the end of the JSON!"); // chk...

			//if (err) {
			//	*err = 1;
			//}
			return false;
		}

		if (_is_array) {
			*_is_array = std::move(is_array);
		}

		if (_is_virtual_array) {
			*_is_virtual_array = std::move(is_virtual_array);
		}

		if (_max_depth) {
			*_max_depth = max_depth;
		}
		if (_count_) {
			*_count_ = count_;
		}
		return true;
	}

	bool is_valid(_simdjson::dom::parser_for_claujson& dom_parser, uint64_t middle, std::vector<int>* _is_array = nullptr, int* err = nullptr) {

		const auto& buf = dom_parser.raw_buf();
		const auto buf_len = dom_parser.raw_len();

		auto* simdjson_imple = dom_parser.raw_implementation().get();
		uint64_t idx = 0;
		uint64_t depth = 0;
		std::vector<int> is_array;

		is_array.reserve(1024);

		//
// Start the document
//
		///if (at_eof()) { return EMPTY; }

		if (simdjson_imple->n_structural_indexes == 0) {
			return true; // chk?
		}

		//log_start_value("document");
		//SIMDJSON_TRY(visitor.visit_document_start(*this));

		//
		// Read first value
		//
		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]]; //advance();

			// Make sure the outer object or array is closed before continuing; otherwise, there are ways we
			// could get into memory corruption. See https://github.com/simdjson/simdjson/issues/906
			//if (!STREAMING) {
			switch (value) {
			case '{': if (buf[simdjson_imple->structural_indexes[simdjson_imple->n_structural_indexes - 1]] != '}') {
				log << warn << ("starting brace unmatched");

				if (err) {
					*err = 1;
				}

				return false;
			}
					break;
			case '[': if (buf[simdjson_imple->structural_indexes[simdjson_imple->n_structural_indexes - 1]] != ']') {
				log << warn << ("starting bracket unmatched");
				if (err) {
					*err = 1;
				}
				return false;
			}
					break;
			}
			//	}

			switch (value) {
			case '{': { if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
				++idx; log << warn << ("empty object"); break;
			} goto object_begin; }
			case '[': { if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
				++idx; log << warn << ("empty array"); break;
			} goto array_begin; }

			default: break;
			}


			switch (value) {
			case ':':
			case ',':
			case '}':
			case ']':
			{ log << warn << "not primitive"; return false; } break;
			}
		}
		goto document_end;

		//
		// Object parser states
		//
	object_begin:
		//log_start_value("object");
		depth++;
		if (is_array.size() < depth) {
			is_array.push_back(0);
		}
		
		//dom_parser.is_array[depth] = false;
		is_array[depth - 1] = 0;
		//SIMDJSON_TRY(visitor.visit_object_start(*this));

		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}


		{
			auto key = buf[simdjson_imple->structural_indexes[idx++]]; // advance();
			if (key != '"') {
				log << warn << ("Object does not start with a key");
				if (err) {
					*err = 1;
				}
				return false;
			}
			//SIMDJSON_TRY(visitor.increment_count(*this));
			//SIMDJSON_TRY(visitor.visit_key(*this, key));
		}

	object_field:

		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}

		if (_simdjson_unlikely(buf[simdjson_imple->structural_indexes[idx++]] != ':')) { log << warn << ("Missing colon after key in object"); return false; }
		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]];
			switch (value) {
			case '{': if (buf[simdjson_imple->structural_indexes[idx]] == '}') { ++idx; break; } goto object_begin;
			case '[': if (buf[simdjson_imple->structural_indexes[idx]] == ']') { ++idx; break; } goto array_begin;
			case ',': { log << warn << "wrong comma.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ':': { log << warn << "wrong colon.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '}': { log << warn << "wrong }.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ']': { log << warn << "wrong ].";
				if (err) {
					*err = 1;
				}
				return false; }
			default: //SIMDJSON_TRY(visitor.visit_primitive(*this, value)); 
				break;
			}
		}

	object_continue:
		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}

		switch (buf[simdjson_imple->structural_indexes[idx++]]) {
		case ',':
			//SIMDJSON_TRY(visitor.increment_count(*this));
		{
			auto key = buf[simdjson_imple->structural_indexes[idx++]]; // advance();
			if (_simdjson_unlikely(key != '"')) {
				log << warn << ("Key string missing at beginning of field in object");
				if (err) {
					*err = 1;
				}
				return false;
			}
			//SIMDJSON_TRY(visitor.visit_key(*this, key));
		}
		goto object_field;
		case '}': goto scope_end;
		case ':': { log << warn << "wrong colon.";
			if (err) {
				*err = 1;
			}
			return false; }
		default: log << warn << ("No comma between object fields"); return false;
		}

	scope_end:
		depth--; is_array.pop_back();
		if (depth == 0) {
			goto document_end;
		}
		if (is_array[depth - 1]) { goto array_continue; }
		goto object_continue;

		//
		// Array parser states
		//
	array_begin:
		//log_start_value("array");
		depth++;
		if (is_array.size() < depth) { is_array.push_back(1); }
		is_array[depth - 1] = 1;

		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}

		//SIMDJSON_TRY(visitor.visit_array_start(*this));
	//	SIMDJSON_TRY(visitor.increment_count(*this));

	array_value:
		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}

		{
			auto value = buf[simdjson_imple->structural_indexes[idx++]];
			switch (value) {
			case '{': if (buf[simdjson_imple->structural_indexes[idx]] == '}') { ++idx; break; } goto object_begin;
			case '[': if (buf[simdjson_imple->structural_indexes[idx]] == ']') { ++idx; break; } goto array_begin;
			case ',': { log << warn << "wrong comma.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ':': { log << warn << "wrong colon.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '}': { log << warn << "wrong }.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ']': { log << warn << "wrong ].";
				if (err) {
					*err = 1;
				}
				return false; }
			default: break;
			}
		}

	array_continue:
		{
			if (idx > middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}
		}

		switch (buf[simdjson_imple->structural_indexes[idx++]]) {
		case ',': goto array_value;
		case ']': goto scope_end;
		case ':': { log << warn << "wrong colon.";
			if (err) {
				*err = 1;
			}
			return false; }
		default: log << warn << ("Missing comma between array values");
			if (err) {
				*err = 1;
			}
			return false;
		}

	document_end:

		// If we didn't make it to the end, it's an error
		if (idx < middle) {
			log << warn << ("More than one JSON value at the root of the document, or extra characters at the end of the JSON!"); // chk...

			if (err) {
				*err = 1;
			}
			return false;
		}

		if (_is_array) {
			*_is_array = std::move(is_array);
		}

		return true;
	}
	bool is_valid_reverse(_simdjson::dom::parser_for_claujson& dom_parser, int64_t middle, std::vector<int>* _is_array = nullptr, int* err = nullptr) { // str[middle] == ','

		const auto& buf = dom_parser.raw_buf();

		auto* simdjson_imple = dom_parser.raw_implementation().get();
		int64_t idx = simdjson_imple->n_structural_indexes - 1;
		uint64_t depth = 0;
		std::vector<int> is_array;

		is_array.reserve(1024);

		//
// Start the document
//
		///if (at_eof()) { return EMPTY; }

		//if (idx == middle) { // , (nothing) <- error
		//	return false; 
		//}
		//else 
		if (idx < middle) {
			return true; // chk?
		}

		//log_start_value("document");
		//SIMDJSON_TRY(visitor.visit_document_start(*this));

		//
		// Read first value
		//
		{
			auto value = buf[simdjson_imple->structural_indexes[idx--]]; //advance();

			// Make sure the outer object or array is closed before continuing; otherwise, there are ways we
			// could get into memory corruption. See https://github.com/simdjson/simdjson/issues/906
			//if (!STREAMING) {
			switch (value) {
			case '{': if (buf[simdjson_imple->structural_indexes[0]] != '}') {
				log << warn << ("starting brace unmatched");
				if (err) {
					*err = 1;
				}
				return false;
			}
					break;
			case '[': if (buf[simdjson_imple->structural_indexes[0]] != ']') {
				log << warn << ("starting bracket unmatched");
				if (err) {
					*err = 1;
				}
				return false;
			}
					break;
			}
			//	}

			switch (value) {
			case '}': { if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '{') {
				--idx; log << warn << ("empty object"); break;
			} goto scope_end; }
			case ']': { if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '[') {
				--idx; log << warn << ("empty array"); break;
			} goto scope_end; }

			default: break;
			}


			switch (value) {
			case ':':
			case ',':
			case '{':
			case '[':
			{ log << warn << "not primitive";
			if (err) {
				*err = 1;
			}
			return false; } break;
			}
		}
		if (idx < middle) {
			goto document_end;
		}
		goto scope_end;

		//
		// Object parser states
		//
	object_begin:
		depth--; is_array.pop_back();
		if (depth == 0) {
			goto document_end;
		}

		{
			auto value = buf[simdjson_imple->structural_indexes[idx + 1]];

			if (is_array[depth - 1]) {
				goto array_continue;
			}
			goto object_key;

		}



	object_value:
		{
			if (idx < middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}

			auto value = buf[simdjson_imple->structural_indexes[idx--]];

			switch (value) {
			case '}':
				if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '{') { --idx; break; } goto scope_end;
			case ']':
				if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '[') { --idx; break; } goto scope_end;
			case ',': { log << warn << "wrong comma.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ':': { log << warn << "wrong colon.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '{': { log << warn << "wrong {.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '[': { log << warn << "wrong [.";
				if (err) {
					*err = 1;
				}
				return false; }
			default: //SIMDJSON_TRY(visitor.visit_primitive(*this, value)); 
				break;
			}
		}

	object_key:
		if (idx < middle) {
			goto document_end;
		}
		if (err && *err) {
			return false;
		}


		if (_simdjson_unlikely(buf[simdjson_imple->structural_indexes[idx--]] != ':')) {
			log << warn << ("Missing colon after key in object");
			if (err) {
				*err = 1;
			}
			return false;
		}

		//log_start_value("object");
		{
			if (idx < middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}


			auto key = buf[simdjson_imple->structural_indexes[idx--]]; // advance();
			if (key != '"') {
				log << warn << ("Object does not start with a key");
				if (err) {
					*err = 1;
				}
				return false;
			}
			//SIMDJSON_TRY(visitor.increment_count(*this));
			//SIMDJSON_TRY(visitor.visit_key(*this, key));

			if (idx < middle) {
				goto document_end;
			}
			if (err && *err) {
				return false;
			}

		}

	object_continue:
		if (idx < middle) {
			goto document_end;
		}
		if (err && *err) {
			return false;
		}


		switch (buf[simdjson_imple->structural_indexes[idx--]]) {
		case ',': goto object_value;
		case '{': goto object_begin;
		case ':': { log << warn << "wrong colon.";
			if (err) {
				*err = 1;
			}
			return false; }
		default: log << warn << ("No comma between object fields");
			if (err) {
				*err = 1;
			}
			return false;
		}

	scope_end:
		{
			depth++;
			if (is_array.size() < depth) {
				is_array.push_back(0);
			}
		
			if (idx < middle) {
				goto document_end;
			}

			if (err && *err) {
				return false;
			}

			auto value = buf[simdjson_imple->structural_indexes[idx + 1]];

			switch (value) {
			case '}':
				is_array[depth - 1] = 0;
				goto object_value;
			case ']':
				is_array[depth - 1] = 1;
				goto array_value;
			}

			log << warn << "not } or ]";
			if (err) {
				*err = 1;
			}

			return false;
		}
		//depth--;
		//if (depth == 0) {
		//	goto document_end;
		//}
		//if (is_array[depth - 1]) { goto array_continue; }
		//goto object_continue;

		//
		// Array parser states
		//
	array_begin:
		//log_start_value("array");
		depth--; is_array.pop_back();
		if (depth == 0) {
			goto document_end;
		}

		if (idx < middle) {
			goto document_end;
		}

		if (err && *err) {
			return false;
		}

		{
			auto value = buf[simdjson_imple->structural_indexes[idx + 1]];

			if (is_array[depth - 1]) {
				goto array_continue;
			}
			goto object_key;
		}

		//SIMDJSON_TRY(visitor.visit_array_start(*this));
		//SIMDJSON_TRY(visitor.increment_count(*this));

	array_value:

		if (idx < middle) {
			goto document_end;
		}
		if (err && *err) {
			return false;
		}


		{
			auto value = buf[simdjson_imple->structural_indexes[idx--]];
			switch (value) {
			case '}': if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '{') { --idx; break; } goto scope_end;
			case ']': if (idx >= 0 && buf[simdjson_imple->structural_indexes[idx]] == '[') { --idx; break; } goto scope_end;
			case ',': { log << warn << "wrong comma.";
				if (err) {
					*err = 1;
				}
				return false; }
			case ':': { log << warn << "wrong colon.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '{': { log << warn << "wrong {.";
				if (err) {
					*err = 1;
				}
				return false; }
			case '[': { log << warn << "wrong [.";
				if (err) {
					*err = 1;
				}
				return false; }
			default: break;
			}
		}

	array_continue:
		if (idx < middle) {
			goto document_end;
		}
		if (err && *err) {
			return false;
		}


		switch (buf[simdjson_imple->structural_indexes[idx--]]) {
		case ',': goto array_value;
		case '[': goto array_begin;
		case ':': { log << warn << "wrong colon.";
			if (err) {
				*err = 1;
			}
			return false; }
		default: log << warn << ("Missing comma between array values");
			if (err) {
				*err = 1;
			}
			return false;
		}

	document_end:

		if (idx >= middle) {
			log << warn << ("json is not valid");
			if (err) {
				*err = 1;
			}

			return false;
		}

		log << info << "test end\n";

		if (_is_array) {
			*_is_array = std::move(is_array);
		}

		return true;
	}

	[[nodiscard]]
	std::unique_ptr<ThreadPool> pool_init(int thr_num);

	parser::parser(int thr_num) {
		pool = pool_init(thr_num);
	}
	std::pair<bool, uint64_t> parser::parse_small(StringView str, Document& d) {
		_Value& ut = d.Get();

		auto _ = std::chrono::steady_clock::now();

		{
			log << info << "simdjson-stage1 start\n";
			auto x = test_.parse(str.data(), str.size());
			if (x.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 error : " << x.error() << "\n";
				return { false, 0 };
			}

			const auto& buf = test_.raw_buf().get();
			const auto  buf_len = test_.raw_len();
			auto* simdjson_imple = test_.raw_implementation().get();

			int64_t max_depth = 0;
			int64_t count_ = 0;

			d.pool->Clear();
			ut = _Value();

			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - _);
			log << info << dur.count() << "ms\n";

			if (simdjson_imple->n_structural_indexes == 0) {
				return { false, 0 };
			}

			uint64_t idx = 0;
			uint64_t depth = 0;

			std::vector<_Value*> _stack;  // [depth-1] : 현재 컨테이너 포인터
			_stack.reserve(1024);

			_Value _key;

			// ── 첫 번째 값 ────────────────────────────────────────────────────────
			{
				auto& value = buf[simdjson_imple->structural_indexes[idx++]];

				switch (value) {
				case '{':
					if (buf[simdjson_imple->structural_indexes[
						simdjson_imple->n_structural_indexes - 1]] != '}') {
						log << warn << "starting brace unmatched";
						return { false, 1 };
					}
					break;
				case '[':
					if (buf[simdjson_imple->structural_indexes[
						simdjson_imple->n_structural_indexes - 1]] != ']') {
						log << warn << "starting bracket unmatched";
						return { false, 2 };
					}
					break;
				}

				switch (value) {
				case '{':
					max_depth = std::max(max_depth, ++count_);
					ut = Object::Make(d.GetAllocator());
					if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
						++idx;  --count_; break;
					}
					_stack.push_back(&ut);
					goto object_begin;

				case '[':
					max_depth = std::max(max_depth, ++count_); 
					ut = Array::Make(d.GetAllocator());
					if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
						++idx; --count_; break;
					}
					_stack.push_back(&ut);
					goto array_begin;

				case ':': case ',': case '}': case ']':
					log << warn << "not primitive";
					return { false, 3 };

				default:
				{
					bool e = false;
					auto next_idx = simdjson_imple->structural_indexes[idx];
					Convert(d.GetAllocator(), ut, &value - buf, next_idx, false, buf, 0, e);
					if (e) { log << warn << "convert error"; return { false, 3 }; }
				}
				break;
				}
			}
			goto document_end;

			// ── Object ────────────────────────────────────────────────────────────
		object_begin:
			depth++;
			{
				auto& key = buf[simdjson_imple->structural_indexes[idx++]];
				if (key != '"') {
					log << warn << "Object does not start with a key";
					return { false, 4 };
				}
				bool e = false;
				auto next_idx = simdjson_imple->structural_indexes[idx];
				Convert(d.GetAllocator(), _key, &key - buf, next_idx, true, buf, 1, e);
				if (e) { log << warn << "convert error"; return { false, 5 }; }
			}

		object_field:
			if (_simdjson_unlikely(
				buf[simdjson_imple->structural_indexes[idx++]] != ':')) {
				log << warn << "Missing colon after key in object";
				return { false, 6 };
			}
			{
				auto& value = buf[simdjson_imple->structural_indexes[idx++]];
				switch (value) {

				case '{':
					max_depth = std::max(max_depth, ++count_);
					_stack[depth - 1]->as_object()->add_element(d.GetAllocator(),
						std::move(_key), Object::Make(d.GetAllocator()));
					if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
						++idx; --count_; break;
					}
					{
						auto* parent = _stack[depth - 1]->as_object();
						auto* child = &parent->get_value_list(parent->size() - 1);
						if ((uint64_t)_stack.size() < depth + 1) _stack.push_back(child);
						else                                      _stack[depth] = child;
						goto object_begin;
					}

				case '[':
					max_depth = std::max(max_depth, ++count_);
					_stack[depth - 1]->as_object()->add_element(d.GetAllocator(),
						std::move(_key), Array::Make(d.GetAllocator()));
					if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
						++idx; --count_; break;
					}
					{
						auto* parent = _stack[depth - 1]->as_object();
						auto* child = &parent->get_value_list(parent->size() - 1);
						if ((uint64_t)_stack.size() < depth + 1) _stack.push_back(child);
						else                                      _stack[depth] = child;
						goto array_begin;
					}

				case ',': { log << warn << "wrong comma."; return { false, 7 }; }
				case ':': { log << warn << "wrong colon."; return { false, 8 }; }
				case '}': { log << warn << "wrong }.";     return { false, 9 }; }
				case ']': { log << warn << "wrong ].";     return { false, 10 }; }

				default:
				{
					bool e = false;
					_Value _value;

					auto next_idx = simdjson_imple->structural_indexes[idx];
					Convert(d.GetAllocator(), _value, &value - buf, next_idx, false, buf, 1, e);
					if (e) { log << warn << "convert error"; return { false, 11 }; }
					_stack[depth - 1]->as_object()->add_element(d.GetAllocator(),
						std::move(_key), std::move(_value));
				}
				break;
				}
			}

		object_continue:
			switch (buf[simdjson_imple->structural_indexes[idx++]]) {
			case ',':
			{
				auto& key_char = buf[simdjson_imple->structural_indexes[idx++]];
				if (_simdjson_unlikely(key_char != '"')) {
					log << warn << "Key string missing at beginning of field in object";
					return { false, 12 };
				}
				bool e = false;

				auto next_idx = simdjson_imple->structural_indexes[idx];
				Convert(d.GetAllocator(), _key, &key_char - buf, next_idx, true, buf, 1, e);
				if (e) { log << warn << "convert error"; return { false, 12 }; }
			}
			goto object_field;
			case '}': goto scope_end;
			case ':': { log << warn << "wrong colon."; return { false, 13 }; }
			default:  log << warn << "No comma between object fields"; return { false, 14 };
			}

		scope_end:
			--count_; //

			if (depth == 0) {
				log << warn << "scope_end at depth 0";
				return { false, 23 };
			}
			depth--;
			if (depth == 0) goto document_end;
			// ✅ is_array 벡터 없이 포인터로 직접 판별
			if (_stack[depth - 1]->is_array()) goto array_continue;
			goto object_continue;

			// ── Array ─────────────────────────────────────────────────────────────
		array_begin:
			depth++;

		array_value:
			{
				auto& value = buf[simdjson_imple->structural_indexes[idx++]];
				switch (value) {

				case '{':
					max_depth = std::max(max_depth, ++count_);
					_stack[depth - 1]->as_array()->add_element(d.GetAllocator(),
						Object::Make(d.GetAllocator()));
					if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
						++idx;  --count_; break;
					}
					{
						auto* parent = _stack[depth - 1]->as_array();
						auto* child = &parent->get_value_list(parent->size() - 1);
						if ((uint64_t)_stack.size() < depth + 1) _stack.push_back(child);
						else                                      _stack[depth] = child;
						goto object_begin;
					}

				case '[':
					max_depth = std::max(max_depth, ++count_);
					_stack[depth - 1]->as_array()->add_element(d.GetAllocator(),
						Array::Make(d.GetAllocator()));
					if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
						++idx; --count_; break;
					}
					{
						auto* parent = _stack[depth - 1]->as_array();
						auto* child = &parent->get_value_list(parent->size() - 1);
						if ((uint64_t)_stack.size() < depth + 1) _stack.push_back(child);
						else                                      _stack[depth] = child;
						goto array_begin;
					}

				case ',': { log << warn << "wrong comma."; return { false, 15 }; }
				case ':': { log << warn << "wrong colon."; return { false, 16 }; }
				case '}': { log << warn << "wrong }.";     return { false, 17 }; }
				case ']': { log << warn << "wrong ].";     return { false, 18 }; }

				default:
				{
					_Value _value;
					bool e = false;

					auto next_idx = simdjson_imple->structural_indexes[idx];
					Convert(d.GetAllocator(), _value, &value - buf, next_idx, false, buf, 1, e);
					if (e) { log << warn << "convert error"; return { false, 19 }; }
					_stack[depth - 1]->as_array()->add_element(d.GetAllocator(), std::move(_value));
				}
				break;
				}
			}

		array_continue:
			switch (buf[simdjson_imple->structural_indexes[idx++]]) {
			case ',': goto array_value;
			case ']': goto scope_end;
			case ':': { log << warn << "wrong colon."; return { false, 20 }; }
			default:  log << warn << "Missing comma between array values"; return { false, 21 };
			}

		document_end:
			if (idx < simdjson_imple->n_structural_indexes) {
				log << warn << "More than one JSON value at the root of the document";
				return { false, 22 };
			}

			log << info << "max depth " << max_depth << "\n";

			if (max_depth > DEPTH_MAX) {
				log << warn << "too deep json";
				return { false, 23 };
			}
			return { true, 0 };
		}

		return { false, -1 };
	}

	class _ValueGuard {
	private:
		_Value* v;
	public:
		_ValueGuard(_Value* x) : v(x) {}
		~_ValueGuard() {
			if (v && v->is_valid()) {
				clean(*v);
			}
		}
	};


	std::pair<bool, uint64_t> _parse(char* buf, uint64_t buf_len, _Value* _ut, _simdjson::internal::dom_parser_implementation* simdjson_imple, 
		Arena* pool,
		uint64_t start_idx, uint64_t last_idx, StructuredPtr& last_parent) {

		uint64_t idx = start_idx;

		_Value ut;
		_ValueGuard guard{ &ut };

		std::vector<StructuredPtr> _stack; //
		_stack.reserve(1024);
		
		bool cont = true; // continue

		_Value _key;

		// not end!
		auto is_valid_idx = [last_idx](uint64_t idx) {
			return idx >= 0 && idx < last_idx;
			};

		// ── 첫 번째 값 ────────────────────────────────────────────────────────
		{
			auto& value = buf[simdjson_imple->structural_indexes[idx++]];

			switch (value) {
			case '{':
				ut = Object::Make(pool);
				
				cont = is_valid_idx(idx);

				_stack.push_back(ut.as_object());	
				if (cont && buf[simdjson_imple->structural_indexes[idx]] == '}') {
					goto scope_end;
				}
				goto object_begin;

			case '[':
				ut = Array::Make(pool);
				
				cont = is_valid_idx(idx);

				_stack.push_back(ut.as_array());
				if (cont && buf[simdjson_imple->structural_indexes[idx]] == ']') {
					goto scope_end;
				}
				goto array_begin;

			case ':': case ',': case '}': case ']':
				log << warn << "not primitive";
				return { false, 3 };

			default:
			{
				if (idx < simdjson_imple->n_structural_indexes) {
					if (buf[simdjson_imple->structural_indexes[idx]] == ',' || buf[simdjson_imple->structural_indexes[idx]] == ']') {
						--idx;
						ut = Array::MakeVirtual(pool);
						_stack.push_back(ut.as_array());
						goto array_value;
					}
					else if (buf[simdjson_imple->structural_indexes[idx]] == ':') {
						--idx;
						ut = Object::MakeVirtual(pool);
						_stack.push_back(ut.as_object());

						{
							auto& key = buf[simdjson_imple->structural_indexes[idx++]];
							cont = is_valid_idx(idx);
							if (key != '"') {
								log << warn << "Object does not start with a key1 " << (int)key << " \n";
								return { false, 4444 };
							}
							bool e = false;
							uint64_t next_idx = 0;

							if (idx < simdjson_imple->n_structural_indexes) {
								next_idx = simdjson_imple->structural_indexes[idx];
							}
							else {
								next_idx = buf_len;
							}

							Convert(pool, _key, &key - buf, next_idx, true, buf, 1, e);
							if (e) { log << warn << "convert error"; return { false, 5 }; }
						}

						goto object_field;
					}
					else {
						//std::cout << "chk.. " << (char) buf[simdjson_imple->structural_indexes[idx]] << "\n";
						return { false, 555555555 };
					}
				}
				else {
					auto next_idx = buf_len;
					bool e = false;
					Convert(pool, ut, &value - buf, next_idx, false, buf, 0, e);
					if (e) { log << warn << "convert error"; return { false, 3 }; }
				}
			}
			break;
			}
		}
		goto document_end;

		// ── Object ────────────────────────────────────────────────────────────
	object_begin:
		if (!cont) {
			goto document_end;
		}

		{
			auto& key = buf[simdjson_imple->structural_indexes[idx++]];
			cont = is_valid_idx(idx);
			if (key != '"') {
				log << warn << "Object does not start with a key";
				return { false, 4 };
			}
			bool e = false;
			uint64_t next_idx = 0;

			if (!cont) {
				goto document_end;
			}

			if (idx < simdjson_imple->n_structural_indexes) {
				next_idx = simdjson_imple->structural_indexes[idx];
			}
			else {
				next_idx = buf_len;
			}

			Convert(pool, _key, &key - buf, next_idx, true, buf, 1, e);
			if (e) { log << warn << "convert error"; return { false, 5 }; }
		}

	object_field:
		if (!cont) {
			goto document_end;
		}

		if (_simdjson_unlikely(
			buf[simdjson_imple->structural_indexes[idx++]] != ':')) {
			log << warn << "Missing colon after key in object";
			return { false, 6 };
		}

		cont = is_valid_idx(idx);

		{
			if (!cont) {
				goto document_end;
			}

			auto& value = buf[simdjson_imple->structural_indexes[idx++]];

			cont = is_valid_idx(idx);

			switch (value) {
			case '{':
				_stack.back().add_object_element(pool,
					std::move(_key), Object::Make(pool));

				{
					auto& parent = _stack.back();
					auto& child = parent.get_value_list(parent.size() - 1);
					_stack.push_back(child);
					if (cont && buf[simdjson_imple->structural_indexes[idx]] == '}') {
						goto scope_end;
					}
					goto object_begin;
				}
				break;
			case '[':
				_stack.back().add_object_element(pool,
					std::move(_key), Array::Make(pool));

				{
					auto& parent = _stack.back();
					auto& child = parent.get_value_list(parent.size() - 1);
					_stack.push_back(child);
					if (cont && buf[simdjson_imple->structural_indexes[idx]] == ']') {
						goto scope_end;
					}
					goto array_begin;
				}
				break;
			case ',': { log << warn << "wrong comma."; return { false, 7 }; }
			case ':': { log << warn << "wrong colon."; return { false, 8 }; }
			case '}': { log << warn << "wrong }.";     return { false, 9 }; }
			case ']': { log << warn << "wrong ].";     return { false, 10 }; }

			default:
			{
				if (!cont) {
					goto document_end;
				}
				bool e = false;
				_Value _value;

				uint64_t next_idx = 0;

				if (idx < simdjson_imple->n_structural_indexes) {
					next_idx = simdjson_imple->structural_indexes[idx];
				}
				else {
					next_idx = buf_len;
				}

				Convert(pool, _value, &value - buf, next_idx, false, buf, 1, e);
				if (e) { log << warn << "convert error"; return { false, 11 }; }
				
				_stack.back().add_object_element(pool,
					std::move(_key), std::move(_value));
			}
			break;
			}
		}

	object_continue:
		if (!cont) {
			goto document_end;
		}
		{
			char ch = buf[simdjson_imple->structural_indexes[idx++]];

			cont = is_valid_idx(idx);

			switch (ch) {
			case ',':
			{
				if (!cont) {
					goto document_end;
				}

				auto& key_char = buf[simdjson_imple->structural_indexes[idx++]];

				cont = is_valid_idx(idx);

				if (_simdjson_unlikely(key_char != '"')) {
					log << warn << "Key string missing at beginning of field in object";
					//std::cout << StringView(buf + simdjson_imple->structural_indexes[idx - 3], 20) << "\n";
					return { false, 12 };
				}
				bool e = false;

				uint64_t next_idx = 0;

				if (!cont) {
					goto document_end;
				}

				if (idx < simdjson_imple->n_structural_indexes) {
					next_idx = simdjson_imple->structural_indexes[idx];
				}
				else {
					next_idx = buf_len;
				}
				Convert(pool, _key, &key_char - buf, next_idx, true, buf, 1, e);
				if (e) { log << warn << "convert error"; return { false, 12 }; }
			}
			cont = is_valid_idx(idx);
			goto object_field;
			case '}': --idx; goto scope_end;
			case ':': { log << warn << "wrong colon."; return { false, 13 }; }
			default:  log << warn << "No comma between object fields : " << ch << " " << idx << " " << last_idx << " \n"; 
				//std::cout << StringView(&buf[simdjson_imple->structural_indexes[idx - 10]], 100) << "\n";
				return {false, 14};
			}
		}
	scope_end:

		if (idx >= last_idx) {
			goto document_end;
		}

		if (_stack.empty()) {
			// chk parent is array or object ? 
			// } or ] // , or } or ] // before is , -> key : or val , or val ] or { key or [ val
			char ch = buf[simdjson_imple->structural_indexes[idx++]];
			cont = is_valid_idx(idx);

			if (ch == '}') {
				// virtual object
				_Value vo = Object::MakeVirtual(pool);
				vo.as_object()->add_element(pool, _Value(), std::move(ut));
				ut.clear(false);
				ut = std::move(vo);

				goto scope_end;
			}
			else if (ch == ']') {
				// virtual array
				_Value va = Array::MakeVirtual(pool);
				va.as_array()->add_element(pool, std::move(ut));
				ut.clear(false);
				ut = std::move(va);

				goto scope_end;
			}
			else if (ch == ',' && idx < last_idx) {
				ch = buf[simdjson_imple->structural_indexes[idx++]];
				if (ch == '{' || ch == '[') {
					_Value va = Array::MakeVirtual(pool);
					va.as_array()->add_element(pool, std::move(ut));
					va.as_array()->add_element(pool, ch == '{' ? Object::Make(pool) : Array::Make(pool));
					ut.clear(false);
					ut = std::move(va);

					_stack.push_back(ut);
					_stack.push_back(ut.as_structured().get_value_list(1));

					cont = is_valid_idx(idx);
					if (!cont) {
						goto document_end;
					}

					if (is_valid_idx(idx + 1) && ch == '[' && buf[simdjson_imple->structural_indexes[idx + 1]] == ']') {
						goto scope_end;
					}
					if (is_valid_idx(idx + 1) && ch == '{' && buf[simdjson_imple->structural_indexes[idx + 1]] == '}') {
						goto scope_end;
					}

					if (ch == '{') {
						goto object_begin;
					}
					goto array_begin;
				}
				else if (idx < last_idx) {
					ch = buf[simdjson_imple->structural_indexes[idx++]];
					if (ch == ':') {
						idx = idx - 2;
						// virtual object
						_Value vo = Object::MakeVirtual(pool);
						vo.as_object()->add_element(pool, _Value(), std::move(ut));
						ut.clear(false);
						ut = std::move(vo);

						_stack.push_back(ut.as_structured());

						goto object_begin;
					}
					else if (ch == ',' || ch == ']') {
						idx = idx - 2;
						// virtual array
						_Value va = Array::MakeVirtual(pool);
						va.as_array()->add_element(pool, std::move(ut));
						ut.clear(false);
						ut = std::move(va);

						_stack.push_back(ut.as_structured());

						goto array_begin;
					}
					else {
						//std::cout << "before ch is " << buf[simdjson_imple->structural_indexes[idx + 1]] << "\t";
						//std::cout << "ch is " << ch << "\n";
						return { false, -91 };
					}
				}
				else {
					return { false, -911 };
				}
			}
			else {
				return { false, -92 };
			}

			// not reachable..
		}

		if (!_stack.empty()) {
			_stack.pop_back();
		}

		// next idx.
		++idx;
		cont = is_valid_idx(idx);

		if (!cont) {
			goto document_end;
		}
		else {
			if (cont && _stack.empty()) {
				goto scope_end;
			}
			if (_stack.back().is_array()) goto array_continue;
			goto object_continue;
		}
		// ── Array ─────────────────────────────────────────────────────────────
	array_begin:

	array_value:
		if (!cont) {
			goto document_end;
		}

		{
			auto& value = buf[simdjson_imple->structural_indexes[idx++]];

			cont = is_valid_idx(idx);

			switch (value) {
			case '{':
				_stack.back().add_array_element(pool, 
					Object::Make(pool));
				if (!cont) {
					goto document_end;
				}
				{
					auto& parent = _stack.back();
					auto& child = parent.get_value_list(parent.size() - 1);
					_stack.push_back(child);
				if (buf[simdjson_imple->structural_indexes[idx]] == '}') {
					goto scope_end;
				}
					goto object_begin;
				} 

			case '[':
				_stack.back().add_array_element(pool,
					Array::Make(pool));
				if (!cont) {
					goto document_end;
				}
				{
					auto& parent = _stack.back();
					auto& child = parent.get_value_list(parent.size() - 1);
					_stack.push_back(child);
				if (buf[simdjson_imple->structural_indexes[idx]] == ']') {
					goto scope_end;
				}
					goto array_begin;
				}

			case ',': { log << warn << "wrong comma."; return { false, 15 }; }
			case ':': { log << warn << "wrong colon."; return { false, 16 }; }
			case '}': { log << warn << "wrong }.";     return { false, 17 }; }
			case ']': { log << warn << "wrong ].";     return { false, 18 }; }

			default:
			{
				if (!cont) {
					goto document_end;
				}

				_Value _value;
				bool e = false;

				uint64_t next_idx = 0;

				if (idx < simdjson_imple->n_structural_indexes) {
					next_idx = simdjson_imple->structural_indexes[idx];
				}
				else {
					next_idx = buf_len;
				}

				Convert(pool, _value, &value - buf, next_idx, false, buf, 1, e);
				if (e) { log << warn << "convert error"; return { false, 19 }; }
				_stack.back().add_array_element(pool, std::move(_value));
			}
			break;
			}
		}

	array_continue:
		if (!cont) {
			goto document_end;
		}

		switch (buf[simdjson_imple->structural_indexes[idx++]]) {
		case ',': cont = is_valid_idx(idx); goto array_value;
		case ']': --idx; goto scope_end;
		case ':': { log << warn << "wrong colon."; return { false, 20 }; }
		default:  log << warn << "Missing comma between array values " << buf[simdjson_imple->structural_indexes[idx - 1]] << "\n";
			//StringView s((const char*)&buf[simdjson_imple->structural_indexes[idx - 3]], 45);
			//std::cout << s << "\n";
			return {false, 21};
		}

	document_end:
		
		if (idx < last_idx) {
			log << warn << "idx < last_idx" << idx << " " << last_idx << "\n";
			return { false, 23 };
		}

		if (idx < simdjson_imple->n_structural_indexes) {
		//	log << warn << "More than one JSON value at the root of the document";
		//	return { false, 22 };
		}


		{
			if (!_stack.empty()) {
				if (_stack.back() == ut) {
					last_parent = ut.as_structured();
				}
				else {
					last_parent = _stack.back();
				}
			}
			else {
				last_parent = ut.as_structured();
			}
		}

		if (_ut) {
			*_ut = std::move(ut);
		}

		//std::cout << "success";
		return { true, 0 };
	}

	MergeStatus Merge(Arena* pool, StructuredPtr next, StructuredPtr ut, StructuredPtr* ut_next)
	{
		// check!!
		while (ut.get_data_size() >= 1
			&& ut.get_value_list(0).is_structured() && (ut.get_value_list(0).is_virtual()))
		{
			ut = StructuredPtr(ut.get_value_list(0));
		}

		while (true) {

			class StructuredPtr _ut = ut;
			class StructuredPtr _next = next;

			//log << warn  << "chk\n";
			if (ut_next && _ut == *ut_next) { // chk_next_ut
				*ut_next = _next;

				log << info << "chked in merge...\n"; // special case!
			}

			if (_next.is_array() && _ut.is_object()) {
				log << warn << "Error in Merge, next is array but child? is object";
				return MergeStatus::MERGE_ERROR;
			}
			if (_next.is_object() && _ut.is_array()) {
				log << warn << "Error in Merge, next is object but child ? is array";
				return MergeStatus::MERGE_ERROR;
			}

			int start_offset = 0;
			if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
				++start_offset;
			}

			bool e = !_next.MergeWith(pool, _ut, start_offset);
			if (e) {
				return MergeStatus::MERGE_ERROR;
			}

			if (_ut.get_data_size() > 0 && _ut.get_value_list(0).is_structured() && _ut.get_value_list(0).is_virtual()) {
				//clean(_ut.get_value_list(0));
			}

			_ut.clear();

			ut = ut.get_parent();
			next = next.get_parent();


			if (next && ut) {
				//
			}
			else {
				// right_depth > left_depth
				if (!next && ut) {
					return MergeStatus::MERGE_RIGHT_DEEPER;
				}
				else if (next && !ut) {
					return MergeStatus::MERGE_LEFT_DEEPER;
				}

				return MergeStatus::MERGE_SAME;
			}
		}
	}

	std::pair<bool, uint64_t> parser::parse_small2(StringView str, Document& d, uint64_t thr_num) {
		uint64_t error_code = 0;

		auto _ = std::chrono::steady_clock::now();

		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);
		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		_Value ut;
		std::vector<_Value> uts;

		{
			log << info << "simdjson-stage1 start\n";
			auto x = test_.parse(str.data(), str.size());
			if (x.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 error : " << x.error() << "\n";
				return { false, 0 };
			}

			const auto& buf = test_.raw_buf().get();
			const auto buf_len = test_.raw_len();
			auto* simdjson_imple = test_.raw_implementation().get();
			const auto token_length = simdjson_imple->n_structural_indexes;

			d.pool->Clear();
			ut = _Value();

			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - _);
			log << info << dur.count() << "ms\n";

			if (simdjson_imple->n_structural_indexes == 0) {
				return { false, 0 };
			}

			std::vector<uint64_t> _set;

			std::vector<int64_t> start(thr_num + 1);
			//	my_vector<uint64_t> start(thr_num + 1);
			std::vector<uint64_t> last(thr_num);

			for (uint64_t t = 1; t < thr_num; ++t) {
				uint64_t middle = token_length / thr_num * t;
				for (uint64_t i = middle; i + 1 < token_length; ++i) {
					if (buf[simdjson_imple->structural_indexes[i]] == ',') {
						_set.push_back(i + 1); break;
					}
				}
			}

			_set.push_back(0);

			std::sort(_set.begin(), _set.end());
			_set.erase(std::unique(_set.begin(), _set.end()), _set.end());

			start.resize(1 + _set.size());
			last.resize(_set.size());

			int count = 0;
			for (auto x : _set) {
				start[count] = x;
				++count;
			}
			start[_set.size()] = token_length;

			for (uint64_t i = 0; i < _set.size(); ++i) {
				last[i] = start[i + 1];
			}

			std::vector<std::future<std::pair<bool, uint64_t>>> thr_result(_set.size());
			std::vector<StructuredPtr> last_parent(_set.size());
			uts = std::vector<_Value>(_set.size());


			std::vector<std::vector<BlockManager<Arena::Block>>> divided = d.GetAllocator()->DivideBlock();
			std::vector<Arena*> memory_pool = std::vector<Arena*>(_set.size());
			{
				uint64_t i = 0;
				for (auto*& x : memory_pool) {
					if (i < divided[0].size()) {
						x = new Arena(divided[0][i].start_block, divided[0][i].last_block,
							divided[1][i].start_block, divided[1][i].last_block);
					}
					else {
						x = new Arena();
					}
					++i;
				}
			}

			for (uint64_t i = 0; i < _set.size(); ++i) {
				uts[i] = _Value();
				last_parent[i] = nullptr;
				thr_result[i] = pool->enqueue(_parse, buf, buf_len, &uts[i], simdjson_imple, std::ref(memory_pool[i]), start[i], last[i], std::ref(last_parent[i]));
			}
			bool pass = true;
			for (auto& x : thr_result) {
				auto result = x.get();
				pass = pass && result.first;

				//std::cout << (int64_t)result.second << "ends\n";
			}

			for (uint64_t i = 0; i < memory_pool.size(); ++i) {
				d.GetAllocator()->link_from(memory_pool[i]);
			}

			if (!pass) {
				goto error;
			}
			
			ut = std::move(uts[0]); 
			
			{
				if (ut.is_structured() && ut.as_structured().get_data_size() > 0 && ut.as_structured().get_value_list(0).is_structured()
					&& (ut.as_structured().get_value_list(0).is_virtual())) {
					log << warn << "not valid json1\n";
					error_code = 1;
					goto error;
				}

				for (uint64_t i = 1; i < uts.size(); ++i) {
					MergeStatus merge_result = Merge(d.GetAllocator(), last_parent[i - 1], uts[i], &last_parent[i]);

					if (MergeStatus::MERGE_RIGHT_DEEPER == merge_result) {
						log << warn << "chk " << i << "\n";
						log << warn << "not valid json2\n";
						error_code = 4;
						goto error;
					}
					else if (i == uts.size() - 1 && MergeStatus::MERGE_LEFT_DEEPER == merge_result) {
						log << warn << "not valid json3\n";
						error_code = 5;
						goto error;
					}
				}

				if (last_parent[uts.size() - 1] && !(last_parent[uts.size() - 1].get_parent() == nullptr)) {
					log << warn << "not valid json4\n";
					error_code = 2;
					goto error;
				}

				/* 
				if (ut.is_structured() && ut.as_structured().get_data_size() > 1) { // bug fix..
					log << warn << "not valid json5\n";
					throw 6;
				}
				*/
			}

			d.Get() = std::move(ut);
			return { true, 0 };

		error:
			//
			return { false, error_code };
		}

		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - _);
		log << info << "parse_small2 " << dur.count() << "ms\n";

		return { true, 0 };
	}

	std::pair<bool, uint64_t> parser::parse(const std::string& fileName, Document& d, uint64_t thr_num)
	{
		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);
		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		_Value& ut = d.Get(); 

		uint64_t length = 0;

		auto _ = std::chrono::steady_clock::now();

		uint64_t* count_vec = nullptr;
		{

			log << info << "simdjson-stage1 start\n";
			// not static??
			auto x = test_.load(fileName);

			if (x.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 error : ";
				log << warn << x.error() << "\n";

				//CLAUJSON_FAIL(_simdjson::error_message(x.CLAUJSON_FAIL()));

				return { false, 0 };
			}

			auto a = std::chrono::steady_clock::now();
			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(a - _);
			log << info << dur.count() << "ms\n";
			
			_ = std::chrono::steady_clock::now();
			const auto& buf = test_.raw_buf().get();
			const auto buf_len = test_.raw_len();

			auto* simdjson_imple_ = test_.raw_implementation().get();

			d.pool->Clear(); //
			ut = _Value();

			std::vector<int64_t> start(thr_num + 1);
			//my_vector<int> key;

			a = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(a - _);
			log << info << dur.count() << "ms\n";


			{
				uint64_t how_many = simdjson_imple_->n_structural_indexes;
				length = how_many;

				start[0] = 0;
				for (uint64_t i = 1; i < thr_num; ++i) {
					start[i] = how_many / thr_num * i;
				}
			}

			if (length == 0) {
				log << warn << "empty string is not valid json";
				return { false, 0 };
			}

			auto b = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);
			log << info << "valid1 " << dur.count() << "ms\n";

			b = std::chrono::steady_clock::now();

				std::vector<uint64_t> _set;
			//if (!is_valid(test, length - 1)) {
			//	return { false, 0 };
			//}
			// find ,
			{

				auto a = std::chrono::steady_clock::now();
								
				//if (use_all_function) 
				{

				//	my_vector<uint64_t> start(thr_num + 1);
					std::vector<uint64_t> last(thr_num);

					std::vector<int> start_state(thr_num);
					for (auto& x : start_state) {
						x = -1;
					}
					std::vector<int> last_state(thr_num);
					for (auto& x : last_state) {
						x = -1;
					}
					for (uint64_t t = 1; t < thr_num; ++t) {
						uint64_t middle = length / thr_num * t;
						for (uint64_t i = middle; i < length; ++i) {
							if (buf[simdjson_imple_->structural_indexes[i]] == ',') {
								_set.push_back(i); break;
							}
						}
					}

					_set.push_back(0);

					std::sort(_set.begin(), _set.end());
					_set.erase(std::unique(_set.begin(), _set.end()), _set.end());

					start.resize(1 + _set.size());
					last.resize(_set.size());

					int count = 0;
					for (auto x : _set) {
						start[count] = x;
						++count;
					}
					start[_set.size()] = length - 1;

					for (uint64_t i = 0; i < _set.size(); ++i) {
						last[i] = start[i + 1];
					}

					std::vector<Vector<int8_t>> is_array(_set.size()), is_virtual_array(_set.size());
					std::vector<std::future<bool>> thr_result(_set.size());
					//int err = 0;

					count_vec = (uint64_t*)malloc(length * sizeof(uint64_t));
					if (!count_vec) {
						log << "malloc fail in parse function.";
						return { false, -55 };
					}

					if (thr_num > 1) {
						std::vector<int64_t> max_depth(_set.size());
						std::vector<int64_t> count_(_set.size());

						for (uint64_t i = 0; i < _set.size(); ++i) {
							thr_result[i] = pool->enqueue(is_valid2, std::ref(test_), start[i], last[i], &start_state[i], &last_state[i],
								&is_array[i], &is_virtual_array[i], true, count_vec, &max_depth[i], &count_[i]);
						}
						std::vector<int> result(_set.size());

						for (uint64_t i = 0; i < _set.size(); ++i) {
							result[i] = static_cast<int>(thr_result[i].get());
						}

						for (uint64_t i = 0; i < result.size(); ++i) {
							if (result[i] == false) {
								free(count_vec);
								return { false, -1 };
							}
						}

						for (uint64_t i = 0; i < _set.size() - 1; ++i) {
							if (start_state[i + 1] != last_state[i]) { // need more tests.
								free(count_vec); return { false, -2 };
							}
						}

						if (is_virtual_array[0].empty() == false) { // first block has no virtual array or virtual object.!
							free(count_vec); return { false, -3 };
						}

						for (uint64_t i = 1; i < _set.size(); ++i) {
							if (is_array[0].empty()) {
								free(count_vec);
								return { false, -5 };
							}

							if (false == is_virtual_array[i].empty()) {
								// remove? matched is_array(or object) and is_virtual_array(or object)
								if (is_array[0].size() >= is_virtual_array[i].size()) {
									for (uint64_t j = 0; j < is_virtual_array[i].size(); ++j) {
										if (is_array[0].back() != is_virtual_array[i][j]) {
											free(count_vec); return { false, -3 };
										}
										is_array[0].pop_back();
									}
								}
								else {
									free(count_vec); return { false, -3 };
								}
							}
							// added...
							for (uint64_t x = 0; x < is_array[i].size(); ++x) {
								is_array[0].push_back(is_array[i][x]);
							}

							//is_array[0].insert(is_array[0].end(), is_array[i].begin(), is_array[i].end());
						}

						if (false == is_array[0].empty()) {
							free(count_vec); return { false, -4 };
						}
						
						int64_t sum = max_depth[0];
						for (uint64_t i = 1; i < max_depth.size(); ++i) {
							sum = std::max(sum, count_[i - 1] + max_depth[i]);
							count_[i] += count_[i - 1];
						}
						log << info << "max depth " << sum << "\n";
						if (sum > DEPTH_MAX) {
							log << warn << "too deep json";
							free(count_vec);
							return { false, -10 };
						}
					}
					else {
						int start_state = 0;
						int last_state = 0;
						int64_t max_depth = 0;

						if (!is_valid2(test_, 0, length - 1, &start_state, &last_state, 
							nullptr, nullptr, true, count_vec, &max_depth)) {
							free(count_vec);
							return { false, 0 };
						}
						log << info << "max depth " << max_depth << "\n";
						if (max_depth > DEPTH_MAX) {
							log << warn << "too deep json";
							free(count_vec);
							return { false, -10 };
						}
					}
				}

				dur = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - a);
				log << info << "test time " << dur.count() << "ms\n";
			}
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - b);
			log << info << dur.count() << "ms\n";

			b = std::chrono::steady_clock::now();

			start[_set.size()] = length;
			thr_num = _set.size();

			LoadData2 p(pool.get());
						
			if (false == p.parse(ut, d.pool, buf, buf_len, simdjson_imple_, length, start, count_vec,
				thr_num, nullptr)) // 0 : use all thread..
			{
				free(count_vec);
				return { false, 0 };
			}
			auto c = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(c - b);

			log << info << dur.count() << "ms\n";
		}
		auto c = std::chrono::steady_clock::now();
		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(c - _);
		log << info << dur.count() << "ms\n";

		free(count_vec);
		return  { true, length };
	}
	



	
	/*
	Object2 ParseObject(Document2* d, Wizard* wiz,  _simdjson::dom::parser_for_claujson* scanner, uint64_t start) {
		//Object2 obj(d);

		//Primitive2 key;

		auto* buf = scanner->raw_buf().get();
		auto* tokens = scanner->raw_implementation()->structural_indexes.get();

		// while() {
			// chk key
			// chk :
			// chk value
			// chk (,)
		// }

		//obj.add_element(key, value);

		return obj;
	}
	Array2 ParseArray(Document2* d, Wizard* wiz, _simdjson::dom::parser_for_claujson* scanner, uint64_t start) {
		return {d};
	}
	Primitive2 ParsePrimitive(Document2* d, Wizard* wiz, _simdjson::dom::parser_for_claujson* scanner, uint64_t start) {
		return {};
	}

	void Parse(Document2* d, Wizard* wiz, _simdjson::dom::parser_for_claujson* scanner, uint64_t start = 0) {
		auto* buf = scanner->raw_buf().get();
		auto* tokens = scanner->raw_implementation()->structural_indexes.get();
		
		if (buf[tokens[start]] == '{') {
			//ParseObject(d, wiz, scanner, start + 1);
		}
		else if (buf[tokens[0]] == '[') {
			//ParseArray(d, wiz, scanner, start + 1);
		}
		else {
			///ParsePrimitive(d, wiz,scanner, start + 1);
		}
	}

	// experimental...
	std::pair<bool, uint64_t> parser::parse2(const std::string& fileName, Document2*& d, uint64_t thr_num)
	{
		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);
		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		uint64_t length = 0;

		auto _ = std::chrono::steady_clock::now();

		uint64_t* count_vec = nullptr;
		{
			log << info << "simdjson-stage1 start\n";
			auto x = test_.load(fileName);

			if (x.CLAUJSON_FAIL() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 error : ";
				log << warn << x.CLAUJSON_FAIL() << "\n";

				//CLAUJSON_FAIL(_simdjson::error_message(x.CLAUJSON_FAIL()));

				return { false, 0 };
			}

			const auto& buf = test_.raw_buf();
			const auto buf_len = test_.raw_len();
			auto* simdjson_imple_ = test_.raw_implementation().get(); // token array.
			const auto token_len = simdjson_imple_->n_structural_indexes;
			const auto* tokens = simdjson_imple_->structural_indexes.get();
			

			Document2* dom = new Document2;
			Wizard* wiz = new Wizard(dom);

			{
				Parse(dom, wiz, &test_);
				// if(d) { } // ?
				d = dom;
			}
		}
		

		return { true, length };
	}
	*/
	
	State::State(Document* _doc) {
		this->doc = _doc;
		this->pj = PartialJson::Make(_doc->GetAllocator());
		ptr = this->pj;
	}

	State::~State() {
		if (this->pj.is_valid()) {
			clean(this->pj);
		}
	}

	void State::clear() {
		this->state = 0;
		this->vec.clear();
		this->depth_base = 0;
		this->depth_max = 0;
		this->next_state = 0;
		this->first = 0;
		this->is_array.clear();
		this->next_start = 0;
		this->_is_last = false;
		//this->pj.clear(true);
		this->doc->GetAllocator()->Clear();
		this->doc->Get() = _Value();
		clean(this->pj); pj = PartialJson::Make(this->doc->GetAllocator());
		this->ptr = this->pj;
		this->_ends_with_remain = false;
		this->_return_ = false;
		this->_offset = 0;
	}

	// chk clear()?
	[[nodiscard]]
	_Value State::release() {
		auto x = pj.as_partial_json();
		_Value result = _Value(x);
		this->ptr = nullptr;
		this->pj.clear(true);
		return (result);
	}

	MergeStatus State::merge(StructuredPtr other, StructuredPtr* other_now) {
		//
		MergeStatus ret = LoadData2::Merge(this->doc->GetAllocator(), this->ptr, other, other_now);

		this->ptr = *other_now;

		return ret;
	}

	class AutoStateLocal {
	private:
		State* s;
	public:
		AutoStateLocal(State& s) {
			this->s = &s;
		}

		~AutoStateLocal() {
			this->s->pop();
			this->s->next();
		}
	};

	// only one item json -> [ value ] // chk?
	std::pair<bool, uint64_t> parser::parse_str_streaming(StringView str, State& s, Document& d, uint64_t thr_num)
	{
		//claujson::clean(d.Get());

		_Value& ut = d.Get();

		//log << info << str << "\n";

		if (thr_num <= 0) {
			thr_num = 1; //thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);
		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		uint64_t length = 0;

		auto _ = std::chrono::steady_clock::now();
		uint64_t* count_vec = nullptr;

		{
			auto _str = s.push(str);
			if (s.is_last() && s.ends_with_remain()) {
				// remain exist <- not valid json!
				log << warn << "not valid json : remain exist";
				return { false, -111 };
			}

			if (str.empty() == false && _str.empty()) {
				return { true, -1000 };
			}

			str = _str;
		}

		AutoStateLocal local = s;

		{
			//std::cout << StringView(str.data(), str.size()) << "\n";
			//std::cout << StringView(str.data(), 16) << "\n";
			//std::cout << StringView(str.data() + str.size() - 16, 16) << "\n";
//
			auto x = test_.parse(str.data(), str.length());
			if (x.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 errorx : ";
				log << warn << x.error() << "\n";

				return { false, 0 };
			}
			auto x_length = test_.raw_implementation().get()->n_structural_indexes;
			auto y = test_.parse(str.data(), str.length() + s.offset());
			//std::cout << "parsey " << str.length() << " " << s.offset() << "\n";
			if (y.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 errory : ";
				log << warn << y.error() << "\n";

				return { false, 0 };
			}

			const auto& buf = test_.raw_buf().get();
			const auto buf_len = test_.raw_len();
			auto* simdjson_imple_ = test_.raw_implementation().get();
			
			std::vector<int64_t> start(thr_num + 1);

			auto a = std::chrono::steady_clock::now();
			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(a - _);
			log << info << dur.count() << "ms\n";

			{
				uint64_t how_many = simdjson_imple_->n_structural_indexes;

				if (s.offset() != 0) {
					how_many = x_length;
				}
				length = how_many;

				start[0] = 0;
				for (uint64_t i = 1; i < thr_num; ++i) {
					start[i] = how_many / thr_num * i;
				}
			}

			if (length == 0) {
				log << warn << "empty string is not valid json";
				return { false, 0 };
			}

			auto b = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - a);

			log << info << dur.count() << "ms\n";
			b = std::chrono::steady_clock::now();

			std::set<uint64_t> _set;
			{
				std::vector<uint64_t> last(thr_num);

				my_vector<int> start_state(d.GetAllocator(), thr_num);
				for (auto& x : start_state) {
					x = -1;
				}
				my_vector<int> last_state(d.GetAllocator(), thr_num);
				for (auto& x : last_state) {
					x = -1;
				}
				for (uint64_t i = 1; i < thr_num; ++i) {
					uint64_t middle = length / thr_num * i;
					for (uint64_t i = middle; i < length; ++i) {
						if (buf[simdjson_imple_->structural_indexes[i]] == ',') {
							middle = i; _set.insert(i); break;
						}

						if (i == length - 1) {
							middle = length;
						}
					}
				}

				_set.insert(0);

				start.resize(1 + _set.size());
				last.resize(_set.size());

				int count = 0;
				for (auto x : _set) {
					start[count] = x;
					++count;
				}
				start[_set.size()] = length - 1;

				for (uint64_t i = 0; i < _set.size(); ++i) {
					last[i] = start[i + 1];
				}

				my_vector<Vector<int8_t>> is_array(d.GetAllocator(), _set.size()), is_virtual_array(d.GetAllocator(), _set.size());
				my_vector<std::future<bool>> thr_result(d.GetAllocator(), _set.size());
				count_vec = (uint64_t*)malloc(length * sizeof(uint64_t));
				if (!count_vec) {
					log << warn << "malloc fail in parse_str function.";
					return { false, -55 };
				}
				my_vector<int64_t> count_open_(d.GetAllocator(), _set.size());
				my_vector<int64_t> count_(d.GetAllocator(), _set.size());
				for (auto& x : count_open_) {
					x = 0;
				}
				for (auto& x : count_) {
					x = 0;
				}
				for (uint64_t i = 0; i < _set.size(); ++i) {
					thr_result[i] = pool->enqueue(is_valid2, std::ref(test_), start[i], last[i], &start_state[i], &last_state[i],
						&is_array[i], &is_virtual_array[i], s.is_first(), count_vec, &count_open_[i], &count_[i]);
				}

				std::vector<int> vec(_set.size());

				for (uint64_t i = 0; i < _set.size(); ++i) {
					vec[i] = (int)thr_result[i].get();
				}

				bool result = true;

				for (uint64_t i = 0; i < vec.size(); ++i) {
					if (vec[i] == false) {
						free(count_vec);
						return { false, -1 };
					}
				}

				for (uint64_t i = 0; i < _set.size() - 1; ++i) {
					if (start_state[i + 1] != last_state[i]) { // todo - save state in s?
						free(count_vec);
						return { false, -2 };
					}
				}

				/*
				//chk..
				if (!s.is_first()) {
					if (s.next_state != start_state[0]) {
						free(count_vec);
						// debug.
						log << info << s.next_state << " " << start_state[0] << "\n";
						return { false, -22 };
					}
				}
				s.next_state = last_state[_set.size() - 1];
				*/

				if (s.is_first()) {
					if (is_virtual_array[0].empty() == false) { // first block has no virtual array or virtual object.!
						free(count_vec);
						return { false, -31 };
					}
				}

				if (s.is_first()) {

					for (uint64_t i = 1; i < _set.size(); ++i) {
						// first block one more [ or { ... ?
						if (is_array[0].empty()) {
							free(count_vec);
							return { false, -5 };
						}

						// link check?
						if (false == is_virtual_array[i].empty()) {
							//  
							if (is_array[0].size() >= is_virtual_array[i].size()) {
								for (uint64_t j = 0; j < is_virtual_array[i].size(); ++j) {
									if (is_array[0].back() != is_virtual_array[i][j]) {
										free(count_vec);
										return { false, -32 };
									}
									is_array[0].pop_back();
								}
							}
							else {
								free(count_vec);
								return { false, -33 };
							}
						}

						for (uint64_t x = 0; x < is_array[i].size(); ++x) {
							is_array[0].push_back(is_array[i][x]);
						}
					}

					if (s.is_last() && false == is_array[0].empty()) {
						free(count_vec);
						return { false, -40 };
					}

					s.is_array = std::move(is_array[0]);
					log << info << s.is_array.size() << "test\n";
				}
				else {
					for (uint64_t i = 0; i < _set.size(); ++i) {
						// link check?
						if (false == is_virtual_array[i].empty()) {
							//  
							if (s.is_array.size() >= is_virtual_array[i].size()) {
								for (uint64_t j = 0; j < is_virtual_array[i].size(); ++j) {
									if (s.is_array.back() != is_virtual_array[i][j]) {
										free(count_vec);
										log << info << i << " " << j << "\n";
										return { false, -34 };
									}
									s.is_array.pop_back();
								}
							}
							else {
								free(count_vec);
								return { false, -35 };
							}
						}

						for (uint64_t x = 0; x < is_array[i].size(); ++x) {
							s.is_array.push_back(is_array[i][x]);
						}
					}


					log << info << s.is_array.size() << "test\n";

					if (s.is_last() && false == s.is_array.empty()) {
						free(count_vec);
						//std::cout << s.is_array.size() << "\n";
						return { false, -400 };
					}
				}

				/*
				int64_t sum = 0;
				sum = std::max(sum, s.depth_base + count_open_[0]);
				count_[0] += s.depth_base;
				for (uint64_t i = 1; i < count_open_.size(); ++i) {
					sum = std::max(sum, count_[i - 1] + count_open_[i]);
					count_[i] += count_[i - 1];
				}
				log << info << "depth max " << sum << "\n";
				if (sum > 1024) {
					free(count_vec); return { false, -10 };
				}
				s.depth_max = sum;
				s.depth_base = count_.back();
				*/

				if (s.is_last() && s.depth_base != 0) {
					log << info << s.depth_base << "\n";
					log << warn << "depth is not zero.\n";
				}
			}

			dur = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - b);
			log << info << dur.count() << "ms\n";

			b = std::chrono::steady_clock::now();


			start[_set.size()] = length;
			thr_num = _set.size();

			LoadData2 p(pool.get());

			if (false == p.parse(ut, d.GetAllocator(), buf, buf_len, simdjson_imple_, length, start, count_vec,
				thr_num, &s)) { // if thr_num is 0 : use all thread?
				free(count_vec);
				return { false, 0 };
			}

			auto c = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(c - b);
			log << info << dur.count() << "ms\n";

			free(count_vec);
			return  { true, length };
		}
	}


	std::pair<bool, uint64_t> parser::parse_str(StringView str, Document& d, uint64_t thr_num)
	{
		_Value& ut = d.Get(); 

		//log << info << str << "\n";

		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);

		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		uint64_t length = 0;

		auto _ = std::chrono::steady_clock::now();
		uint64_t* count_vec = nullptr;
		{
			auto x = test_.parse(str.data(), str.length());

			if (x.error() != _simdjson::error_code::SUCCESS) {
				log << warn << "stage1 error : ";
				log << warn << x.error() << "\n";

				return { false, 0 };
			}

			auto b = std::chrono::steady_clock::now();
			auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(b - _);

			log << info << dur.count() << "ms\n";

			_ = std::chrono::steady_clock::now();

			const auto& buf = test_.raw_buf().get();
			const auto buf_len = test_.raw_len();
			auto* simdjson_imple_ = test_.raw_implementation().get();

			auto a = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(a - _);
			log << info << dur.count() << "ms\n";

			d.pool->Clear(); //
			ut = _Value();

			std::vector<int64_t> start(thr_num + 1);
			//my_vector<int> key;

			{
				uint64_t how_many = simdjson_imple_->n_structural_indexes;
				length = how_many;

				start[0] = 0;
				for (uint64_t i = 1; i < thr_num; ++i) {
					start[i] = how_many / thr_num * i;
				}
			}

			if (length == 0) {
				log << warn << "empty string is not valid json";
				return { false, 0 };
			}

			b = std::chrono::steady_clock::now();

			//if (use_all_function)
			
			std::vector<uint64_t> _set;
			{
				//my_vector<uint64_t> start(thr_num + 1);
				std::vector<uint64_t> last(thr_num);

				std::vector<int> start_state(thr_num);
				std::vector<int> last_state(thr_num);
				for (auto& x : start_state) { x = -1; }
				for (auto& x : last_state) { x = -1; }

				for (uint64_t i = 1; i < thr_num; ++i) {
					uint64_t middle = length / thr_num * i;
					for (uint64_t i = middle; i < length; ++i) {
						if (buf[simdjson_imple_->structural_indexes[i]] == ',') {
							middle = i; _set.push_back(i); break;
						}

						if (i == length - 1) {
							middle = length;
						}
					}
				}

				_set.push_back(0);
				std::sort(_set.begin(), _set.end());
				_set.erase(std::unique(_set.begin(), _set.end()), _set.end());

				start.resize(1 + _set.size());
				last.resize(_set.size());

				int count = 0;
				for (auto x : _set) {
					start[count] = x;
					++count;
				}
				start[_set.size()] = length - 1;

				for (uint64_t i = 0; i < _set.size(); ++i) {
					last[i] = start[i + 1];
				}

				std::vector<int64_t> max_depth(_set.size());
				std::vector<int64_t> count_(_set.size());
				std::vector<Vector<int8_t>> is_array(_set.size()), is_virtual_array(_set.size());
				std::vector<std::future<bool>> thr_result(_set.size());
				count_vec = (uint64_t*)malloc(length * sizeof(uint64_t));
				if (!count_vec) {
					log << "malloc fail in parse_str function.";
					return { false, -55 };
				}
				for (uint64_t i = 0; i < _set.size(); ++i) {
					thr_result[i] = pool->enqueue(is_valid2, std::ref(test_), start[i], last[i], &start_state[i], &last_state[i],
						&is_array[i], &is_virtual_array[i], true, count_vec, &max_depth[i], &count_[i]);
				}
				std::vector<int> vec(_set.size());

				for (uint64_t i = 0; i < _set.size(); ++i) {
					vec[i] = (int)thr_result[i].get();
				}

				bool result = true;

				for (uint64_t i = 0; i < vec.size(); ++i) {
					if (vec[i] == false) {
						free(count_vec); 
						return { false, -1 };
					}
				}

				for (uint64_t i = 0; i < _set.size() - 1; ++i) {
					if (start_state[i + 1] != last_state[i]) {
						free(count_vec); 
						return { false, -2 };
					}
				}

				if (is_virtual_array[0].empty() == false) { // first block has no virtual array or virtual object.!
					free(count_vec); 
					return { false, -3 };
				}

				for (uint64_t i = 1; i < _set.size(); ++i) {
					if (is_array[0].empty()) {
						free(count_vec);
						return { false, -5 };
					}

					if (false == is_virtual_array[i].empty()) {
						//  
						if (is_array[0].size() >= is_virtual_array[i].size()) {
							for (uint64_t j = 0; j < is_virtual_array[i].size(); ++j) {
								if (is_array[0].back() != is_virtual_array[i][j]) {
									free(count_vec);
									return { false, -3 };
								}
								is_array[0].pop_back();
							}
						}
						else {
							free(count_vec); 
							return { false, -3 };
						}
					}

					for (uint64_t x = 0; x < is_array[i].size(); ++x) {
						is_array[0].push_back(is_array[i][x]);
					}
					
					//is_array[0].insert(is_array[0].end(), is_array[i].begin(), is_array[i].end());
				}

				if (false == is_array[0].empty()) {
					free(count_vec); 
					return { false, -4 };

				}

				int64_t sum = max_depth[0];
				for (uint64_t i = 1; i < max_depth.size(); ++i) {
					sum = std::max(sum, count_[i - 1] + max_depth[i]);
					count_[i] += count_[i - 1];
				}
				log << info << "max depth " << sum << "\n";
				log << info << "depth max " << DEPTH_MAX << "\n";
				if (sum > DEPTH_MAX) {
					log << warn << "too deep json";
					free(count_vec);
					return { false, -10 };
				}

			}
			//else {
			//	if (!is_valid(test, length)) {
			//		free(count_vec); return { false, 0 };
			//	}
			//}

			dur = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - b);
			log << info << dur.count() << "ms\n";

			b = std::chrono::steady_clock::now();

			start[_set.size()] = length;
			thr_num = _set.size();

			LoadData2 p(pool.get());

			if (false == p.parse(ut, d.pool, buf, buf_len, simdjson_imple_, length, start, count_vec,
				thr_num, nullptr)) // 0 : use all thread..
			{
				free(count_vec);
				return { false, 0 };
			}
			auto c = std::chrono::steady_clock::now();
			dur = std::chrono::duration_cast<std::chrono::milliseconds>(c - b);
			log << info << dur.count() << "ms\n";
		}
		auto c = std::chrono::steady_clock::now();
		auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(c - _);
		log << info << dur.count() << "ms\n";

		free(count_vec);
		return  { true, length };
	}

#if __cpp_lib_char8_t
	// C++20~
	std::pair<bool, uint64_t> parser::parse_str(std::u8string_view str, Document& d, uint64_t thr_num) {
		return parse_str(StringView(reinterpret_cast<const char*>(str.data()), str.size()), d, thr_num);
	}
#endif

	writer::writer(int thr_num) {
		pool = pool_init(thr_num);
	}
		
	std::string writer::write_to_str(const _Value& global, bool pretty) {
		LoadData2 p(pool.get()); 
		return p.write_to_str(global, pretty);
	}

	std::string writer::write_to_str2(const _Value& global, bool pretty) {
		LoadData2 p(pool.get());
		return p.write_to_str2(global, pretty);
	}

	void writer::write(const std::string& fileName, const _Value& global, bool pretty) {
		LoadData2 p(pool.get());
		p.write(fileName, global, pretty, false);
	}

	void writer::write_parallel(Arena* memory_pool, const std::string& fileName, _Value& j, uint64_t thr_num, bool pretty) {
		LoadData2 p(pool.get()); 
		p.write_parallel(memory_pool, fileName, j, thr_num, pretty);
	}
	void writer::write_parallel2(const std::string& fileName, const _Value& j, uint64_t thr_num, bool pretty) {
		LoadData2 p(pool.get()); 
		p.write_parallel2(fileName, j, thr_num, pretty);
	}

	static std::string escape_for_json_pointer(std::string str) {
		// 1. ~ -> ~0
		// 2. / -> ~1
		
		{
			uint64_t idx = 0;
			idx = str.find('~');
			while (idx != std::string::npos) {
				str = str.replace(str.begin() + idx, str.begin() + idx + 1, "~0");
				idx = str.find("~", idx + 2);
			}
		}

		{
			uint64_t idx = 0;
			idx = str.find('/');
			while (idx != std::string::npos) {
				str = str.replace(str.begin() + idx, str.begin() + idx + 1, "~1");
				idx = str.find('/', idx + 2);
			}
		}

		return str;
	}


	struct DiffKeys {
		Arena   arena;
		_Value  op_str;
		_Value  path_str;
		_Value  value_str;
		_Value  key_str;
		_Value  last_key_str;
		_Value  last_idx_str;
		_Value  replace_str;
		_Value  remove_str;
		_Value  add_str;

		DiffKeys()
			: arena()
			, op_str(&arena, "op"sv)
			, path_str(&arena, "path"sv)
			, value_str(&arena, "value"sv)
			, key_str(&arena, "key"sv)
			, last_key_str(&arena, "last_key"sv)
			, last_idx_str(&arena, "last_idx"sv)
			, replace_str(&arena, "replace"sv)
			, remove_str(&arena, "remove"sv)
			, add_str(&arena, "add"sv)
		{}

		// 복사/이동 금지 (_Value가 이동 전용)
		DiffKeys(const DiffKeys&) = delete;
		DiffKeys& operator=(const DiffKeys&) = delete;
	};

	inline DiffKeys& get_diff_keys() {
		static DiffKeys instance; // C++11: 스레드 안전 초기화 보장
		return instance;
	}


	static _Value _diff(Arena* pool, const _Value& x, const _Value& y, 
		my_vector<_Value>& route) {
		_Value result;
		{
			_Value temp = Array::Make(pool);
			if (temp.as_array() == nullptr) {
				return _Value(nullptr, false);
			}
			result = std::move(temp);
		}

		Array* j = result.as_array();

		if (x == y) {
			return result;
		}
	
		if (x.type() != y.type()) {
			_Value obj = Object::Make(pool);
			
			if (obj.as_object() == nullptr) {
				//clean(result);
				return _Value(nullptr, false);
			}

			obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool), 
				get_diff_keys().replace_str.clone(pool));
			{
				_Value temp = Array::Make(pool);
				if (temp.as_array() == nullptr) {
					//clean(result);
					return _Value(nullptr, false);
				}
				for (uint64_t i = 0; i < route.size(); ++i) {
					temp.as_array()->add_element(pool, route[i].clone(pool));
				}
				obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), 
					std::move(temp));
			}
			
			obj.as_object()->add_element(pool, get_diff_keys().value_str.clone(pool), 
				_Value(y.clone(pool)));

			j->add_element(pool, std::move(obj));
			return result;
		}

	

		switch (x.type()) {
		case _ValueType::ARRAY:
		case _ValueType::OBJECT:
		{
			const _Value& jx = x;
			const _Value& jy = y;

			if (jx.is_array()) {
				uint64_t i = 0;
				uint64_t sz_x = jx.as_array()->get_data_size();
				uint64_t sz_y = jy.as_array()->get_data_size();

				for (; i < sz_x && i < sz_y; ++i) {
					route.push_back(pool, _Value(i));

					_Value inner_diff = _diff(pool, 
						jx.as_array()->get_value_list(i), jy.as_array()->get_value_list(i), route);

					route.pop_back();

					{
						Array* w = inner_diff.as_array();
						uint64_t sz_w = w->get_data_size();

						for (uint64_t t = 0; t < sz_w; ++t) {
							_Value temp = std::move(w->get_value_list(t));
							if (temp.is_array()) {
								j->add_element(pool, _Value(temp.as_array()));
							}
							else if (temp.is_object()) {
								j->add_element(pool, _Value(temp.as_object()));
							}
						}

						//clean(inner_diff);
					}
				}

				if (i < sz_x) {
					for (uint64_t _i = sz_x; _i > i; --_i) {
						_Value obj = Object::Make(pool);
						
						if (obj.as_object() == nullptr) {
							//clean(result);
							return _Value(nullptr, false);
						}

						obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool),
							get_diff_keys().remove_str.clone(pool));

						{
							_Value temp = Array::Make(pool);
							
							if (temp.as_array() == nullptr) {
								//clean(result);
								return _Value(nullptr, false);
							}
							for (uint64_t i = 0; i < route.size(); ++i) {
								temp.as_array()->add_element(pool, route[i].clone(pool));
							}
							obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), std::move(temp));
						}

						//obj->add_element(get_diff_keys().path_str.clone(pool), _Value(route));

						obj.as_object()->add_element(pool, get_diff_keys().last_idx_str.clone(pool), _Value(_i - 1));

						j->add_element(pool, std::move(obj));
					}
				}
				else {
					for (; i < sz_y; ++i) {
						_Value obj = Object::Make(pool);
						
						if (obj.as_object() == nullptr) {
							//clean(result);
							return _Value(nullptr, false);
						}

						obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool), get_diff_keys().add_str.clone(pool));

						{
							_Value temp = Array::Make(pool);
							
							if (temp.as_array() == nullptr) {
								//clean(result);
								//delete obj;
								return _Value(nullptr, false);
							}
							for (uint64_t i = 0; i < route.size(); ++i) {
								temp.as_array()->add_element(pool, route[i].clone(pool));
							}
							obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), std::move(temp));
						}
						//obj->add_element(get_diff_keys().path_str.clone(pool), _Value(route));

						obj.as_object()->add_element(pool, get_diff_keys().value_str.clone(pool), _Value(jy.as_array()->get_value_list(i).clone(pool)));

						j->add_element(pool, std::move(obj));
					}
				}
			}
			else if (jx.is_object()) {
				uint64_t sz_x = jx.as_object()->get_data_size();
				uint64_t sz_y = jy.as_object()->get_data_size();

				for (uint64_t i = sz_x; i > 0; --i) {
					const _Value& key = jx.as_object()->get_key_list(i - 1);
					uint64_t idx = jy.as_object()->find(key);
					if (idx != Object::npos) {
						route.push_back(pool, key.clone(pool));
						
						_Value inner_diff = _diff(pool, (jx.as_object()->get_value_list(i - 1)), 
							jy.as_object()->get_value_list(idx), route);

						route.pop_back();

						{
							Array* w = inner_diff.as_array();
							uint64_t sz_w = w->get_data_size();

							for (uint64_t t = 0; t < sz_w; ++t) {
								_Value temp = std::move(w->get_value_list(t));
								if (temp.is_array()) {
									j->add_element(pool, _Value(temp.as_array()));
								}
								else if (temp.is_object()) {
									j->add_element(pool, _Value(temp.as_object()));
								}
							}

						//	clean(inner_diff);
						}
					}
					else {
						_Value obj = Object::Make(pool);
						
						if (obj.as_object() == nullptr) {
							//clean(result);
							return _Value(nullptr, false);
						}
						obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool), get_diff_keys().remove_str.clone(pool));

						{
							_Value temp = Array::Make(pool);
							
							if (temp.as_array() == nullptr) {
								//clean(result);
								//delete obj;
								return _Value(nullptr, false);
							}
							for (uint64_t i = 0; i < route.size(); ++i) {
								temp.as_array()->add_element(pool, route[i].clone(pool));
							}
							obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), std::move(temp));
						}
						
						//obj->add_element(get_diff_keys().path_str.clone(pool), _Value(route));
						
						obj.as_object()->add_element(pool, get_diff_keys().last_key_str.clone(pool), key.clone(pool));

						j->add_element(pool, std::move(obj));
					}
				}

				for (uint64_t i = 0; i < sz_y; ++i) {
					const _Value& key = jy.as_object()->get_key_list(i);
					uint64_t idx = jx.as_object()->find(key);
					if (idx == Object::npos) {
						_Value obj = Object::Make(pool);

						if (obj.as_object() == nullptr) {
							//clean(result);
							return _Value(nullptr, false);
						}

						obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool), get_diff_keys().add_str.clone(pool));

						{
							_Value temp = Array::Make(pool);

							if (temp.as_array() == nullptr) {
								//clean(result);
								//delete obj;
								return _Value(nullptr, false);
							}
							for (uint64_t i = 0; i < route.size(); ++i) {
								temp.as_array()->add_element(pool, route[i].clone(pool));
							}
							obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), std::move(temp));
						}
						
						//obj->add_element(get_diff_keys().path_str.clone(pool), _Value(route));
						
						obj.as_object()->add_element(pool, get_diff_keys().key_str.clone(pool), _Value(jy.as_object()->get_key_list(i).clone(pool)));
						obj.as_object()->add_element(pool, get_diff_keys().value_str.clone(pool), _Value(jy.as_object()->get_value_list(i).clone(pool)));

						j->add_element(pool, std::move(obj));
					}
				}
			}
		}
		break;

		case _ValueType::BOOL:
		case _ValueType::NULL_:
		case _ValueType::FLOAT:
		case _ValueType::INT:
		case _ValueType::UINT:
		case _ValueType::STRING:
		case _ValueType::SHORT_STRING:
		{
			_Value obj = Object::Make(pool);
			
			if (obj.as_object() == nullptr) {
				//clean(result);
				return _Value(nullptr, false);
			}

			obj.as_object()->add_element(pool, get_diff_keys().op_str.clone(pool), get_diff_keys().replace_str.clone(pool));

			{
				_Value temp = Array::Make(pool);
				
				if (temp.as_array() == nullptr) {
					//clean(result);
					//delete obj;
					return _Value(nullptr, false);
				}
				for (uint64_t i = 0; i < route.size(); ++i) {
					temp.as_array()->add_element(pool, route[i].clone(pool));
				}
				obj.as_object()->add_element(pool, get_diff_keys().path_str.clone(pool), std::move(temp));
			}

			//obj->add_element(get_diff_keys().path_str.clone(pool), _Value(route));
			
			obj.as_object()->add_element(pool, get_diff_keys().value_str.clone(pool), _Value(y.clone(pool)));

			j->add_element(pool, std::move(obj));
			break;
		}
		}

		return result;
	}

	//
	_Value diff(Arena* pool, const _Value& x, const _Value& y) {
		my_vector<_Value> vec;
		return _diff(pool, x, y, vec);
	}

	//
	_Value& patch(Arena* pool, _Value& x, const _Value& diff) {
		static _Value unvalid_data(nullptr, false);

		const Array* j_diff = diff.as_array();

		if (!j_diff) {
			return unvalid_data;
		}

		_Value& result = x;

		uint64_t sz_diff = j_diff->get_data_size();

		for (uint64_t i = 0; i < sz_diff; ++i) {
			const Object* obj = (const Object*)j_diff->get_value_list(i).as_object();
			uint64_t op_idx = obj->find(get_diff_keys().op_str);
			uint64_t path_idx = obj->find(get_diff_keys().path_str);
			uint64_t value_idx = obj->find(get_diff_keys().value_str);
			uint64_t key_idx = obj->find(get_diff_keys().key_str);

			if (op_idx == Object::npos) {
			//	clean(result);
				return unvalid_data;
			}

			if (path_idx == Object::npos) {
			//	clean(result);
				return unvalid_data;
			}

			if (obj->get_value_list(op_idx).str_val() == "replace"sv) {
				if (value_idx == Object::npos) {
				//	clean(result);
					return unvalid_data;
				}

				my_vector<_Value> vec;
				const Array* arr = obj->get_value_list(path_idx).as_array();
				if (arr == nullptr) {
				//	clean(result);
					return unvalid_data;
				}
				for (uint64_t i = 0; i < arr->size(); ++i) {
					vec.push_back(pool, arr->get_value_list(i).clone(pool));
				}
				_Value& value = result.json_pointerB(vec);

				value = obj->get_value_list(value_idx).clone(pool); // clone -> std::move(~~)??
			}
			else if (obj->get_value_list(op_idx).str_val() == "remove"sv) {
				my_vector<_Value> vec;
				const Array* arr = obj->get_value_list(path_idx).as_array();
				if (arr == nullptr) {
					//clean(result);
					return unvalid_data;
				}
				for (uint64_t i = 0; i < arr->size(); ++i) {
					vec.push_back(pool, arr->get_value_list(i).clone(pool));
				}
				_Value& value = result.json_pointerB(vec);
				_Value& parent = value;

				// case : result.json_pointer returns root?
				if (!parent.is_valid()) {
					if (result.is_structured()) {
						//clean(result);
					}
					result.clear(false);
				}
				else if (parent.is_array()) {
					uint64_t last_idx_idx = obj->find(get_diff_keys().last_idx_str);
					if (last_idx_idx == Object::npos) {
						//clean(result);
						return unvalid_data;
					}

					uint64_t last_idx = obj->get_value_list(last_idx_idx).uint_val();

				//	claujson::clean(parent.as_array()->get_value_list(last_idx));
					parent.as_array()->erase(last_idx);
				}
				else {
					uint64_t last_key_idx = obj->find(get_diff_keys().last_key_str);
					if (last_key_idx == Object::npos) {
						//clean(result);
						return unvalid_data;
					}

					const _Value& last_key = obj->get_value_list(last_key_idx);
					uint64_t _idx = parent.as_object()->find(last_key);
					//claujson::clean(parent.as_object()->get_value_list(_idx));
					parent.as_object()->erase(_idx);
				}
			}
			else if (obj->get_value_list(op_idx).str_val() == "add"sv) {
				if (value_idx == Object::npos) {
					//clean(result);
					return unvalid_data;
				}

				my_vector<_Value> vec;
				const Array* arr = obj->get_value_list(path_idx).as_array();
				if (arr == nullptr) {
					//clean(result);
					return unvalid_data;
				}
				for (uint64_t i = 0; i < arr->size(); ++i) {
					vec.push_back(pool, arr->get_value_list(i).clone(pool));
				}

				_Value& _ = result.json_pointerB(vec);

				{
					StructuredPtr parent = _;

					// case : result.json_pointer returns root?
					if (!parent) {
						result = obj->get_value_list(value_idx).clone(pool);
					}
					else if (parent.is_array()) {
						parent.add_array_element(pool, obj->get_value_list(value_idx).clone(pool));
					}
					else if (parent.is_object()) {
						if (key_idx == Object::npos) {
							//clean(result);
							return unvalid_data;
						}
						parent.add_object_element(pool, obj->get_value_list(key_idx).clone(pool), obj->get_value_list(value_idx).clone(pool));
					}
				}
			}
		}

		return result;
	}

	void clean(_Value& x) {

		return;
/*
		if (x.is_structured()) {
			if (x.is_array() && !x.as_array()->has_pool()) {
				delete x.as_array();
			}
			else if (x.is_array()) {
				x.as_array()->~Array();
			}
			else if (x.is_object() && !x.as_object()->has_pool()) {
				delete x.as_object();
			}
			else if (x.is_object()) {
				x.as_object()->~Object();
			}
			else if (x.is_partial_json()) {
				delete x.as_partial_json();
			}

			x.set_none();
		}
		else if(x.is_str()) {
			x.clear(true);
			x.set_none(); 
		}
		*/
	}

	[[nodiscard]]
	std::unique_ptr<ThreadPool> pool_init(int thr_num) {
		if (thr_num <= 0) {
			thr_num = std::max((int)std::thread::hardware_concurrency() - 2, 1);

		}
		if (thr_num <= 0) {
			thr_num = 1;
		}

		return std::make_unique<ThreadPool>(thr_num);
	}

	/*
	bool is_valid_string_in_json(StringView x) {
		const char* str = x.data();
		uint64_t len = x.size();
		const uint64_t block_size = 1024;


		uint8_t buf_src[block_size + _simdjson::_SIMDJSON_PADDING];
		uint8_t buf_dest[block_size + _simdjson::_SIMDJSON_PADDING];


		if (len >= block_size) {
			uint8_t* buf_src = (uint8_t*)calloc(len + 1 + _simdjson::_SIMDJSON_PADDING, sizeof(uint8_t));
			uint8_t* buf_dest = (uint8_t*)calloc(len + 1 + _simdjson::_SIMDJSON_PADDING, sizeof(uint8_t));
			if (!buf_src || !buf_dest) {
				if (buf_src) { free(buf_src); }
				if (buf_dest) { free(buf_dest); }

				return false;
			}
			memset(buf_src, '"', len + 1 + _simdjson::_SIMDJSON_PADDING);
			memset(buf_dest, '"', len + 1 + _simdjson::_SIMDJSON_PADDING);

			memcpy(buf_src, str, len);
			buf_src[len] = '"';

			// chk... fallback..
			{
				bool valid = _simdjson::validate_utf8(reinterpret_cast<char*>(buf_src), len);

				if (!valid) {
					free(buf_src);
					free(buf_dest);

					log << warn << "not valid utf8" << "\n";
					log << warn << "Error in Convert for string, validate...";
					return false;
				}
			}
			auto* x = _simdjson::parse_string(buf_src, buf_dest, false);
			if (x == nullptr) {
				free(buf_src);
				free(buf_dest);

				log << warn << "Error in Convert for string";
				return false;
			}
			else {
				//
			}

			free(buf_src);
			free(buf_dest);
		}
		else {
			memset(buf_src, '"', block_size + _simdjson::_SIMDJSON_PADDING);
			memset(buf_dest, '"', block_size + _simdjson::_SIMDJSON_PADDING);

			memcpy(buf_src, str, len);
			buf_src[len] = '"';

			{
				bool valid = _simdjson::validate_utf8(reinterpret_cast<char*>(buf_src), len);

				if (!valid) {
					log << warn << "not valid utf8" << "\n";
					log << warn << "Error in Convert for string, validate...";
					return false;
				}
			}
			auto* x = _simdjson::parse_string(buf_src, buf_dest, false);
			if (x == nullptr) {
				log << warn << "Error in Convert for string";
				return false;
			}
			else {
				//
			}
		}

		return true;
	}

	std::pair<bool, std::string> convert_to_string_in_json(StringView x) {
		const char* str = x.data();
		uint64_t len = x.size();
		const uint64_t block_size = 1024;


		uint8_t buf_src[block_size + _simdjson::_SIMDJSON_PADDING];
		uint8_t buf_dest[block_size + _simdjson::_SIMDJSON_PADDING];

		uint64_t string_length = 0;

		if (len >= block_size) {
			uint8_t* buf_src = (uint8_t*)calloc(len + 1 + _simdjson::_SIMDJSON_PADDING, sizeof(uint8_t));
			uint8_t* buf_dest = (uint8_t*)calloc(len + 1 + _simdjson::_SIMDJSON_PADDING, sizeof(uint8_t));
			if (!buf_src || !buf_dest) {
				if (buf_src) { free(buf_src); }
				if (buf_dest) { free(buf_dest); }

				return { false, "" };
			}
			memset(buf_src, '"', len + 1 + _simdjson::_SIMDJSON_PADDING);
			memset(buf_dest, '"', len + 1 + _simdjson::_SIMDJSON_PADDING);

			memcpy(buf_src, str, len);
			buf_src[len] = '"';

			// chk... fallback..
			{
				bool valid = _simdjson::validate_utf8(reinterpret_cast<char*>(buf_src), len);

				if (!valid) {
					free(buf_src);
					free(buf_dest);

					log << warn << "not valid utf8" << "\n";
					log << warn << "Error in Convert for string, validate...";
					return { false, "" };
				}
			}
			auto* x = _simdjson::parse_string(buf_src, buf_dest, false);
			if (x == nullptr) {
				free(buf_src);
				free(buf_dest);

				log << warn << "Error in Convert for string";
				return { false, "" };
			}
			else {
				*x = '\0';
				string_length = uint32_t(x - buf_dest);
			}

			std::string result(reinterpret_cast<char*>(buf_dest), string_length);

			free(buf_src);
			free(buf_dest);

			return { true, result };
		}
		else {
			memset(buf_src, '"', block_size + _simdjson::_SIMDJSON_PADDING);
			memset(buf_dest, '"', block_size + _simdjson::_SIMDJSON_PADDING);

			memcpy(buf_src, str, len);
			buf_src[len] = '"';

			{
				bool valid = _simdjson::validate_utf8(reinterpret_cast<char*>(buf_src), len);

				if (!valid) {
					log << warn << "not valid utf8" << "\n";
					log << warn << "Error in Convert for string, validate...";
					return { false, "" };
				}
			}
			auto* x = _simdjson::parse_string(buf_src, buf_dest, false);
			if (x == nullptr) {
				log << warn << "Error in Convert for string";
				return { false, "" };
			}
			else {
				*x = '\0';
				string_length = uint32_t(x - buf_dest);
			}

			return { true, std::string(reinterpret_cast<char*>(buf_dest), string_length) };
		}

	}

	
	bool convert_number(StringView x, claujson::_Value& data) {
		return ConvertNumber(data, x.data(), x.size(), true);
	}

	bool convert_string(StringView x, claujson::_Value& data) {
		return ConvertString(nullptr, data, x.data(), x.size());
	}
	
#if __cpp_lib_char8_t
	bool is_valid_string_in_json(std::u8string_view x) {
		return is_valid_string_in_json(StringView((const char*)x.data(), x.size()));
	}

	std::pair<bool, std::string> convert_to_string_in_json(std::u8string_view x) {
		return convert_to_string_in_json(StringView(reinterpret_cast<const char*>(x.data()), x.size()));
	}
#endif

*/
}

