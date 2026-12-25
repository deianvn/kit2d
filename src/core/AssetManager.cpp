#include "kit2d/core/AssetManager.hpp"
#if KIT2D_ASYNC_ASSETS
#include <chrono>
#include <future>
#endif
#if KIT2D_HAS_THREADS
#include <mutex>
#include <thread>
#endif
#include <queue>
#include <stdexcept>

namespace kit2d {
    namespace {
        const char* checkedId(const char* id) {
            if (!id || !*id)
                throw std::invalid_argument { "An asset ID or path is required" };
            return id;
        }

        template<typename Map>
        const typename Map::mapped_type& lookup(const Map& map, const char* id) {
            const auto found = map.find(checkedId(id));
            if (found == map.end())
                throw std::out_of_range { std::string("Unknown asset: ") + id };
            return found->second;
        }
    }

    struct AssetManager::Impl {
        enum class Type { Texture, Sound, Atlas };
        struct Job { Type type; std::string path; };
#if KIT2D_HAS_THREADS
        const std::thread::id owner = std::this_thread::get_id();
        std::mutex queueMutex;
        auto lockQueue() { return std::unique_lock<std::mutex>(queueMutex); }
#else
        // Single-threaded external toolchains have no producer contention.
        struct QueueGuard {};
        QueueGuard lockQueue() const { return {}; }
#endif
        std::queue<Job> jobs;
        TextureMap textures;
        AtlasMap atlases;
        std::map<std::string, Sound> sounds;
        bool pumping = false;
        bool asynchronous = false;
#if KIT2D_ASYNC_ASSETS
        std::future<Sound> decoding;
#endif

        void checkOwner() const {
#if KIT2D_HAS_THREADS
            if (owner != std::this_thread::get_id())
                throw std::logic_error { "Process and access assets on the manager's owner thread" };
#endif
        }

        void enqueue(Type type, const char* path) {
            [[maybe_unused]] auto lock = lockQueue();
            jobs.push({ type, checkedId(path) });
        }

        bool empty() {
            [[maybe_unused]] auto lock = lockQueue();
            return jobs.empty();
        }

        // All publications happen on the owner thread. A job stays queued until publication succeeds.
        bool step([[maybe_unused]] bool wait) {
            Job job;
            {
                [[maybe_unused]] auto lock = lockQueue();
                if (jobs.empty())
                    return false;
                job = jobs.front();
            }
            switch (job.type) {
            case Type::Texture:
                if (!textures.count(job.path)) {
                    Texture texture;
                    texture.loadFromFile(job.path.c_str());
                    textures.emplace(job.path, std::move(texture));
                }
                break;
            case Type::Atlas:
                atlases.try_emplace(job.path, job.path.c_str());
                break;
            case Type::Sound:
                if (!sounds.count(job.path)) {
#if KIT2D_ASYNC_ASSETS
                    if (!wait && !decoding.valid())
                        decoding = std::async(std::launch::async, [path = job.path] { return Sound { path.c_str() }; });
                    if (decoding.valid()) {
                        if (!wait && decoding.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
                            return false;
                        sounds.emplace(job.path, decoding.get());
                        break;
                    }
#endif
                    sounds.try_emplace(job.path, job.path.c_str());
                }
                break;
            }
            [[maybe_unused]] auto lock = lockQueue();
            jobs.pop();
            return true;
        }

        void pump(bool drain) {
            checkOwner();
            if (pumping)
                throw std::logic_error { "Asset processing is already active" };
            pumping = true;
            try {
                if (drain) {
                    while (step(true)) {}
                } else {
                    step(false);
                }
            } catch (const std::exception& error) {
                pumping = asynchronous = false;
                [[maybe_unused]] auto lock = lockQueue();
                throw std::runtime_error { "Cannot load " + jobs.front().path + ": " + error.what() };
            } catch (...) {
                pumping = asynchronous = false;
                throw;
            }
            pumping = false;
            if (empty())
                asynchronous = false;
        }
    };

    AssetManager::AssetManager() : impl(std::make_unique<Impl>()) {}
    AssetManager::~AssetManager() = default;

    void AssetManager::loadTexture(const char* path) { impl->enqueue(Impl::Type::Texture, path); }
    void AssetManager::loadSound(const char* path) { impl->enqueue(Impl::Type::Sound, path); }
    void AssetManager::loadAtlas(const char* path) { impl->enqueue(Impl::Type::Atlas, path); }

    void AssetManager::addTexture(const char* id, Texture&& texture) {
        impl->checkOwner();
        if (!texture.getResource())
            throw std::invalid_argument { "Cannot register an empty texture" };
        impl->textures.try_emplace(checkedId(id), std::move(texture));
    }

    TextureView AssetManager::getTexture(const char* id) {
        impl->checkOwner();
        return TextureView { lookup(impl->textures, id) };
    }

    const Sound& AssetManager::getSound(const char* id) const {
        impl->checkOwner();
        return lookup(impl->sounds, id);
    }

    void AssetManager::addAtlas(const char* id, Atlas atlas) {
        impl->checkOwner();
        impl->atlases.try_emplace(checkedId(id), std::move(atlas));
    }

    const Atlas& AssetManager::getAtlas(const char* id) const {
        impl->checkOwner();
        return lookup(impl->atlases, id);
    }

    void AssetManager::process() { impl->pump(true); }

    void AssetManager::processAsync() {
        impl->checkOwner();
#if KIT2D_ASYNC_ASSETS
        if (!impl->asynchronous) {
            impl->asynchronous = true;
            impl->pump(false);
        }
#else
        process();
#endif
    }

    bool AssetManager::ready() {
        impl->checkOwner();
        if (impl->pumping)
            return false;
        if (impl->asynchronous)
            impl->pump(false);
        return impl->empty();
    }
}
