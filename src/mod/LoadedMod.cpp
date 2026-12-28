#include "LoadedMod.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX  // інакше windows.h зіпсує std::min і std::max
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <spdlog/spdlog.h>

#include <algorithm>
#include <format>
#include <stdexcept>
#include <utility>

namespace gc::mod {
    namespace {
#ifdef _WIN32
        constexpr auto EXTENSION = ".dll";

        std::shared_ptr<void> openLibrary(const std::filesystem::path& file) {
            const auto library = LoadLibraryW(file.c_str());
            if (!library) {
                throw std::runtime_error(std::format("Windows не відкрила файл, помилка {}", GetLastError()));
            }
            return {library, [](void* handle) { FreeLibrary(static_cast<HMODULE>(handle)); }};
        }

        void* findSymbol(void* library, const char* name) {
            return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(library), name));
        }
#else
        constexpr auto EXTENSION = ".so";

        std::shared_ptr<void> openLibrary(const std::filesystem::path& file) {
            void* library = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
            if (!library) {
                throw std::runtime_error(dlerror());
            }
            return {library, [](void* handle) { dlclose(handle); }};
        }

        void* findSymbol(void* library, const char* name) {
            return dlsym(library, name);
        }
#endif

        // функція мода за назвою; Function: її тип, наприклад int()
        template <class Function>
        Function* require(const std::shared_ptr<void>& library, const char* name) {
            void* symbol = findSymbol(library.get(), name);
            if (!symbol) {
                throw std::runtime_error(std::format("немає {}, у кінці мода потрібен GOODROCK_MOD(...)", name));
            }
            return reinterpret_cast<Function*>(symbol);
        }

        LoadedMod loadMod(const std::filesystem::path& file) {
            auto library = openLibrary(file);
            const int version = require<int()>(library, "goodrockApiVersion")();
            if (version != goodrock::API_VERSION) {
                throw std::runtime_error(std::format("зібраний під API {}, а в сервера API {}: збери мод заново",
                                                     version, goodrock::API_VERSION));
            }
            const auto create = require<goodrock::Mod*()>(library, "goodrockCreate");
            const auto destroy = require<void(goodrock::Mod*)>(library, "goodrockDestroy");
            return {.name = file.stem().string(), .library = std::move(library), .mod = {create(), destroy}};
        }
    }  // namespace

    std::vector<LoadedMod> loadMods(const std::filesystem::path& folder) {
        std::vector<LoadedMod> mods;
        if (!std::filesystem::is_directory(folder)) {
            return mods;
        }
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator{folder}) {
            if (entry.path().extension() == EXTENSION) {
                files.push_back(std::filesystem::absolute(entry.path()));
            }
        }
        std::ranges::sort(files);  // щоб моди завжди йшли в одному порядку
        for (const auto& file : files) {
            try {
                mods.push_back(loadMod(file));
            } catch (const std::exception& e) {
                spdlog::error("мод {} не завантажено: {}", file.filename().string(), e.what());
            }
        }
        return mods;
    }
}  // namespace gc::mod
