#include "managers/Manager.h"

#include "models/Student.h"
#include "models/Teacher.h"
#include "models/Subject.h"
#include "models/CourseSection.h"
#include "models/Enrollment.h"
#include "models/Account.h"
#include "models/Faculty.h"

// Destructor
template <typename T> Manager<T>::~Manager() {
    for (auto& pair : this->List) {
        delete pair.second;
    }

    this->List.clear();
}

// Add
template <typename T> bool Manager<T>::Add(T* item) {
    if (item == nullptr) {
        return false;
    }

    string id = item->GetID();

    if (this->List.find(id) != this->List.end()) {
        return false;
    }

    this->List[id] = item;
    return true;
}

// Remove
template <typename T> bool Manager<T>::Remove(T* item) {
    if (item == nullptr) {
        return false;
    }

    auto it = this->List.find(item->GetID());

    if (it == this->List.end() || it->second != item) {
        return false;
    }

    delete it->second;
    this->List.erase(it);

    return true;
}

// Update
template <typename T> bool Manager<T>::Update(const T& item) {
    T* oldItem = this->FindByID(item.GetID());

    if (oldItem == nullptr) {
        return false;
    }

    *oldItem = item;
    return true;
}

// FindByID
template <typename T> T* Manager<T>::FindByID(const string& id) const {
    auto it = this->List.find(id);

    if (it == this->List.end()) {
        return nullptr;
    }

    return it->second;
}

// Tach khoi map, giu doi tuong de co the them lai neu ghi file loi.
template <typename T> T* Manager<T>::Detach(const string& id) {
    auto it = List.find(id);
    if (it == List.end()) return nullptr;
    T* item = it->second;
    List.erase(it);
    return item;
}

// Explicit template instantiation
template class Manager<Student>;
template class Manager<Teacher>;
template class Manager<Subject>;
template class Manager<CourseSection>;
template class Manager<Enrollment>;
template class Manager<Account>;
template class Manager<Faculty>;
