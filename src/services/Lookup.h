#pragma once
// Shared existence checks used by several services.
#include <string>

#include "repositories/Repositories.h"

namespace ehc {

template <class T>
Status requireExists(const Repository<T>& repo, int id, const std::string& label) {
    auto r = repo.findById(id);
    if (!r) return Status::failure(r.error());
    if (!r.value()) return Status::failure(label + " does not exist.");
    return Status::success();
}

template <class T>
Status requireNotExists(const Repository<T>& repo, int id, const std::string& label) {
    auto r = repo.findById(id);
    if (!r) return Status::failure(r.error());
    if (r.value()) return Status::failure(label + " ID already exists.");
    return Status::success();
}

}  // namespace ehc
