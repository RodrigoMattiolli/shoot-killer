#ifndef WORLD_H
#define WORLD_H

#include <vector>
#include <string>

struct Projectile {
    float x, y, z;
    float dx, dy, dz;
    int ownerID;
    bool active;

    Projectile(float _x, float _y, float _z, float _dx, float _dy, float _dz, int _owner)
        : x(_x), y(_y), z(_z), dx(_dx), dy(_dy), dz(_dz), ownerID(_owner), active(true) {}
};

struct Entity {
    float x, y, z; 
    float angle, pitch;
    float startX, startY; 
    float r;
    std::string color;
    float velY;      
    bool isJumping;  
    bool inAir;
    bool alive;
    int lives;
    bool isInvincible;
    float invincibilityEnd; 
    float legAngle;   
    float kneeAngle;  
    int walkDir;      

    Entity() : x(0), y(0), z(0), 
               angle(0), pitch(0), 
               startX(0), startY(0), 
               r(0), color(""), 
               velY(0), isJumping(false), inAir(false), alive(true),
               lives(3), isInvincible(false), invincibilityEnd(0),
               legAngle(0), kneeAngle(0), walkDir(1) {} 

    Entity(float _x, float _y, float _r, std::string _c) 
        : x(_x), y(_y), z(0), 
          angle(-90), pitch(0), 
          startX(_x), startY(_y), 
          r(_r), color(_c), 
          velY(0), isJumping(false), inAir(false), alive(true),
          lives(3), isInvincible(false), invincibilityEnd(0),
          legAngle(0), kneeAngle(0), walkDir(1) 
          {}
    
    void reset() {
        x = startX;
        y = startY; 
        z = 0;
        angle = -90;
        pitch = 0;
        velY = 0;
        lives = 3;
        isInvincible = false;
        invincibilityEnd = 0;
        isJumping = false;
        inAir = false;
        alive = true;
        legAngle = 0;
        kneeAngle = 0;
    }
};

struct World {
    Entity arena;
    Entity player1;
    Entity player2;
    std::vector<Entity> obstacles;
    std::vector<Projectile> projectiles;
    
    bool gameOver;
    int winnerID; 
    bool nightMode; 
    bool paused;

    World() : gameOver(false), winnerID(0), nightMode(false), paused(false) {}
};

#endif