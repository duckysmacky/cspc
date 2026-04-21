#include "shared_ptr.h"

#include <stdio.h>
#include <string.h>

shared_ptr make_shared(void* value, size_t value_size)
{
	size_t count_size = sizeof(int);
	size_t padding = (count_size - (value_size % count_size)) % count_size;
	size_t total_size = value_size + padding + count_size;

	void* mem = malloc(total_size);

	if (mem == NULL)
	{
		fprintf(stderr, "Memory allocation for shared_ptr failed\n");

		shared_ptr sptr = {
			.ptr = NULL,
			._ref_count = NULL,
			.size = 0,
			._is_combined = false
		};

		return sptr;
	}

	memcpy(mem, value, value_size);
	
	int* ref_count = (int*)((char*)(mem) + value_size + padding);
	*ref_count = 1;

	shared_ptr sptr = {
		.ptr = mem,
		._ref_count = ref_count,
		.size = value_size,
		._is_combined = true
	};

	return sptr;
}

shared_ptr into_shared(void* ptr, size_t value_size)
{
	int* ref_count = malloc(sizeof(int));
	
	if (ref_count == NULL)
	{
		fprintf(stderr, "Memory allocation for ref_count failed\n");

		shared_ptr sptr = {
			.ptr = NULL,
			._ref_count = NULL,
			.size = 0,
			._is_combined = false
		};

		return sptr;
	}

	*ref_count = 1;

	shared_ptr sptr = {
		.ptr = ptr,
		._ref_count = ref_count,
		.size = value_size,
		._is_combined = false
	};

	return sptr;
}

shared_ptr sptr_copy(shared_ptr* self)
{
	*(self->_ref_count) += 1;
	return *self;
}

shared_ptr sptr_move(shared_ptr* self)
{
	shared_ptr temp = *self;
	self->ptr = NULL;
	self->_ref_count = NULL;
	return temp;
}

bool sptr_is_valid(shared_ptr* self)
{
	return self->ptr != NULL
		&& self->_ref_count != NULL
		&& *(self->_ref_count) > 0
		&& self->size != 0;
}

void sptr_delete(shared_ptr* self)
{
	if (self->_ref_count == NULL) return;

	*(self->_ref_count) -= 1;

	if (*(self->_ref_count) <= 0)
	{
		if (self->_is_combined)
		{
			free(self->ptr);
		}
		else
		{
			free(self->ptr);
			free(self->_ref_count);
		}
	}

	self->ptr = NULL;
	self->_ref_count = NULL;
}
