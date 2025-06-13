#include "engine/scene/scene.h"

#include <stdexcept>

namespace engine {

ObjectId Scene::add(RenderObject object) {
    const ObjectId id = static_cast<ObjectId>(objects_.size() + 1);
    objects_.emplace_back(id, std::move(object));
    return id;
}

RenderObject &Scene::object(ObjectId id) {
    // IDs are consecutive from 1, so the ID is the index plus one.
    if (id == 0 || id > objects_.size())
        throw std::out_of_range("unknown object id " + std::to_string(id));
    return objects_[id - 1].second;
}

} // namespace engine
