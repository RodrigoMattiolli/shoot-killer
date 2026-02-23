#include <GL/glut.h>
#include <iostream>
#include "game.h"

int main(int argc, char** argv) {
    //GLUT
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 700); 
    glutCreateWindow("Trabalho 3D - Shoot Killer");
    
    Game::init(argv[1]);

    //callbacks
    glutDisplayFunc(Game::display);
    glutReshapeFunc(Game::reshape);
    glutKeyboardFunc(Game::keyDown);
    glutKeyboardUpFunc(Game::keyUp);
    glutSpecialFunc(Game::specialDown);
    glutSpecialUpFunc(Game::specialUp);
    glutPassiveMotionFunc(Game::mouseMotion); 
    glutMotionFunc(Game::mouseMotion);       
    glutMouseFunc(Game::mouseClick);
    glutIdleFunc(Game::update);

    glutMainLoop();
    return 0;
}