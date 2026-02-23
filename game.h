#ifndef GAME_H
#define GAME_H

#include <string>
#include "world.h"

namespace Game {
    void init(std::string mapPath);
    void display();
    void reshape(int w, int h);
    void update();
    void keyDown(unsigned char key, int x, int y);
    void keyUp(unsigned char key, int x, int y);
    void specialDown(int k, int x, int y);
    void specialUp(int k, int x, int y);
    void mouseMotion(int x, int y);
    void mouseClick(int button, int state, int x, int y);
    void setUpCamera(const Entity& player);
    void setUpPlayerVisionCamera(const Entity& player);
    void drawWorld(int viewPlayerID, bool forceFirstPerson = false); 
}

#endif