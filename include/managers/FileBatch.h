#pragma once
#include <string>
#include <vector>

// Chuan bi tat ca file tam truoc khi thay doi du lieu goc.
class FileBatch {
    std::vector<std::string> paths;

public:
    std::string Stage(const std::string& path);
    void Commit();
    ~FileBatch();
};

template <typename M> void SaveChanges(const M& manager) {
    FileBatch batch;
    manager.SaveToFile(batch);
    batch.Commit();
}

template <typename M, typename N> void SaveChanges(const M& first, const N& second) {
    FileBatch batch;
    first.SaveToFile(batch);
    second.SaveToFile(batch);
    batch.Commit();
}
