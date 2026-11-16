#ifndef KIT2D_SCENE_STAGE_HPP
#define KIT2D_SCENE_STAGE_HPP

#include "../core/AssetManager.hpp"
#include "../core/Input.hpp"
#include "../sprite/SpriteBatch.hpp"
#include "Viewport.hpp"

namespace kit2d {

    class Application;

    class Stage {
    public:
        Stage();
        explicit Stage(Viewport viewport);
        Stage(Application& application);
        Stage(Application& application, Viewport viewport);
        virtual ~Stage();
        void setApplication(Application& application);
        Application& getApplication();
        const Application& getApplication() const;
        Input& getInput();
        const Input& getInput() const;
        void setViewport(Viewport viewport);
        Viewport& getViewport();
        const Viewport& getViewport() const;
        virtual void prepare();
        virtual void update(float deltaTime);
        virtual void render(SpriteBatch& spriteBatch);

    protected:
        Application* application;
        AssetManager assetManager;

    private:
        friend class Application;

        void updateViewport();
        Viewport viewport;
    };

}

#endif
