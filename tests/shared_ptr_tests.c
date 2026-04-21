#include <stdio.h>
#include <stdlib.h>

#include "shared_ptr.h"

static int* create_heap_data(int value)
{
    int* data = malloc(sizeof(int));

    if (data == NULL)
    {
        fprintf(stderr, "Failed to allocate heap data\n");
        exit(EXIT_FAILURE);
    }

    *data = value;
    return data;
}

static void print_shared_ptr(const char* label, shared_ptr* sp)
{
    int ref_count = -1;

    if (sp->_ref_count != NULL)
    {
        ref_count = *(sp->_ref_count);
    }

    printf(
        "%-20s ptr=%p value=%d size=%zu ref_count=%d valid=%s\n",
        label,
        sp->ptr,
        sp->ptr != NULL ? *(int*)sp->ptr : -1,
        sp->size,
        ref_count,
        sptr_is_valid(sp) ? "true" : "false"
    );
}

static void delete_and_log(const char* label, shared_ptr* sp)
{
    int ref_count_before_delete = -1;

    if (sp->_ref_count != NULL)
    {
        ref_count_before_delete = *(sp->_ref_count);
    }

    sptr_delete(sp);

    if (ref_count_before_delete == 1)
    {
        printf(
            "%-20s ptr=%p size=%zu ref_count=<final owner deleted> valid=%s\n",
            label,
            sp->ptr,
            sp->size,
            sptr_is_valid(sp) ? "true" : "false"
        );
        return;
    }

    print_shared_ptr(label, sp);
}

static shared_ptr make_copy_in_function(shared_ptr* input)
{
    printf("\n[make_copy_in_function]\n");
    print_shared_ptr("input before copy", input);

    shared_ptr local_copy = sptr_copy(input);

    print_shared_ptr("input after copy", input);
    print_shared_ptr("local copy", &local_copy);
    return local_copy;
}

static shared_ptr forward_copy_chain(shared_ptr* input)
{
    printf("\n[forward_copy_chain]\n");

    shared_ptr stage_one = make_copy_in_function(input);
    shared_ptr stage_two = sptr_copy(&stage_one);

    print_shared_ptr("stage one", &stage_one);
    print_shared_ptr("stage two", &stage_two);

    delete_and_log("stage one deleted", &stage_one);
    print_shared_ptr("stage two alive", &stage_two);

    return stage_two;
}

static shared_ptr move_in_function(shared_ptr* input)
{
    printf("\n[move_in_function]\n");
    print_shared_ptr("input before move", input);

    shared_ptr moved = sptr_move(input);

    print_shared_ptr("input after move", input);
    print_shared_ptr("moved result", &moved);
    return moved;
}

static void separator(const char* title)
{
    printf("\n==== %s ====\n", title);
}

int main(void)
{
    int stack_value = 1616161631;

    separator("Create Shared Pointers");
    shared_ptr stack_sp = make_shared(&stack_value, sizeof(stack_value));
    shared_ptr heap_sp = into_shared(create_heap_data(151523), sizeof(int));

    print_shared_ptr("stack_sp", &stack_sp);
    print_shared_ptr("heap_sp", &heap_sp);

    separator("Simple Copy");
    shared_ptr stack_copy = sptr_copy(&stack_sp);
    print_shared_ptr("stack_sp", &stack_sp);
    print_shared_ptr("stack_copy", &stack_copy);

    separator("Copy Through Functions");
    shared_ptr chained_copy = forward_copy_chain(&heap_sp);
    print_shared_ptr("heap_sp", &heap_sp);
    print_shared_ptr("chained_copy", &chained_copy);

    separator("Move Ownership");
    shared_ptr moved_stack = move_in_function(&stack_copy);
    print_shared_ptr("stack_copy", &stack_copy);
    print_shared_ptr("moved_stack", &moved_stack);

    separator("Cleanup Sequence");
    printf("Deleting live copies in reverse-ish order to observe ref-count drops.\n");

    delete_and_log("stack_sp deleted", &stack_sp);
    print_shared_ptr("moved_stack alive", &moved_stack);

    delete_and_log("moved_stack deleted", &moved_stack);

    delete_and_log("heap_sp deleted", &heap_sp);
    print_shared_ptr("chained_copy alive", &chained_copy);

    delete_and_log("chained_copy deleted", &chained_copy);

    return 0;
}
