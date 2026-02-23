#include "game.h"
#include "world.h"
#include "svgparser.h"
#include "imageloader.h" 
#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <sstream>

namespace Game {
    World gameWorld;
    int windowWidth = 800;
    int windowHeight = 700;
    int cameraMode = 0; 

    float camDistFactor = 4.0f; 
    float camAlpha = 0.0f; 
    float camBeta = 20.0f; 
    bool isRightMousePressed = false;

    GLuint texGrass = 0;
    GLuint texBricks = 0;
    GLuint texBackground = 0; 

    const float PI = 3.14159265358979323846;
    const float TO_RAD = PI / 180.0f;

    //parametros globais de jogo
    const float PLAYER_SPEED = 2.55f;    
    const float ROTATION_SPEED = 2.55f;  
    const float JUMP_FORCE = 5.5f;       
    const float GRAVITY = 0.2f;       
    const float SHOT_SPEED = 8.0f;
    const float PITCH_LIMIT = 45.0f;
    const int   RESPAWN_TIME = 3000; 

    bool keys[256] = {0}; 
    bool specialKeys[256] = {0};

    float getObstacleHeight(const Entity& obs) {
        return (obs.r * 1.5f) * 0.7f;
    }

    //helpers de texturas
    GLuint textureFromImage(Image* image) {
        if (!image) return 0;
        GLuint textureId;
        glGenTextures(1, &textureId);
        glBindTexture(GL_TEXTURE_2D, textureId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
        gluBuild2DMipmaps(GL_TEXTURE_2D, 3, image->width, image->height, GL_RGB, GL_UNSIGNED_BYTE, image->pixels);
        return textureId;
    }

    void loadTextures() {
        Image* imgGrass = loadBMP("grass.bmp");
        if (imgGrass) { texGrass = textureFromImage(imgGrass); delete imgGrass; }
        else { std::cerr << "[AVISO] grass.bmp nao encontrado" << std::endl; }

        Image* imgBricks = loadBMP("bricks.bmp");
        if (imgBricks) { texBricks = textureFromImage(imgBricks); delete imgBricks; }
        else { std::cerr << "[AVISO] bricks.bmp nao encontrado" << std::endl; }

        Image* imgBackground = loadBMP("background.bmp");
            if (imgBackground) { texBackground = textureFromImage(imgBackground); delete imgBackground; }
            else { std::cerr << "[AVISO] background.bmp nao encontrado" << std::endl; }
        }
    

    float distSq(float x1, float z1, float x2, float z2) {
        return (x1 - x2)*(x1 - x2) + (z1 - z2)*(z1 - z2);
    }

    //checagem de colisão hitbox
    bool checkPointCylinder(float px, float py, float pz, const Entity& e) {
        float feet = e.z;
        float head = e.z + (e.r * 4.0f); 
        if (py < feet || py > head) return false;
        float d2 = distSq(px, pz, e.x, e.y);
        float hitRadius = e.r * 1.3f; 
        return d2 < (hitRadius * hitRadius);
    }

    bool isColliding(const Entity& a, const Entity& b) {
        float d2 = distSq(a.x, a.y, b.x, b.y);
        float rSum = (a.r * 1.1f) + (b.r * 1.1f);
        return d2 < (rSum * rSum);
    }

    void resetGame() {
        gameWorld.player1.reset();
        gameWorld.player2.reset();
        gameWorld.projectiles.clear();
        gameWorld.gameOver = false;
        gameWorld.winnerID = 0;
        gameWorld.nightMode = false; 
        gameWorld.paused = false; 
        camDistFactor = 4.0f; 
        camAlpha = 0.0f; 
        camBeta = 20.0f;
    }

    //logica do tiro
    void shoot(Entity& shooter, int ownerID) {
        if (gameWorld.gameOver || shooter.isInvincible) return;

        float yawRad = shooter.angle * TO_RAD;
        float pitchRad = shooter.pitch * TO_RAD;
        float r = shooter.r;

        float lookDirX = cos(yawRad) * cos(pitchRad);
        float lookDirY = -sin(pitchRad); 
        float lookDirZ = sin(yawRad) * cos(pitchRad);

        float rightX = cos(yawRad + PI/2.0f);
        float rightZ = sin(yawRad + PI/2.0f);
        float flatFwdX = cos(yawRad);
        float flatFwdZ = sin(yawRad);

        float shoulderOffsetSide = 0.8f * r; 
        float shoulderOffsetFwd  = 0.2f * r;

        float shoulderX = shooter.x + (rightX * shoulderOffsetSide) + (flatFwdX * shoulderOffsetFwd);
        float shoulderY = shooter.z + (r * 2.55f); 
        float shoulderZ = shooter.y + (rightZ * shoulderOffsetSide) + (flatFwdZ * shoulderOffsetFwd);

        float gunLength = r * 1.5f;
        float startX = shoulderX + (lookDirX * gunLength);
        float startY = shoulderY + (lookDirY * gunLength);
        float startZ = shoulderZ + (lookDirZ * gunLength);

        float eyeHeight = shooter.z + (r * 3.0f);
        float targetDist = 100.0f;
        
        float targetX = shooter.x + (lookDirX * targetDist);
        float targetY = eyeHeight + (lookDirY * targetDist);
        float targetZ = shooter.y + (lookDirZ * targetDist);

        float bulletDx = targetX - startX;
        float bulletDy = targetY - startY;
        float bulletDz = targetZ - startZ;

        float len = sqrt(bulletDx*bulletDx + bulletDy*bulletDy + bulletDz*bulletDz);
        if (len > 0) { bulletDx /= len; bulletDy /= len; bulletDz /= len; }

        Projectile p(startX, startY, startZ, 
                     bulletDx * SHOT_SPEED, bulletDy * SHOT_SPEED, bulletDz * SHOT_SPEED, 
                     ownerID);
        gameWorld.projectiles.push_back(p);
    }

    //logica de fisica e colisçoes
    void updatePhysics(Entity& e, bool isP1) {
        if (gameWorld.gameOver || gameWorld.paused) return;
        
        if (e.isInvincible) {
            float now = glutGet(GLUT_ELAPSED_TIME);
            if (now > e.invincibilityEnd) e.isInvincible = false;
        }

        e.z += e.velY;
        e.velY -= GRAVITY;
        float groundLevel = 0.0f;
        //colisao com topo do obstaculo
        for (const auto& obs : gameWorld.obstacles) {
            if (isColliding(e, obs)) {
                float h = getObstacleHeight(obs);
                float prevZ = e.z - e.velY;
                
                if (prevZ >= h || e.z >= h) {
                    groundLevel = std::max(groundLevel, h);
                }
            }
        }

        //colisao se um player pula em cima do outro
        Entity& other = isP1 ? gameWorld.player2 : gameWorld.player1;
        if (other.lives > 0 && isColliding(e, other)) {
            float otherTop = other.z + (other.r * 4.0f);
            float prevZ = e.z - e.velY;
            if (prevZ >= otherTop) {
                groundLevel = std::max(groundLevel, otherTop);
            }
        }

        if (e.z <= groundLevel) {
            e.z = groundLevel;
            e.velY = 0;
            e.isJumping = false;
            e.inAir = false;
        } else {
            e.inAir = true;
        }
    }

    //logica de colisao com a arena
    void moveEntity(Entity& e, float speed, float strafe, bool isP1) {
        if (gameWorld.gameOver || gameWorld.paused) return;
        
        float rad = e.angle * TO_RAD;
        float dx = cos(rad) * speed + cos(rad + PI/2) * strafe;
        float dy = sin(rad) * speed + sin(rad + PI/2) * strafe; 
        
        float newX = e.x + dx;
        float newY = e.y + dy;
        
        //arena
        float dArena = sqrt(pow(newX - gameWorld.arena.x, 2) + pow(newY - gameWorld.arena.y, 2));
        if (dArena > (gameWorld.arena.r - e.r)) return; 
        
        Entity ghost = e; 
        ghost.x = newX; ghost.y = newY;
        
        //parede dos obstaculos
        for (const auto& obs : gameWorld.obstacles) {
            if (isColliding(ghost, obs)) {
                float h = getObstacleHeight(obs);
                if (e.z < h) return; 
            }
        }
        
        //entre players
        Entity& other = isP1 ? gameWorld.player2 : gameWorld.player1;
        if (other.lives > 0 && isColliding(ghost, other)) {
            float otherTop = other.z + (other.r * 4.0f);
            if (e.z < otherTop) return; 
        }
        
        e.x = newX; e.y = newY;
        if (speed != 0 || strafe != 0) {
            float animSpeed = 5.0f;
            e.legAngle += animSpeed * e.walkDir;
            if (e.legAngle > 45.0f || e.legAngle < -45.0f) e.walkDir *= -1;
            e.kneeAngle = (e.legAngle > 0) ? e.legAngle : 0;
        } else {
            e.legAngle = 0;
            e.kneeAngle = 0;
        }
    }

    //checagem dos tiros
    void updateProjectiles() {
        if (gameWorld.gameOver || gameWorld.paused) return;
        for (auto& p : gameWorld.projectiles) {
            if (!p.active) continue;
            p.x += p.dx; p.y += p.dy; p.z += p.dz;
            
            float dCenter = distSq(p.x, p.z, gameWorld.arena.x, gameWorld.arena.y);
            if (dCenter > pow(gameWorld.arena.r * 1.2f, 2)) { p.active = false; continue; }
            if (p.y < 0) { p.active = false; continue; }

            Entity* target = (p.ownerID == 1) ? &gameWorld.player2 : &gameWorld.player1;
            if (target->lives > 0 && !target->isInvincible && checkPointCylinder(p.x, p.y, p.z, *target)) {
                p.active = false;
                target->lives--;
                if (target->lives <= 0) {
                    gameWorld.gameOver = true;
                    gameWorld.winnerID = p.ownerID;
                } else {
                    target->isInvincible = true;
                    target->invincibilityEnd = glutGet(GLUT_ELAPSED_TIME) + RESPAWN_TIME;
                }
            }
            
            for (const auto& obs : gameWorld.obstacles) {
                float h = getObstacleHeight(obs);
                if (p.y >= 0 && p.y <= h) {
                    float d2 = distSq(p.x, p.z, obs.x, obs.y);
                    if (d2 < obs.r * obs.r) {
                        p.active = false; 
                        break;
                    }
                }
            }
        }
        gameWorld.projectiles.erase(std::remove_if(gameWorld.projectiles.begin(), gameWorld.projectiles.end(), [](const Projectile& p){ return !p.active; }), gameWorld.projectiles.end());
    }

    //logica de iluminação
    void updateLighting() {
        glEnable(GL_LIGHTING);
        glEnable(GL_COLOR_MATERIAL); 

        //modo diurno
        if (!gameWorld.nightMode) {
            GLfloat lightPos[] = { 0.0f, 500.0f, 500.0f, 0.0f }; 
            GLfloat white[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            GLfloat ambient[] = { 0.6f, 0.6f, 0.6f, 1.0f }; 
            GLfloat globalAmb[] = { 0.2f, 0.2f, 0.2f, 1.0f };
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);
            glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
            glLightfv(GL_LIGHT0, GL_DIFFUSE, white);
            glLightfv(GL_LIGHT0, GL_SPECULAR, white);
            glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
            glEnable(GL_LIGHT0);
            glDisable(GL_LIGHT1); 
            glDisable(GL_LIGHT2);
        } else {
            //modo noturno
            GLfloat weakAmbient[] = { 0.02f, 0.02f, 0.02f, 1.0f }; 
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, weakAmbient);
            glDisable(GL_LIGHT0); 
            
            GLfloat colDiff[] = { 1.0f, 1.0f, 0.9f, 1.0f }; 
            GLfloat colSpec[] = { 1.0f, 1.0f, 1.0f, 1.0f };

            auto setupSpot = [&](int lightID, const Entity& p) {
                float yawRad = p.angle * TO_RAD;
                float pitchRad = p.pitch * TO_RAD;
                float r = p.r;
                float dirX = cos(yawRad) * cos(pitchRad);
                float dirY = -sin(pitchRad); 
                float dirZ = sin(yawRad) * cos(pitchRad);
                
                float flatFwdX = cos(yawRad);
                float flatFwdZ = sin(yawRad);
                float rightX = cos(yawRad + PI/2.0f);
                float rightZ = sin(yawRad + PI/2.0f);
                
                float shoulderOffsetSide = 0.8f * r;
                float shoulderOffsetFwd  = 0.2f * r;
                float shoulderX = p.x + (rightX * shoulderOffsetSide) + (flatFwdX * shoulderOffsetFwd);
                float shoulderY = p.z + (r * 2.55f);
                float shoulderZ = p.y + (rightZ * shoulderOffsetSide) + (flatFwdZ * shoulderOffsetFwd);
                float gunLength = r * 1.5f;

                GLfloat pos[] = { shoulderX + dirX * gunLength, shoulderY + dirY * gunLength, shoulderZ + dirZ * gunLength, 1.0f };
                GLfloat dir[] = { dirX, dirY, dirZ };

                glLightfv(lightID, GL_POSITION, pos);
                glLightfv(lightID, GL_SPOT_DIRECTION, dir);
                glLightfv(lightID, GL_DIFFUSE, colDiff);
                glLightfv(lightID, GL_SPECULAR, colSpec);

                glLightf(lightID, GL_CONSTANT_ATTENUATION, 1.0f);
                glLightf(lightID, GL_LINEAR_ATTENUATION, 0.01f); 
                glLightf(lightID, GL_QUADRATIC_ATTENUATION, 0.0002f);

                glLightf(lightID, GL_SPOT_CUTOFF, 55.0f); 
                glLightf(lightID, GL_SPOT_EXPONENT, 5.0f); 
                
                glEnable(lightID);
            };
            if (gameWorld.player1.lives > 0) setupSpot(GL_LIGHT1, gameWorld.player1); else glDisable(GL_LIGHT1);
            if (gameWorld.player2.lives > 0) setupSpot(GL_LIGHT2, gameWorld.player2); else glDisable(GL_LIGHT2);
        }
    }

    //CONSTRUTORES DE OBJETOS

    void drawCircle(float x, float z, float radius, float y, int segments, GLuint texID) {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        if (texID != 0) { 
            glEnable(GL_TEXTURE_2D); 
            glBindTexture(GL_TEXTURE_2D, texID);
            glColor3f(1.0f, 1.0f, 1.0f); 
        } else { 
            glDisable(GL_TEXTURE_2D);
        }
        
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f); 
        if(texID != 0) glTexCoord2f(0.5f, 0.5f); 
        glVertex3f(x, y, z);
        for (int i = 0; i <= segments; i++) {
            float angle = 2.0f * PI * float(i) / float(segments);
            float dx = cos(angle);
            float dz = sin(angle);
            if (texID != 0) {
                float u = (x + radius * dx) / 200.0f; 
                float v = (z + radius * dz) / 200.0f;
                glTexCoord2f(u, v);
            }
            glVertex3f(x + radius * dx, y, z + radius * dz);
        }
        glEnd();
        if (texID != 0) glDisable(GL_TEXTURE_2D);
    }

    void drawCylinderSide(float x, float z, float radius, float height, float baseY, int segments, GLuint texID) {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        if (texID != 0) { 
            glEnable(GL_TEXTURE_2D); 
            glBindTexture(GL_TEXTURE_2D, texID);
            glColor3f(1.0f, 1.0f, 1.0f); 
        } else { 
            glDisable(GL_TEXTURE_2D); 
        }
        
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; i++) {
            float angle = 2.0f * PI * float(i) / float(segments);
            float dx = cos(angle);
            float dz = sin(angle);
            glNormal3f(dx, 0.0f, dz); 
            float u = (float)i / (float)segments * 4.0f; 
            if (texID != 0) glTexCoord2f(u, 1.0f);
            glVertex3f(x + radius * dx, baseY + height, z + radius * dz); 
            if (texID != 0) glTexCoord2f(u, 0.0f);
            glVertex3f(x + radius * dx, baseY,          z + radius * dz); 
        }
        glEnd();
        if (texID != 0) glDisable(GL_TEXTURE_2D);
    }

    void drawCapsule(float radius, float length) {
        glutSolidSphere(radius, 10, 10);
        GLUquadric* quad = gluNewQuadric();
        gluCylinder(quad, radius, radius, length, 10, 10);
        gluDeleteQuadric(quad);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, length);
        glutSolidSphere(radius, 10, 10);
        glPopMatrix();
    }

    void drawHumanoid(const Entity& e, int id, int viewID, bool forceFirstPerson) {
        if (e.isInvincible) {
            int currentTime = glutGet(GLUT_ELAPSED_TIME);
            if ((currentTime / 100) % 2 == 0) return; 
        }

        bool isFirstPersonMode = (cameraMode == 0 || forceFirstPerson);
        bool amITheCamera = (viewID == id);
        bool drawBody = !(amITheCamera && isFirstPersonMode);

        glPushMatrix();
            glTranslatef(e.x, e.z, e.y); 
            glRotatef(90.0f - e.angle, 0.0f, 1.0f, 0.0f); 

            float legLen = e.r * 1.3f; 
            float legRad = e.r * 0.28f; 
            float hipH   = legLen + legRad; 
            float thighLen = legLen * 0.5f;
            float shinLen  = legLen * 0.5f;

            if (drawBody) {
                if (id == 1) glColor3f(0.0f, 1.0f, 0.0f); else glColor3f(1.0f, 0.0f, 0.0f);
                
                glPushMatrix();
                    glTranslatef(0.0f, hipH + (e.r * 0.8f), 0.0f); 
                    glScalef(e.r * 1.1f, e.r * 1.3f, e.r * 0.8f); 
                    glutSolidSphere(1.0f, 20, 20); 
                glPopMatrix();
                
                glPushMatrix();
                    glColor3f(1.0f, 0.8f, 0.6f); 
                    glTranslatef(0.0f, hipH + (e.r * 1.9f), 0.1f * e.r); 
                    glRotatef(e.pitch, 1.0f, 0.0f, 0.0f);
                    glutSolidSphere(e.r * 0.55f, 15, 15);
                    
                    glColor3f(0.0f, 0.0f, 0.0f);
                    glPushMatrix();
                        glTranslatef(-e.r*0.2f, 0.05f, e.r * 0.45f); 
                        glutSolidSphere(e.r * 0.09f, 8, 8);
                    glPopMatrix();
                    glPushMatrix();
                        glTranslatef(e.r*0.2f, 0.05f, e.r * 0.45f); 
                        glutSolidSphere(e.r * 0.09f, 8, 8);
                    glPopMatrix();
                glPopMatrix();

                glPushMatrix(); 
                    if (id == 1) glColor3f(0.0f, 1.0f, 0.0f); else glColor3f(1.0f, 0.0f, 0.0f);
                    glTranslatef(e.r * 0.4f, hipH, 0.0f); 
                    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);   
                    glRotatef(e.legAngle, 1.0f, 0.0f, 0.0f); 
                    drawCapsule(legRad, thighLen);
                    glTranslatef(0.0f, 0.0f, thighLen); 
                    glRotatef(std::abs(e.legAngle) * 0.8f, 1.0f, 0.0f, 0.0f); 
                    drawCapsule(legRad, shinLen);
                glPopMatrix();
                
                glPushMatrix(); 
                    glTranslatef(-e.r * 0.4f, hipH, 0.0f); 
                    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
                    glRotatef(-e.legAngle, 1.0f, 0.0f, 0.0f); 
                    drawCapsule(legRad, thighLen);
                    glTranslatef(0.0f, 0.0f, thighLen);
                    glRotatef(std::abs(e.legAngle) * 0.8f, 1.0f, 0.0f, 0.0f);
                    drawCapsule(legRad, shinLen);
                glPopMatrix();
            }

            glPushMatrix();
                if (id == 1) glColor3f(0.0f, 1.0f, 0.0f); else glColor3f(1.0f, 0.0f, 0.0f);
                glTranslatef(-e.r * 0.8f, hipH + (e.r * 1.1f), 0.0f); 
                glRotatef(e.pitch, 1.0f, 0.0f, 0.0f); 
                
                glPushMatrix();
                    drawCapsule(e.r * 0.22f, e.r * 1.5f);
                glPopMatrix();
                
                glDisable(GL_LIGHTING);
                glColor3f(1.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, e.r * 1.5f); 
                glutSolidSphere(e.r * 0.28f, 8, 8); 
                glEnable(GL_LIGHTING);
            glPopMatrix();

        glPopMatrix();
    }

    void drawWorld(int viewPlayerID, bool forceFirstPerson) {
        updateLighting(); 
        
        glColor3f(0.0f, 0.0f, 1.0f);
        drawCircle(gameWorld.arena.x, gameWorld.arena.y, gameWorld.arena.r, 0.0f, 50, texGrass);
        
        for (const auto& obs : gameWorld.obstacles) {
            float h = getObstacleHeight(obs);
            glColor3f(0.2f, 0.2f, 0.2f);
            drawCylinderSide(obs.x, obs.y, obs.r, h, 0.0f, 20, texBricks);
            glColor3f(0.2f, 0.2f, 0.2f); 
            drawCircle(obs.x, obs.y, obs.r, h, 20, 0);
        }

        if(gameWorld.player1.lives > 0) drawHumanoid(gameWorld.player1, 1, viewPlayerID, forceFirstPerson);
        if(gameWorld.player2.lives > 0) drawHumanoid(gameWorld.player2, 2, viewPlayerID, forceFirstPerson);
        
        glDisable(GL_LIGHTING); 
        glColor3f(1.0f, 0.8f, 0.0f); 
        for (const auto& p : gameWorld.projectiles) {
            if (p.active) {
                glPushMatrix();
                glTranslatef(p.x, p.y, p.z);
                glutSolidSphere(2.0f, 10, 10);
                glPopMatrix();
            }
        }
        if (!gameWorld.nightMode) glEnable(GL_LIGHTING);
    }

    void drawBackground() {
        if (texBackground == 0) return; 

        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, windowWidth, 0, windowHeight); 

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texBackground);
        glColor3f(1.0f, 1.0f, 1.0f);

        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(windowWidth, 0.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex2f(windowWidth, windowHeight);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, windowHeight);
        glEnd();

        glDisable(GL_TEXTURE_2D); 
        if (!gameWorld.nightMode) glEnable(GL_LIGHTING); 
        glEnable(GL_DEPTH_TEST);

        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
    }

    void drawMinimap() {
        int mapSize = (windowWidth / 4) * 0.75f; 
        
        auto drawMiniScene = [&](int vx, int vy, int size) {
            glViewport(vx, vy, size, size);
            glMatrixMode(GL_PROJECTION);
            glPushMatrix();
            glLoadIdentity();
            float r = gameWorld.arena.r;
            float cx = gameWorld.arena.x;
            float cy = gameWorld.arena.y;
            gluOrtho2D(cx - r, cx + r, cy - r, cy + r);
            glMatrixMode(GL_MODELVIEW);
            glPushMatrix();
            glLoadIdentity();
            glDisable(GL_LIGHTING);
            glDisable(GL_TEXTURE_2D);
            glDisable(GL_DEPTH_TEST); 
            
            glColor3f(0.0f, 0.0f, 1.0f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            for(int i=0; i<50; i++) {
                float theta = 2.0f * PI * float(i) / 50.0f;
                glVertex2f(cx + r * cos(theta), cy + r * sin(theta));
            }
            glEnd();
            
            glColor3f(0.0f, 0.0f, 0.0f);
            for(const auto& obs : gameWorld.obstacles) {
                glBegin(GL_POLYGON); 
                for(int i=0; i<20; i++) {
                    float theta = 2.0f * PI * float(i) / 20.0f;
                    glVertex2f(obs.x + obs.r * cos(theta), obs.y + obs.r * sin(theta));
                }
                glEnd();
            }
            
            if(gameWorld.player1.lives > 0) {
                glColor3f(0.0f, 1.0f, 0.0f);
                glBegin(GL_POLYGON);
                for(int i=0; i<20; i++) {
                    float theta = 2.0f * PI * float(i) / 20.0f;
                    glVertex2f(gameWorld.player1.x + gameWorld.player1.r * cos(theta), 
                               gameWorld.player1.y + gameWorld.player1.r * sin(theta));
                }
                glEnd();
            }
            
            if(gameWorld.player2.lives > 0) {
                glColor3f(1.0f, 0.0f, 0.0f);
                glBegin(GL_POLYGON);
                for(int i=0; i<20; i++) {
                    float theta = 2.0f * PI * float(i) / 20.0f;
                    glVertex2f(gameWorld.player2.x + gameWorld.player2.r * cos(theta), 
                               gameWorld.player2.y + gameWorld.player2.r * sin(theta));
                }
                glEnd();
            }

            glEnable(GL_DEPTH_TEST);
            glPopMatrix();
            glMatrixMode(GL_PROJECTION);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
        };

        drawMiniScene((windowWidth / 2) - mapSize, 0, mapSize);
        drawMiniScene(windowWidth - mapSize, 0, mapSize);
    }

    void drawTextCentered(float cx, float y, std::string text, void* font) {
        int width = glutBitmapLength(font, (const unsigned char*)text.c_str());
        glRasterPos2f(cx - (float)width / 2.0f, y);
        for (char c : text) glutBitmapCharacter(font, c);
    }

    void drawPANEL() {
        glViewport(0, 0, windowWidth, windowHeight);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, windowWidth, 0, windowHeight);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glDisable(GL_DEPTH_TEST); 
        glPushAttrib(GL_ENABLE_BIT); 
        glDisable(GL_LIGHTING); 
        glDisable(GL_TEXTURE_2D); 

        if (gameWorld.paused && !gameWorld.gameOver) {
            glColor3f(1.0f, 1.0f, 1.0f);
            drawTextCentered(windowWidth / 2.0f, windowHeight / 2.0f, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);
        }

        std::stringstream ss1; ss1 << "Verde: " << gameWorld.player1.lives;
        glColor3f(0.0f, 0.5f, 0.0f); 
        drawTextCentered(windowWidth * 0.25f, windowHeight - 30, ss1.str(), GLUT_BITMAP_TIMES_ROMAN_24);

        std::stringstream ss2; ss2 << "Vermelho: " << gameWorld.player2.lives;
        glColor3f(0.8f, 0.0f, 0.0f); 
        drawTextCentered(windowWidth * 0.75f, windowHeight - 30, ss2.str(), GLUT_BITMAP_TIMES_ROMAN_24);

        if (gameWorld.gameOver) {
            float cx = windowWidth / 2.0f;
            float cy = 450.0f; 
            std::string winMsg = (gameWorld.winnerID == 1) ? "JOGADOR VERDE VENCEU!" : "JOGADOR VERMELHO VENCEU!";
            glColor3f(1.0f, 1.0f, 1.0f); 
            drawTextCentered(cx, cy + 50, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
            drawTextCentered(cx, cy, winMsg, GLUT_BITMAP_TIMES_ROMAN_24);
            drawTextCentered(cx, cy - 40, "[R] RESTART", GLUT_BITMAP_8_BY_13);
            drawTextCentered(cx, cy - 60, "[ESC] SAIR", GLUT_BITMAP_8_BY_13);
        }

        glPopAttrib();
        glEnable(GL_DEPTH_TEST);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
    }

    // ====================================================

    //CAMERAS
    void setUpCamera(const Entity& player) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float ar = (float)(windowWidth/2) / (float)(windowHeight - 200); 
        gluPerspective(60.0f, ar, 1.0f, 5000.0f);
        
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        float extraHeight = (player.lives <= 0) ? 100.0f : 0.0f;
        
        float cx = player.x;
        float cy = player.z + (player.r * 2.8f) + extraHeight; 
        float cz = player.y;

        if (gameWorld.gameOver) {
             gluLookAt(gameWorld.arena.x, 300, gameWorld.arena.y + 1, gameWorld.arena.x, 0, gameWorld.arena.y, 0, 1, 0);
             return;
        }

        if (cameraMode == 0) { 
            float yawRad = player.angle * TO_RAD;
            float pitchRad = player.pitch * TO_RAD;
            float dx = cos(yawRad) * cos(pitchRad);
            float dy = -sin(pitchRad);
            float dz = sin(yawRad) * cos(pitchRad);
            gluLookAt(cx, cy, cz, cx+dx, cy+dy, cz+dz, 0.0f, 1.0f, 0.0f);
        } else { 
            float dist = player.r * camDistFactor;
            float finalYaw = (player.angle + camAlpha) * TO_RAD;
            float finalPitch = camBeta * TO_RAD; 

            float camX = cx - cos(finalYaw) * cos(finalPitch) * dist;
            float camZ = cz - sin(finalYaw) * cos(finalPitch) * dist;
            float camY = cy + sin(finalPitch) * dist; 

            gluLookAt(camX, camY, camZ, cx, cy, cz, 0.0f, 1.0f, 0.0f);
        }
    }

    void setUpPlayerVisionCamera(const Entity& player) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float aspect = (float)(windowWidth / 2) / 200.0f;
        if (aspect < 0.1f) aspect = 0.1f;
        gluPerspective(60.0f, aspect, 1.0f, 5000.0f);
        
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        float cx = player.x;
        float cy = player.z + (player.r * 2.8f); 
        float cz = player.y;
        float yawRad = player.angle * TO_RAD;
        float pitchRad = player.pitch * TO_RAD;
        float dx = cos(yawRad) * cos(pitchRad);
        float dy = -sin(pitchRad);
        float dz = sin(yawRad) * cos(pitchRad);

        gluLookAt(cx, cy, cz, cx+dx, cy+dy, cz+dz, 0.0f, 1.0f, 0.0f);
    }

    //================================================================

    //RENDERIZAÇÃO
    void display() {
        if (gameWorld.nightMode) glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        else glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        drawBackground(); 

        glViewport(0, 200, windowWidth/2, windowHeight - 200);
        setUpCamera(gameWorld.player1);
        drawWorld(1, false);

        glViewport(windowWidth/2, 200, windowWidth/2, windowHeight - 200);
        setUpCamera(gameWorld.player2);
        drawWorld(2, false);
        
        glViewport(0, 0, windowWidth/2, 200);
        setUpPlayerVisionCamera(gameWorld.player1); 
        drawWorld(1, true); 

        glViewport(windowWidth/2, 0, windowWidth/2, 200);
        setUpPlayerVisionCamera(gameWorld.player2); 
        drawWorld(2, true); 

        drawMinimap(); 

        drawPANEL();
        glutSwapBuffers();
    }

    void reshape(int w, int h) { windowWidth = w; windowHeight = h; }

    void init(std::string mapPath) {
        std::vector<SvgCircle> raw;
        if(!SvgParser::ParseFile(mapPath, raw)){
            std::cerr << "Erro ao abrir SVG" << std::endl;
            exit(1);
        }
        for (const auto& c : raw) {
            std::string sFill = c.fill;
            Entity e(c.cx, c.cy, c.r, sFill); 
            if (sFill.find("blue") != std::string::npos) gameWorld.arena = e;
            else if (sFill.find("green") != std::string::npos) gameWorld.player1 = e;
            else if (sFill.find("red") != std::string::npos) gameWorld.player2 = e;
            else if (sFill.find("black") != std::string::npos) gameWorld.obstacles.push_back(e);
        }

        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glEnable(GL_DEPTH_TEST);
        loadTextures();
    }

    //MOVIMENTO (MOUSE E TECLADO)
    void update() {
        if (gameWorld.gameOver) { glutPostRedisplay(); return; }
        if (gameWorld.paused) { glutPostRedisplay(); return; }

        if (keys['w']) moveEntity(gameWorld.player1, PLAYER_SPEED, 0, true);
        if (keys['s']) moveEntity(gameWorld.player1, -PLAYER_SPEED, 0, true);
        if (keys['a']) moveEntity(gameWorld.player1, 0, -PLAYER_SPEED, true);
        if (keys['d']) moveEntity(gameWorld.player1, 0, PLAYER_SPEED, true);
        if (keys['x'] && !gameWorld.player1.inAir) {
            gameWorld.player1.velY = JUMP_FORCE;
            gameWorld.player1.isJumping = true;
            gameWorld.player1.inAir = true;
        }
        if (specialKeys[GLUT_KEY_UP])    moveEntity(gameWorld.player2, PLAYER_SPEED, 0, false);
        if (specialKeys[GLUT_KEY_DOWN])  moveEntity(gameWorld.player2, -PLAYER_SPEED, 0, false);
        if (specialKeys[GLUT_KEY_LEFT])  gameWorld.player2.angle -= ROTATION_SPEED;
        if (specialKeys[GLUT_KEY_RIGHT]) gameWorld.player2.angle += ROTATION_SPEED;
        
        if (keys['8']) {
            gameWorld.player2.pitch -= 2.0f; 
            if(gameWorld.player2.pitch < -PITCH_LIMIT) gameWorld.player2.pitch = -PITCH_LIMIT;
        }
        if (keys['2']) {
            gameWorld.player2.pitch += 2.0f;
            if(gameWorld.player2.pitch > PITCH_LIMIT) gameWorld.player2.pitch = PITCH_LIMIT;
        }
        updatePhysics(gameWorld.player1, true);
        updatePhysics(gameWorld.player2, false);
        updateProjectiles();
        glutPostRedisplay();
    }

    void keyDown(unsigned char key, int x, int y) {
        keys[key] = true;
        if (key == 27) exit(0);
        if (gameWorld.gameOver) {
            if (key == 'r' || key == 'R') resetGame();
            return; 
        }
        if (key == 'n' || key == 'N') gameWorld.nightMode = !gameWorld.nightMode;
        if (key == 'p' || key == 'P') gameWorld.paused = !gameWorld.paused; 
        if (key == 'v') cameraMode = 0;
        if (key == 'b') cameraMode = 1;
        if (key == '+' || key == '=') { camDistFactor -= 0.2f; if (camDistFactor < 1.5f) camDistFactor = 1.5f; }
        if (key == '-' || key == '_') { camDistFactor += 0.2f; if (camDistFactor > 8.0f) camDistFactor = 8.0f; }
        if (key == '.') { if (!gameWorld.player2.inAir) { gameWorld.player2.velY = JUMP_FORCE; gameWorld.player2.isJumping = true; gameWorld.player2.inAir = true; }}
        if (key == 'm' || key == 'M' || key == 13) shoot(gameWorld.player2, 2);
    }

    void keyUp(unsigned char key, int x, int y) { keys[key] = false; }
    void specialDown(int k, int x, int y) { specialKeys[k] = true; }
    void specialUp(int k, int x, int y) { specialKeys[k] = false; }

    void mouseMotion(int x, int y) {
        if (gameWorld.gameOver || gameWorld.paused) return;
        if (x < 0 || x > windowWidth || y < 0 || y > windowHeight) return;

        static int lastX = x; static int lastY = y;
        int dx = x - lastX;
        int dy = y - lastY;
        lastX = x; lastY = y;

        if (isRightMousePressed) {
            camAlpha += dx * 0.5f; 
            camBeta += dy * 0.5f;  
            if (camBeta > 89.0f) camBeta = 89.0f;
            if (camBeta < -89.0f) camBeta = -89.0f;
        } 
        else {
            gameWorld.player1.angle += dx * 0.5f;
            gameWorld.player1.pitch += dy * 0.5f; 
            
            if (gameWorld.player1.pitch > PITCH_LIMIT) gameWorld.player1.pitch = PITCH_LIMIT;
            if (gameWorld.player1.pitch < -PITCH_LIMIT) gameWorld.player1.pitch = -PITCH_LIMIT;
        }
    }

    void mouseClick(int button, int state, int x, int y) {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
            shoot(gameWorld.player1, 1);
        }
        if (button == GLUT_RIGHT_BUTTON) {
            if (state == GLUT_DOWN) isRightMousePressed = true;
            else if (state == GLUT_UP) isRightMousePressed = false;
        }
    }
}

//================================================================