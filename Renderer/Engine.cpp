#include "Engine.h"
#include "MainWindow.h"
#include "Mesh.h"
#include "Texture.h"

#include "GameObject.h"
#include "Transform.h"
#include "Terrain.h"
#include "Collider.h"
#include "Renderer.h"
#include "Logger.h"
#include <cmath>


Engine::Engine() : mLogger(Logger::getInstance())
{
}

void Engine::loadScene()
{

}

void Engine::readTexture(std::string textureName)
{
    // Texture update: - textures must be made before the Descriptor sets!
    Texture* newTexture = new Texture(textureName);
    mRenderer->createTextureImage(newTexture);
    mRenderer->createTextureImageView(newTexture);
    mTextures.push_back(newTexture);
}

float DeltaTime = 0.01f; //I'll calculate DeltaTime from process time at a later date.
//Right now each frame simulates 1/100th of a second.



///Moves the specified ball.
void Engine::moveBall(ball& _ball){
    //Get height and normals.
    float height = mRenderer->mSurface->heightAtPoint(glm::vec2(_ball.BallPosition.x, _ball.BallPosition.z));
    glm::vec3 n = mRenderer->mSurface->NormalAtPoint(glm::vec2(_ball.BallPosition.x, _ball.BallPosition.z));


    //Height is returned as null if out of bounds.
    if(n != glm::vec3(NULL)){


        //Check if normals are the same.
        if ( _ball.LastNormal.x != n.x && _ball.LastNormal.y != n.y && _ball.LastNormal.z != n.z && n != glm::vec3(NULL))
        {
            if(_ball.bBallInAir== false){
                if(_ball.BallPosition.y - _ball.BallRadius <= height){
                    _ball.BallPosition.y = height + _ball.BallRadius;
                }

                _ball.BallVelocity -= 2.f * glm::dot(_ball.BallVelocity, n)*n;
                LOGP("New Triangle!");
            }
        }

        //Calculates force on the ball when sliding. Is overwritten if the ball is still in the air.
        glm::vec3 F = glm::vec3(n.x * n.y * 9.81f, (pow(n.y, 2.f) - 1.f)*9.81f, n.y * n.z * 9.81f);

        if(_ball.bBallInAir == true){
            if(_ball.BallPosition.y - _ball.BallRadius <= height){
                _ball.BallPosition.y = height + _ball.BallRadius;
                _ball.BallVelocity -= 2.f * glm::dot(_ball.BallVelocity, n)*n * 0.9f; // Bounce!!
                LOGP("Bounce!");
                glm::vec3 sizeCheck = 2.f * glm::dot(_ball.BallVelocity, n)*n * 0.9f;

                //If the bouncing is very small, it should stand to reason that we swap to sliding.
                if(sizeCheck.y < 2) {_ball.bBallInAir = false; LOGP("No more bouncing.");}
            }
        }

        if (_ball.bBallInAir == false){

            //check if flying.
            if(_ball.BallPosition.y - _ball.BallRadius >= height+1){
                _ball.bBallInAir = true;
            }
        } else  {
            //If we are still the air, overwrite force to plain gravity.
            F = {0.f, -9.81, 0.f};
        }

        //Updates normal.
        _ball.LastNormal = n;

        //Uses Euler's method to calculate position of ball on this frame.
        _ball.BallPosition += glm::vec3(_ball.BallVelocity.x * DeltaTime, _ball.BallVelocity.y * DeltaTime, _ball.BallVelocity.z * DeltaTime) +
                              glm::vec3(F.x * 0.5f * pow(DeltaTime, 2.f),  F.y * 0.5f * pow(DeltaTime, 2.f),F.z * 0.5f * pow(DeltaTime, 2.f)); // 9.14.

        _ball.BallVelocity += glm::vec3(F.x * DeltaTime, F.y * DeltaTime, F.z * DeltaTime);

        //we fall off the grid.

    } else {
        //Out of bounds. Having it fall is neat.
        _ball.bBallInAir = true;
        glm::vec3 F{0.f, -9.81f, 0.f};

        _ball.BallPosition += glm::vec3(_ball.BallVelocity.x * DeltaTime, _ball.BallVelocity.y * DeltaTime, _ball.BallVelocity.z * DeltaTime) +
                              glm::vec3(F.x * 0.5f * pow(DeltaTime, 2.f),F.y * 0.5f * pow(DeltaTime, 2.f), F.z * 0.5f * pow(DeltaTime, 2.f)); // 9.14.

        _ball.BallVelocity += glm::vec3(F.x * DeltaTime, F.y * DeltaTime, F.z * DeltaTime);
    }

}

///Main loop.
void Engine::update()
{


    // 1. get input from mouse and keyboard
    mMainWindow->handleInput();

    //Hacky input handling in update loop.

    glm::vec3 playerRotation = mPlayer->mTransform->rotation;

    Input control = *mInput;

    //Move balls. Discards position set during object creation and uses ball struct's position instead.

    moveBall(mBall);


    mRenderer->mMeshes[0]->PositionTrack(mPlayer->mTransform->position, mBall.BallPosition);



    //Apply ball position to object transform. Note that the first ball reuses the mPlayer variable from GEA.



    mPlayer->mTransform->position = mBall.BallPosition;

    mBall2_GameObject->mTransform->position = {10, -10, 10};




    mRenderer->update();





}

Engine* Engine::getInstance()
{
    static Engine mInstance;
    return &mInstance;
}

std::vector<Mesh *> Engine::meshes() const
{
    return mMeshes;
}

std::vector<Texture *> Engine::textures() const
{
    return mTextures;
}

void Engine::setRenderer(Renderer *rendererIn)
{
    mRenderer = rendererIn;
}

void Engine::setMainWindow(MainWindow *mainWindowIn)
{
        mMainWindow = mainWindowIn;
}
