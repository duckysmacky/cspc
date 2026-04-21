#ifndef SHARED_PTR_H
#define SHARED_PTR_H

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Reference-counted smart pointer for heap-allocated objects
 *
 * A `shared_ptr` instance stores a pointer to the managed object, a pointer to
 * the shared reference counter, and metadata describing the allocation layout.
 * Copies of the same `shared_ptr` share ownership through the same
 * `ref_count`.
 * 
 * It is  required for `sp_delete()` to be called at the end of the scope for
 * each `shared_ptr` variable that was initialized there.
 * 
 * An instance of `shared_ptr` should strictly be passed into other functions 
 * via `sp_copy()` when trying to copy by value, or with `sp_move()` when trying
 * to move ownership or returning by value from a function.
 * 
 * This type can be prepended with `_auto_sp_delete_` attribute macro in order
 * to enable automatic deletion (release) at the end of the scope. Or a variable
 * can instead be initialized with `auto_shared_ptr` type macro to enable this
 * behavior
 */
typedef struct shared_ptr {
	/** 
	 * @brief Pointer to the managed object 
	 * 
	 * @warning The pointer itself (not the data) should never be modified from 
	 * the outside. In case of modification there is a risk of memory leak, since
	 * deallocation will fail
	 * 
	 * @note Since the managed object is stored as a generic `void*`, in order 
	 * to work with the underlaying data the object user must manually cast it 
	 * to the needed type upon access
	*/
	void* ptr;
	/** 
	 * @brief Shared reference counter for all owners of the same object
	 * 
	 * @warning This field is not supposed to be manually modified nor accessed 
	 * from the outside. Internal use only
	*/
	int* _ref_count;
	/** 
	 * @brief Size in bytes of the managed object 
	*/
	const size_t size;
	/**
	 * @brief Allocation layout flag.
	 *
	 * `true` when the object and reference counter were created inside one
	 * combined allocation by `make_shared()`. `false` when they were allocated
	 * separately, such as with `into_shared()`.
	 */
	const bool _is_combined;
} shared_ptr;

/**
 * @brief Allocate and own a new value
 *
 * Copies `value_size` bytes from `value` into heap storage and initializes a
 * reference count of `1`. This is the preffered way to initialize `shared_ptr`
 * 
 * @note The returned `shared_ptr` instance can be checked for successful 
 * initialization with `sp_is_valid()`. If the allocation failed, the 
 * returned instance will be invalid and should not be used
 *
 * @param value Pointer to the source value to copy
 * @param value_size Size of the value in bytes
 * @return A new shared pointer owning the copied value
 */
shared_ptr make_shared(void* value, size_t value_size);

/**
 * @brief Take shared ownership of an existing heap allocation
 *
 * Wraps a pointer that has already been allocated on the heap and creates a
 * separate reference counter initialized to `1`.
 * 
 * @warning This will take control of the passed allocated memory
 * 
 * @note The returned `shared_ptr` instance can be checked for successful 
 * initialization with `sp_is_valid()`. If the allocation failed, the 
 * returned instance will be invalid and should not be used
 *
 * @param ptr Pointer to an existing heap allocation
 * @param value_size Size of the managed object in bytes
 * @return A new shared pointer owning the provided allocation
 */
shared_ptr into_shared(void* ptr, size_t value_size);

/**
 * @brief Create another owner of the same managed object
 *
 * Increments the shared reference count and returns a shallow copy of the
 * smart pointer
 * 
 * @attention This is a REQUIRED FUNCTION TO CALL when passing `shared_ptr` by 
 * value, as the reference count must be updated to reflect the new owner
 *
 * @param self Pointer to self
 * @return A new shared pointer instance sharing the same ownership
 */
shared_ptr sptr_copy(shared_ptr* self);

/**
 * @brief Transfer the smart pointer handle without changing ownership count
 *
 * Moves the handle out of `self`, leaving `self` empty. The managed object and
 * reference count are not modified.
 * 
 * @attention This is a REQUIRED FUNCTION TO CALL when returning a `shared_ptr`  by
 * value from function or to transfer ownership without copying, as the reference
 * count must not be modified in these cases
 *
 * @param self Pointer to self
 * @return The moved shared pointer
 */
shared_ptr sptr_move(shared_ptr* self);

/**
 * @brief Check whether a shared pointer is considered valid
 *
 * @param self Pointer to self
 * @return Whether the shared pointer is considered valid
 */
bool sptr_is_valid(shared_ptr* self);

/**
 * @brief Release one owner of the managed object
 *
 * Decrements the shared reference count. When the count reaches zero, the
 * managed object and any associated control storage are freed according to the
 * allocation mode of the shared pointer.
 * 
 * @attention This is a REQUIRED FUNCTION TO CALL at the end of the scope where the
 * given `shared_ptr` instance was created.
 *
 * @param self Pointer to self
 */
void sptr_delete(shared_ptr* self);

#if defined(__GNUC__) || defined(__clang__)
	/** Cleanup attribute used to call `sp_delete()` automatically. */
	#define _auto_sptr_delete_ __attribute__((cleanup(sptr_delete)))

	/**
	 * @brief An automatically cleaned-up shared pointer (`shared_ptr`) type
	 *
	 * Variables declared with `auto_shared_ptr` type are passed to `sp_delete()` 
	 * when they leave scope on GCC- and Clang-compatible compilers.
	 */
	#define auto_shared_ptr _auto_sptr_delete_ shared_ptr
#else
	#define _auto_sptr_delete_
	#define auto_shared_ptr shared_ptr
#endif

/**
 * @brief Macro for easier type-specific shared pointer type name generation
 * 
 * Create a new type name by appending `_sptr` suffix to the given type name. 
 * For example, `T_SPTR(int)` will expand to `int_sptr`
 */
#define T_SPTR(TYPE) TYPE##_sptr

/**
 * @brief Macro for declaring type-specific shared pointer type
 * 
 * This macro generates a new struct type with the same layout as `shared_ptr`, but
 * with the `ptr` field typed as a pointer to the specified type. The scruct name
 * will follow `<TYPE>_sptr` convention. 
 * 
 * For example, `decl_shared_ptr_t(int)` will generate a struct `int_sptr`
 * with `int* ptr` field.
 * 
 * @param TYPE The type to create a shared pointer for
 */
#define decl_shared_ptr_t(TYPE)                               \
	typedef struct T_SPTR(TYPE) {                             \
		TYPE* ptr;                                            \
		int* _ref_count;                                      \
		const size_t size;                                    \
		const bool _is_combined;                              \
	} T_SPTR(TYPE);                                           \

/**
 * @brief Macros for declaring type-specific shared pointer functions
 * 
 * This macro generates a set of function declarations for a type-specific shared 
 * pointer. The generated functions will have type-specific signatures, but their
 * definitions will internally call the generic `shared_ptr` functions with appropriate
 * casting.
 * 
 * It is recommended to be placed in a `.h` header file, while the corresponding
 * `def_shared_ptr_f` macro should be placed in a `.c` source file to provide the
 * function definitions.
 * 
 * `decl_shared_ptr_t(TYPE)` must have been used before to declare the
 * type-specific shared pointer struct for the same type
 * 
 * @param TYPE The type to create a `shared_ptr` function declarations for
 */
#define decl_shared_ptr_f(TYPE)                               \
	T_SPTR(TYPE) make_shared_##TYPE(TYPE value);              \
	T_SPTR(TYPE) into_shared_##TYPE(TYPE* value);             \
	T_SPTR(TYPE) TYPE##_sptr_from_sptr(shared_ptr sptr);      \
	T_SPTR(TYPE) TYPE##_sptr_copy(T_SPTR(TYPE)* self);        \
	T_SPTR(TYPE) TYPE##_sptr_move(T_SPTR(TYPE)* self);        \
	bool         TYPE##_sptr_is_valid(T_SPTR(TYPE)* self);    \
	void         TYPE##_sptr_delete(T_SPTR(TYPE)* self);

/**
 * @brief Macro for defining type-specific shared pointer functions
 * 
 * This macro generates a set of type-specific wrapper functions around the generic
 * `shared_ptr` functions. The generated functions will have type-specific signatures
 * and will internally call the generic functions with appropriate casting.
 * 
 * This macro should be used together with `decl_shared_ptr_t` and `decl_shared_ptr_f` 
 * to create a complete type-specific shared pointer implementation for a given type. 
 * It is recommended to be placed in a `.c` source file, while the corresponding 
 * `decl_shared_ptr_t` and `decl_shared_ptr_f` macros should be placed in a `.h`
 * header file
 * 
 * `decl_shared_ptr_t(TYPE)` must have been used before to declare the type-specific 
 * shared pointer struct for the same type. `decl_shared_ptr_f(TYPE)`  prefferably
 * must have been used before to declare the type-specific shared pointer functions.
 * 
 * @param TYPE The type to create a `shared_ptr` function definitions for
 */
#define def_shared_ptr_f(TYPE)                                            \
	inline T_SPTR(TYPE) TYPE##_sptr_from_sptr(shared_ptr sptr)            \
	{                                                                     \
		T_SPTR(TYPE) typed;                                               \
		memcpy(&typed, &sptr, sizeof(typed));                             \
		return typed;                                                     \
	}                                                                     \
                                                                          \
	inline T_SPTR(TYPE) make_shared_##TYPE(TYPE value)                    \
	{                                                                     \
		return TYPE##_sptr_from_sptr(make_shared(&value, sizeof(TYPE)));  \
	}                                                                     \
                                                                          \
	inline T_SPTR(TYPE) into_shared_##TYPE(TYPE* value)                   \
	{                                                                     \
		return TYPE##_sptr_from_sptr(into_shared(value, sizeof(TYPE)));   \
	}                                                                     \
                                                                          \
	inline T_SPTR(TYPE) TYPE##_sptr_copy(T_SPTR(TYPE)* self)              \
	{                                                                     \
		return TYPE##_sptr_from_sptr(sptr_copy((shared_ptr*) self));      \
	}                                                                     \
                                                                          \
	inline T_SPTR(TYPE) TYPE##_sptr_move(T_SPTR(TYPE)* self)              \
	{                                                                     \
		return TYPE##_sptr_from_sptr(sptr_move((shared_ptr*) self));      \
	}                                                                     \
                                                                          \
	inline bool TYPE##_sptr_is_valid(T_SPTR(TYPE)* self)                  \
	{                                                                     \
		return sptr_is_valid((shared_ptr*) self);                         \
	}                                                                     \
                                                                          \
	inline void TYPE##_sptr_delete(T_SPTR(TYPE)* self)                    \
	{                                                                     \
		sptr_delete((shared_ptr*) self);                                  \
	}

/**
 * @brief Macro for declaring a complete type-specific shared pointer implementation
 * 
 * This macro generates a complete type-specific shared pointer implementation for
 * a given type, including the struct definition and all associated functions. 
 * 
 * This macro generates a new struct type with the same layout as `shared_ptr`, but
 * with the `ptr` field typed as a pointer to the specified type. The scruct name
 * will follow `<TYPE>_sptr` convention. 
 * 
 * It also generates a set of type-specific wrapper functions around the generic
 * `shared_ptr` functions. The generated functions will have type-specific signatures
 * and will internally call the generic functions with appropriate casting.
 * 
 * @param TYPE The type to create a `shared_ptr` implementation for
 */
#define decl_shared_ptr(TYPE) \
	decl_shared_ptr_t(TYPE)   \
	decl_shared_ptr_f(TYPE)   \
	def_shared_ptr_f(TYPE)

#endif // SHARED_PTR_H