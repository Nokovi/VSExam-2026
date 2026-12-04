#ifndef ENGINE_H
#define ENGINE_H

#include "Renderer.h"
#include "Input.h"
#include <vector>

class Terrain;

// Holds the meshes and textures for the scene
// Also holds the main Game Loop
class Engine
{
Input* mInput;
public:

    // Getting the instance of this class. This class is a singleton!
    static Engine* getInstance();

    // Main Game Loop update function
    void update();

    void loadScene();

    //Getters
    std::vector<Mesh *> meshes() const;
    std::vector<Texture *> textures() const;

    void setRenderer(Renderer *rendererIn);
    void setMainWindow(MainWindow *mainWindowIn);
    void setInput(Input *inputIn){mInput = inputIn;};


    Terrain* mTerrain{ nullptr };

    GameObject* mPlayer{ nullptr };

    GameObject* mBall2_GameObject{ nullptr };

    GameObject* BallTracker{ nullptr };

    std::vector<GameObject*> mCollectibles;
    uint8_t collected_items = 0;

    GameObject* Enemy;

    struct ball{
        ball(){};
        bool bBallInAir = true;

        float BallRadius = 1.f;
        float BallMass = 1.f;
        glm::vec3 BallVelocity{0.f,0.f,0.f};

        glm::vec3 LastNormal = {0.f, 0.f, 0.f};
        glm::vec3 BallPosition = {80.f, 20.f, 80.f};
    }
    mBall = ball();
    ball mBall2 = ball();

    void moveBall(ball&);
private:
    Engine();
    ~Engine() = default;




    // Delete copy constructor and assignment operator
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    void readTexture(std::string textureName);

    Renderer* mRenderer{ nullptr };
    MainWindow* mMainWindow { nullptr };

    Logger& mLogger;

    std::vector<class Mesh*> mMeshes;
    std::vector<class Texture*> mTextures;
};

#endif // ENGINE_H
