#pragma once

#include "object.h"
#include <vector>

namespace lumen {

class VM; // Forward declaration

class GC {
public:
    explicit GC(VM* vm);

    void track(Obj* object);
    void free_objects();
    
    void collect_garbage();
    void mark_object(Obj* object);
    void mark_value(Value value);

private:
    VM* vm;
    Obj* objects; // Linked list of all objects
    std::vector<Obj*> gray_stack;
    size_t bytes_allocated;
    size_t next_gc;

    void mark_roots();
    void trace_references();
    void sweep();
    void blacken_object(Obj* object);
};

} // namespace lumen
