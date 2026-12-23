#include "managers/FileBatch.h"
#include <filesystem>
#include <stdexcept>
using namespace std;
namespace fs = std::filesystem;

string FileBatch::Stage(const string& path) {
    if (!fs::is_regular_file(path) || fs::exists(path + ".bak") || fs::exists(path + ".tmp")) {
        throw runtime_error("Check data file and pending backup: " + path);
    }
    paths.push_back(path);
    return path + ".tmp";
}

void FileBatch::Commit() {
    int backedUp = 0;
    try {
        for (const string& path : paths) {
            fs::rename(path, path + ".bak");
            ++backedUp;
            fs::rename(path + ".tmp", path);
        }
    } catch (...) {
        // Neu mot file loi, khoi phuc ca cac file da thay thanh cong.
        bool restored = true;
        for (int i = backedUp - 1; i >= 0; --i) {
            error_code error;
            fs::rename(paths[i] + ".bak", paths[i], error);
            if (error) restored = false;
        }
        if (!restored) throw runtime_error("Restore failed. Check .bak files before continuing.");
        throw;
    }
    for (const string& path : paths) {
        error_code error;
        fs::remove(path + ".bak", error);
    }
}

FileBatch::~FileBatch() {
    for (const string& path : paths) {
        error_code error;
        fs::remove(path + ".tmp", error);
    }
}
