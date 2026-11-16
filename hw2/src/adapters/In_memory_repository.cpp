#include "adapters/In_memory_repository.h"

#include <utility>

Gradebook InMemoryGradebookRepository::load() const { return gradebook_; }

void InMemoryGradebookRepository::save(const Gradebook &gradebook) {
    Gradebook replacement = gradebook;
    gradebook_ = std::move(replacement);
}
