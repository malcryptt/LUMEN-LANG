#include "gc.h"
#include "vm.h" // We will need vm.h for roots, for now stubbing
#include <iostream>

namespace lumen {

GC::GC(VM* vm) : vm(vm), objects(nullptr), bytes_allocated(0), next_gc(1024 * 1024) {}

void GC::track(Obj* object) {
    object->next = objects;
    objects = object;
    // In a real implementation we'd track allocation sizes
}

void GC::mark_object(Obj* object) {
    if (object == nullptr) return;
    if (object->is_marked) return;
    object->is_marked = true;
    gray_stack.push_back(object);
}

void GC::mark_value(Value value) {
    if (value.is_obj()) {
        mark_object(value.as_obj());
    }
}

void GC::mark_roots() {
    // We will call this from VM collect_garbage
    // Mark core structures
}

void GC::trace_references() {
    while (!gray_stack.empty()) {
        Obj* object = gray_stack.back();
        gray_stack.pop_back();
        blacken_object(object);
    }
}

void GC::blacken_object(Obj* object) {
    // Depending on object type, mark its children
    switch (object->type) {
        case ObjType::CLOSURE: {
            // auto* closure = static_cast<ObjClosure*>(object);
            // mark_object(closure->function);
            break;
        }
        case ObjType::FUNCTION: {
            // auto* function = static_cast<ObjFunction*>(object);
            // mark_object(function->name);
            break;
        }
        // ... mark elements of lists, maps, instances, etc.
        default: break;
    }
}

void GC::sweep() {
    Obj* previous = nullptr;
    Obj* object = objects;
    while (object != nullptr) {
        if (object->is_marked) {
            object->is_marked = false;
            previous = object;
            object = object->next;
        } else {
            Obj* unreached = object;
            object = object->next;
            if (previous != nullptr) {
                previous->next = object;
            } else {
                objects = object;
            }
            delete unreached;
        }
    }
}

void GC::collect_garbage() {
    mark_roots();
    trace_references();
    sweep();
    next_gc = bytes_allocated * 2;
}

void GC::free_objects() {
    Obj* object = objects;
    while (object != nullptr) {
        Obj* next = object->next;
        delete object;
        object = next;
    }
}

} // namespace lumen
