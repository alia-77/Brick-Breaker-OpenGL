#include <GL/glut.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <ctime>

enum GameState { INITIAL_MENU, MENU, SETTINGS, HOW_TO_PLAY, PLAYING, PAUSED, GAME_OVER, WIN };
GameState currentState = INITIAL_MENU;

int lives = 3;
float timeLeft = 300.0f;
bool timerRunning = true;
int score = 0;
int level = 0;
bool gameStart = false;

float brickColors[6][3] = { {1,0,0}, {0,0,1}, {0,1,0}, {1,0,1}, {1,1,0}, {0,1,1} };//colors
float paddleColors[6][3] = { {1,0,0}, {0,0,1}, {0,1,0}, {1,0,1}, {1,1,0}, {0,1,1} };
int brickColor = 0, paddleColor = 2, ballColor = 3;

float paddleX = 0.0f, paddleWidth = 5.0f;
float ballX = 0.0f, ballY = -12.0f;
float ballDirX = 0, ballDirY = 0;
bool ballLaunched = false;

const int ROWS = 5;
const int COLS = 10;
bool bricks[ROWS][COLS];
float brickWidth = 3.6f, brickHeight = 1.2f;

std::vector<std::pair<float, float>> confetti;

bool showTimeUp = false;
float timeUpY = 20.0f;

float levelTimes[3] = {300.0f, 180.0f, 60.0f};
const char* levelNames[3] = {"EASY (5:00)", "MEDIUM (3:00)", "HARD (1:00)"};

float shakeTimer = 0.0f;
float shakeMagnitude = 0.0f;

int selectedSetting = 0;

struct Particle {
    float x, y;
    float dirX, dirY;
    float life;
    float r, g, b;
};
std::vector<Particle> particles;

float menuBrickHue = 0.0f;  // For color animation
float menuBrickOffset = 0.0f;  // For wave effect

// FONTS
void drawBigText(const char* text, float x, float y, float r=1, float g=1, float b=1) {
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(0.0125f, 0.0125f, 0.0125f); 
    for (const char* c = text; *c; ++c)
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glPopMatrix();
}

void drawHugeText(const char* text, float x, float y, float r=1, float g=1, float b=1) {
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(0.015f, 0.015f, 0.015f);  
    for (const char* c = text; *c; ++c)
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glPopMatrix();
}

void drawMediumText(const char* text, float x, float y, float r=1, float g=1, float b=1) {
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(0.009f, 0.009f, 0.009f); 
    for (const char* c = text; *c; ++c)
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glPopMatrix();
}

void drawGradient(float topR, float topG, float topB, float botR, float botG, float botB) {
    glBegin(GL_QUADS);
    glColor3f(topR, topG, topB); glVertex2f(-20, 15);
    glColor3f(topR, topG, topB); glVertex2f(20, 15);
    glColor3f(botR, botG, botB); glVertex2f(20, -15);
    glColor3f(botR, botG, botB); glVertex2f(-20, -15);
    glEnd();
}

void drawGlowButton(const char* label, float x, float y, float w, float h, bool selected = false) {
    // Shadow
    glColor4f(0, 0, 0, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(x + 1.0f, y - 1.0f);
    glVertex2f(x + w + 1.0f, y - 1.0f);
    glVertex2f(x + w + 1.0f, y + h - 1.0f);
    glVertex2f(x + 1.0f, y + h - 1.0f);
    glEnd();

    // Glow
    if (selected) {
        glColor4f(0.3f, 0.9f, 1.0f, 0.8f); // cyan 
        glLineWidth(3.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x - 0.4f, y - 0.4f);
        glVertex2f(x + w + 0.4f, y - 0.4f);
        glVertex2f(x + w + 0.4f, y + h + 0.4f);
        glVertex2f(x - 0.4f, y + h + 0.4f);
        glEnd();
    }

    // Fill
    glBegin(GL_QUADS);
    glColor3f(0.15f, 0.15f, 0.35f);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor3f(0.30f, 0.30f, 0.65f);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();

    // Text
    glColor3f(1.0f, 1.0f, 1.0f);
    int len = 0;
    for (const char* c = label; *c; ++c) len++;  // count characters

    float scale = 0.013f;         
    float charWidth = 104.76f * scale;  // exact width of GLUT stroke char
    float totalWidth = len * charWidth;

    glPushMatrix();
    glTranslatef(x + (w - totalWidth) * 0.5f, y + h * 0.5f - 10.0f * scale, 0);
    glScalef(scale, scale, scale);
    for (const char* c = label; *c; ++c)
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glPopMatrix(); 
}

void drawAnimatedBrickWall() {
    menuBrickHue += 0.003f;
    if (menuBrickHue > 6.0f) menuBrickHue = 0.0f;
    
    menuBrickOffset += 0.02f;
    if (menuBrickOffset > 6.28f) menuBrickOffset = 0.0f;
    
    float brickW = 3.0f;
    float brickH = 1.5f;
    float gap = 0.15f;
    
    int rows = 22;
    int cols = 15;
    
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            float offsetX = (i % 2 == 0) ? 0 : brickW / 2;
            
            float x = -20 + j * (brickW + gap) + offsetX;
            float y = 15 - i * (brickH + gap);
            
            // Wave effect based on position
            float wave = sinf(menuBrickOffset + i * 0.5f + j * 0.3f) * 0.5f + 0.5f;
            
            // Rainbow color with wave intensity
            float hue = fmodf(menuBrickHue + i * 0.3f + j * 0.2f, 6.0f);
            int h = (int)hue;
            float f = hue - h;
            
            float r, g, b;
            switch(h) {
                case 0: r = 1;     g = f;     b = 0;     break;
                case 1: r = 1-f;   g = 1;     b = 0;     break;
                case 2: r = 0;     g = 1;     b = f;     break;
                case 3: r = 0;     g = 1-f;   b = 1;     break;
                case 4: r = f;     g = 0;     b = 1;     break;
                case 5: r = 1;     g = 0;     b = 1-f;   break;
                default: r = 1; g = 0; b = 0;
            }
            
            // Wave brightness
            float brightness = 0.2f + wave * 0.3f;
            glColor3f(r * brightness, g * brightness, b * brightness);
            
            // Draw brick
            glBegin(GL_QUADS);
            glVertex2f(x, y);
            glVertex2f(x + brickW, y);
            glVertex2f(x + brickW, y + brickH);
            glVertex2f(x, y + brickH);
            glEnd();
            
            // Outline
            glColor3f(0.1f, 0.1f, 0.15f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(x, y);
            glVertex2f(x + brickW, y);
            glVertex2f(x + brickW, y + brickH);
            glVertex2f(x, y + brickH);
            glEnd();
        }
    }
}

void drawInitialMenu() {
    // Clear with dark background first
    glClearColor(0.01f, 0.01f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Draw animated brick wall
    drawAnimatedBrickWall();
    
    // Dark overlay for readability
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(-20, -15);
    glVertex2f(20, -15);
    glVertex2f(20, 15);
    glVertex2f(-20, 15);
    glEnd();
    
    // Title with glow effect
    glColor3f(0.5f, 0.8f, 1.0f);
    drawHugeText("BRICK BREAKER", -10, 10);
    
    // Buttons
    drawGlowButton("START", -7, 2, 14, 3.5f);
    drawGlowButton("CONTROLS", -7, -2.5f, 14, 3.5f);
    drawGlowButton("SETTINGS", -7, -7, 14, 3.5f);
    
    drawMediumText("Click or Press Enter to Begin", -8, -11, 0.7f, 0.7f, 0.9f);
}

void drawHowToPlay() {
    drawGradient(0.03f, 0.03f, 0.12f, 0.01f, 0.01f, 0.06f);

    glColor3f(0.6f, 0.9f, 1.0f);
    drawHugeText("HOW TO PLAY", -7, 11);

    drawBigText("1. Move paddle with Arrow Keys or Mouse", -17, 6);
    drawBigText("2. Press SPACE to launch ball", -10, 3);
    drawBigText("3. Break all bricks to win!", -9, 0);
    drawBigText("4. Don't let the ball fall!", -9, -3);
    drawBigText("P = Pause • Q = Quit", -10, -7);

    drawGlowButton("BACK", -5, -11, 10, 3);
}

void drawSettings() {
    drawGradient(0.02f, 0.02f, 0.1f, 0.01f, 0.01f, 0.05f);

    glColor3f(0.7f, 0.9f, 1.0f);
    drawHugeText("SETTINGS", -6, 12);

    // Labels with arrow showing which is selected
    if (selectedSetting == 0) {
        drawBigText("PADDLE COLOR ?", -15, 8.5f);
        drawBigText("BALL COLOR",     -15, 1.5f);
    } else {
        drawBigText("PADDLE COLOR",   -15, 8.5f);
        drawBigText("BALL COLOR ?", -15, 1.5f);
    }

    // Paddle Colors
    for (int i = 0; i < 6; i++) {
        float x = -12.0f + i * 4.0f;

        glColor3fv(paddleColors[i]);
        glRectf(x - 2.0f, 6.5f, x + 2.0f, 8.0f);

        if (i == paddleColor) {
            glColor3f(1,1,1);
            glLineWidth(4);
            glBegin(GL_LINE_LOOP);
            glVertex2f(x - 2.3f, 6.2f); glVertex2f(x + 2.3f, 6.2f);
            glVertex2f(x + 2.3f, 8.3f); glVertex2f(x - 2.3f, 8.3f);
            glEnd();
        }
    }

    // Ball Colors
    for (int i = 0; i < 6; i++) {
        float x = -12.0f + i * 4.0f;

        glColor3fv(brickColors[i]);
        glPushMatrix();
        glTranslatef(x, -1.0f, 0);
        glutSolidSphere(1.3f, 24, 24);
        glPopMatrix();

        if (i == ballColor) {
            glColor3f(1,1,1);
            glLineWidth(4);
            glBegin(GL_LINE_LOOP);
            glVertex2f(x - 1.7f, -2.7f); glVertex2f(x + 1.7f, -2.7f);
            glVertex2f(x + 1.7f,  0.7f); glVertex2f(x - 1.7f,  0.7f);
            glEnd();
        }
    }
    drawMediumText("Click a color or use arrows", -10, -5);
    drawMediumText("Click row name to switch", -10, -7);

    drawGlowButton("BACK", -5, -12, 10, 3);
}

void drawMenu() {
    drawAnimatedBrickWall();
    
    // Dark overlay
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(-20, -15);
    glVertex2f(20, -15);
    glVertex2f(20, 15);
    glVertex2f(-20, 15);
    glEnd();

    glColor3f(0.4f, 0.8f, 1.0f);
    drawHugeText("BRICK BREAKER", -16, 10);

    drawBigText("Select Difficulty:", -10, 3, 0.9f, 0.9f, 1.0f);

    for (int i = 0; i < 3; i++) {
        drawGlowButton(levelNames[i], -10, 2 - i*4.2f, 20, 3.5f, level == i);
    }

	drawGlowButton("BACK", -5, -10, 10, 3);
}

void drawHeart(float cx, float cy, bool alive) {
    glColor3f(alive ? 1.0f : 0.35f,
              alive ? 0.2f : 0.35f,
              alive ? 0.3f : 0.35f);

    // Heart
    glPushMatrix();
    glTranslatef(cx, cy, 0);

    // Left half
    glPushMatrix();
    glTranslatef(-0.4f, 0.3f, 0);
    glutSolidSphere(0.5f, 16, 16);
    glPopMatrix();

    // Right half
    glPushMatrix();
    glTranslatef(0.4f, 0.3f, 0);
    glutSolidSphere(0.5f, 16, 16);
    glPopMatrix();

    // Pointy bottom
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.85f, 0.0f);
    glVertex2f( 0.85f, 0.0f);
    glVertex2f( 0.0f, -0.9f);
    glEnd();

    glPopMatrix();
}

void resetGame() {
    lives = 3; score = 0;
    paddleX = ballX = 0;
    ballY = -12.0f;
    ballDirX = ballDirY = 0;
    ballLaunched = false;
	gameStart = false;
    timeLeft = levelTimes[level];
    timerRunning = true;
    showTimeUp = false;
    currentState = PLAYING;
    confetti.clear();
	particles.clear();

    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            bricks[i][j] = true;
}

bool allBricksGone() {
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            if (bricks[i][j]) return false;
    return true;
}

void generateParticles(float cx, float cy, float r, float g, float b) {
    for (int i = 0; i < 18; i++) {  
        Particle p;
        p.x = cx;
        p.y = cy;
        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = 0.3f + (rand() % 100) / 200.0f;
        p.dirX = cosf(angle) * speed;
        p.dirY = sinf(angle) * speed;
        p.life = 1.0f;
        p.r = r; p.g = g; p.b = b;
        particles.push_back(p);
    }
}

void applyShake(float power) {
    shakeTimer = 0.2f;        // shake duration
    shakeMagnitude = power;    // how strong
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    if (currentState == INITIAL_MENU) {
        drawInitialMenu();
        glutPostRedisplay(); 
    }
    else if (currentState == HOW_TO_PLAY) {
        drawHowToPlay();
    }
    else if (currentState == SETTINGS) {
        drawSettings();
    }
    else if (currentState == MENU) {
        drawMenu(); 
    }
	
    else if (currentState == GAME_OVER || currentState == WIN) {
		bool isWin = (currentState == WIN);

		// Background
		drawGradient(isWin ? 0.05f : 0.25f, isWin ? 0.30f : 0.05f, isWin ? 0.15f : 0.05f,
					isWin ? 0.02f : 0.15f, isWin ? 0.12f : 0.02f, isWin ? 0.08f : 0.08f);

		// Title
		glColor3f(isWin ? 0.9f : 1.0f, isWin ? 1.0f : 0.4f, isWin ? 0.5f : 0.2f);
		drawHugeText(isWin ? "YOU WIN!" : "GAME OVER", -7, 9);

		// Score
		char buf[64];
		sprintf(buf, "FINAL SCORE: %d", score);
		drawBigText(buf, -7, 4, 1.0f, 1.0f, 0.8f);

		if (!isWin && showTimeUp) {
			timeUpY -= 0.35f;
			if (timeUpY < 3.5f) timeUpY = 3.5f;
			drawHugeText("TIME'S UP!", -12, timeUpY, 1.0f, 0.9f, 0.3f);
		}

		// CONFETTI
		if (isWin) {
			static float time = 0;
			time += 0.016f;  // runs every frame

			if (confetti.empty()) {
				for (int i = 0; i < 300; i++)
					confetti.push_back({ -19 + (rand()%380)/10.0f, 20 + rand()%10 });
			}

			// Update + draw in one loop
			float t = time * 3;
			for (auto& c : confetti) {
				c.second -= 0.1f + 0.05f * sinf(t + c.first);
				if (c.second < -20) {
					c.second += 45;
					c.first = -19 + (rand()%380)/10.0f;
				}

				// Rainbow color
				float hue = fmodf(c.first * 0.1f + t, 6.0f);
				int i = (int)hue; float f = hue - i;
				float r = (i==0||i==1||i==5)?1:(i==4?f:0);
				float g = (i==1||i==2||i==3)?1:(i==0?f:(i==5?1-f:0));
				float b = (i==3||i==4||i==5)?1:(i==2?f:0);
				glColor3f(r, g, b);

				glRectf(c.first - 0.4f, c.second, c.first + 0.4f, c.second + 1.0f);
			}
		}

		// Buttons
		drawGlowButton("PLAY AGAIN", -7.5f, -3.0f, 15.0f, 3.2f);
		drawGlowButton("MAIN MENU",  -7.5f, -7.5f, 15.0f, 3.2f);
	}
    else {
        glClearColor(0.0f, 0.0f, 0.08f, 1);
        glClear(GL_COLOR_BUFFER_BIT);

		// APPLY SCREEN SHAKE
		glPushMatrix();
		if (shakeTimer > 0) {
			float intensity = shakeMagnitude * (shakeTimer / 0.25f);  // fade out
			float offsetX = ((rand() % 100) - 50) / 50.0f * intensity;
			float offsetY = ((rand() % 100) - 50) / 50.0f * intensity;
			glTranslatef(offsetX, offsetY, 0);
		}

        // Bricks - alternating colors
        for (int i = 0; i < ROWS; i++) {
            for (int j = 0; j < COLS; j++) {
                if (bricks[i][j]) {
                    glColor3fv(brickColors[(i+j)%6]);
                    float x = -18 + j * brickWidth;
                    float y = 12 - i * brickHeight;
                    glRectf(x, y, x + brickWidth - 0.2f, y + brickHeight - 0.2f);
                }
            }
        }

        // SPACESHIP PADDLE
        glColor3fv(paddleColors[paddleColor]);

        // Main body — trapezoid
        glBegin(GL_QUADS);
        glVertex2f(paddleX - paddleWidth * 0.85f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.85f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.65f, -13.5f);
        glVertex2f(paddleX - paddleWidth * 0.65f, -13.5f);
        glEnd();

        // Left wing
        glPushMatrix();
        glTranslatef(paddleX - paddleWidth * 0.95f, -14.0f, 0);
        glutSolidSphere(paddleWidth * 0.28f, 20, 20);  
        glPopMatrix();

        // Right wing
        glPushMatrix();
        glTranslatef(paddleX + paddleWidth * 0.95f, -14.0f, 0);
        glutSolidSphere(paddleWidth * 0.28f, 20, 20);
        glPopMatrix();

        // Thrusters
        glBegin(GL_TRIANGLES);
        // Left thruster
        glVertex2f(paddleX - paddleWidth * 0.45f, -14.5f);
        glVertex2f(paddleX - paddleWidth * 0.20f, -14.5f);
        glVertex2f(paddleX - paddleWidth * 0.325f, -14.9f);  
        // Right thruster
        glVertex2f(paddleX + paddleWidth * 0.20f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.45f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.325f, -14.9f);
        glEnd();

        // Thruster flame
        glColor3f(1.0f, 0.5f, 0.1f);
        glBegin(GL_TRIANGLES);
        glVertex2f(paddleX - paddleWidth * 0.32f, -14.5f);
        glVertex2f(paddleX - paddleWidth * 0.25f, -14.5f);
        glVertex2f(paddleX - paddleWidth * 0.285f, -14.85f); 

        glVertex2f(paddleX + paddleWidth * 0.25f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.32f, -14.5f);
        glVertex2f(paddleX + paddleWidth * 0.285f, -14.85f);
        glEnd();

        // Cockpit
        glColor3f(0.4f, 0.8f, 1.0f);
        glPushMatrix();
        glTranslatef(paddleX, -13.6f, 0);
        glutSolidSphere(0.55f, 16, 16);
        glPopMatrix();

        // Ball
        glColor3fv(brickColors[ballColor]);
        glPushMatrix();
        glTranslatef(ballLaunched ? ballX : paddleX, ballY, 0);
        glutSolidSphere(0.8f, 20, 20);
        glPopMatrix();

		glPopMatrix(); 

		// Particles
		glPointSize(4.5f);
		glBegin(GL_POINTS);
		for (const auto& p : particles) {
			glColor4f(p.r, p.g, p.b, p.life);
			glVertex2f(p.x, p.y);
		}
		glEnd();

        // HUD: Level + Time + Score + 3 Hearts
        char hud[128];
        int m = (int)timeLeft / 60, s = (int)timeLeft % 60;
        sprintf(hud, "%s    TIME: %02d:%02d    SCORE: %d", 
                levelNames[level], m, s, score);
        drawMediumText(hud, -19.5f, 13.5f);

        // Draw lives
        float heartX = 13.0f;
        float heartY = 14.0;
        for (int i = 0; i < 3; i++) {
            bool alive = (i < lives);  
            drawHeart(heartX + i * 2.2f, heartY, alive);
        }

        if (timeLeft <= 10) {
            glColor3f((int)timeLeft%2 ? 1 : 0, (int)timeLeft%2 ? 0 : 1, 0);
            drawHugeText("HURRY UP!", -13, 6);
        }

        if (!ballLaunched) {
            if (!gameStart) {
        		drawBigText("PRESS SPACE TO LAUNCH", -11, -2.5f);
			}
    }

        if (currentState == PAUSED) {
			// Dark overlay
			glColor4f(0, 0, 0, 0.75f);
			glBegin(GL_QUADS);
			glVertex2f(-20, -15); glVertex2f(20, -15);
			glVertex2f(20, 15);   glVertex2f(-20, 15);
			glEnd();

			glColor3f(1.0f, 0.9f, 0.3f);
			drawHugeText("PAUSED", -3, 5);

			drawGlowButton("RESUME", -5, -2, 12, 3.5f, true);

			drawMediumText("Click button or press P", -6, -6, 0.8f, 0.8f, 1.0f);
		}
    }
	if (currentState == WIN) glutPostRedisplay();
    glutSwapBuffers();
}

void timer(int i = 0) {
    if (currentState == PLAYING && gameStart && timerRunning) {
        timeLeft--;
        
        if (timeLeft <= 0) {
            timeLeft = 0;
            currentState = GAME_OVER;
            showTimeUp = true;
            timeUpY = 20;
            timerRunning = false;
            glutPostRedisplay();
        }
        glutPostRedisplay();  // Update display to show new time
    }
        glutTimerFunc(1000, timer, 0);
    
}

void idle() {
	// Animation variables for brick wall
    menuBrickHue += 0.003f;
    if (menuBrickHue > 6.0f) menuBrickHue = 0.0f;
    
    menuBrickOffset += 0.02f;
    if (menuBrickOffset > 6.28f) menuBrickOffset = 0.0f;

	if (shakeTimer > 0) {
        shakeTimer -= 0.04f;
        if (shakeTimer < 0) shakeTimer = 0;
    }

    // Update particles
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].dirX;
        particles[i].y += particles[i].dirY;
        particles[i].dirY -= 0.008f;     // gravity
        particles[i].life -= 0.02f;      // fade out
        if (particles[i].life <= 0) {
            particles.erase(particles.begin() + i);
        } else {
            ++i;
        }
    }

	if (currentState == MENU) {
        glutPostRedisplay();
    }

    if (currentState != PLAYING || !ballLaunched || !gameStart) return;

    float speed = 0.014f + level * 0.02f;
    ballX += ballDirX * speed;
    ballY += ballDirY * speed;

    if (ballX < -19 || ballX > 19) ballDirX = -ballDirX;
    if (ballY > 14) ballDirY = -ballDirY;

    // Paddle hit
    if (ballY < -13 && ballY > -14.5f && ballX > paddleX - paddleWidth -1 && ballX < paddleX + paddleWidth +1) {
        ballDirY = fabs(ballDirY) + 0.2f;
        float hit = (ballX - paddleX) / paddleWidth;
        ballDirX = hit * 4.0f;
    }

    // Brick collision
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (!bricks[i][j]) continue;
            float bx = -18 + j*brickWidth + brickWidth/2;
            float by = 12 - i*brickHeight + brickHeight/2;
            if (fabs(ballX - bx) < brickWidth/2 + 0.8f && fabs(ballY - by) < brickHeight/2 + 0.8f) {
                bricks[i][j] = false;
                score += 10;
				applyShake(1.0f);
				float r = brickColors[(i+j)%6][0];
				float g = brickColors[(i+j)%6][1];
				float b = brickColors[(i+j)%6][2];
				generateParticles(bx, by, r, g, b);
                ballDirY = -ballDirY;
                goto Next_Frame;
            }
        }
    }

Next_Frame:
    if (ballY < -16) {
        lives--;
		confetti.clear();
		particles.clear();
        if (lives <= 0) {
			currentState = GAME_OVER;
			applyShake(3.0f);
		}
        else {
            ballLaunched = false;
            ballX = paddleX;
            ballY = -12.0f;
            ballDirX = ballDirY = 0;
        }
    }

    if (allBricksGone()) {
        currentState = WIN;
        if (confetti.empty()) {
            for (int i = 0; i < 300; i++)
                confetti.push_back({(rand()%40)-20.0f, (rand()%30)+10.0f});
        }
    }
    glutPostRedisplay();
}

void keyboard(unsigned char key, int, int) {
	if (currentState == INITIAL_MENU && (key == '\r' || key == '\n')) {
        currentState = MENU;
    }
    if (key == 'q' || key == 27) exit(0);
    if (key == 'p' || key == 'P') {
        if (currentState == PLAYING) { 
            currentState = PAUSED; 
            timerRunning = false; 
        }
        else if (currentState == PAUSED) { 
            currentState = PLAYING; 
            timerRunning = true; 
        }
    }
    if (currentState == PLAYING && key == ' ' && !ballLaunched) {
        ballLaunched = true;
        ballDirX = ((rand()%200)/100.0f - 1.0f);
        ballDirY = 3.2f + level * 0.3f;
		gameStart = true;
    }
    if (currentState == MENU) {
        if (key >= '1' && key <= '3') { 
            level = key - '1'; 
            resetGame(); 
        }
        if (key == '\r' || key == '\n') { 
            resetGame(); 
        }
    }
	// Settings menu color selection
    if (currentState == SETTINGS) {
        if (key == 27) {  // ESC key
            currentState = INITIAL_MENU;
        }
    }
}

void special(int key, int x, int y) {
    if (currentState == MENU) {
        if (key == GLUT_KEY_UP)   level = (level + 2) % 3;
        if (key == GLUT_KEY_DOWN) level = (level + 1) % 3;
        glutPostRedisplay();
        return;
    }

                if (currentState == SETTINGS) {
			if (key == GLUT_KEY_LEFT) {
				if (selectedSetting == 0)
					paddleColor = (paddleColor + 5) % 6;
				else
					ballColor = (ballColor + 5) % 6;
			}
			if (key == GLUT_KEY_RIGHT) {
				if (selectedSetting == 0)
					paddleColor = (paddleColor + 1) % 6;
				else
					ballColor = (ballColor + 1) % 6;
			}
            glutPostRedisplay();
            return;
    }

    if (currentState != PLAYING) return;

    float paddleMoveSpeed = 0.5f;
    if (key == GLUT_KEY_LEFT)  paddleX -= paddleMoveSpeed;
    if (key == GLUT_KEY_RIGHT) paddleX += paddleMoveSpeed;

    if (paddleX < -15.0f) paddleX = -15.0f;
    if (paddleX >  15.0f) paddleX =  15.0f;
    if (!ballLaunched) ballX = paddleX;

    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    float mx = (x - 450.0f) / 22.5f;
    float my = (350.0f - y) / 22.5f;

    if (currentState == INITIAL_MENU) {
        if (my > 1.5f && my < 4.5f) currentState = MENU;           // START
        if (my > -3.5f && my < -1.0f) currentState = HOW_TO_PLAY; // HOW TO PLAY
        if (my > -8.0f && my < -5.5f) currentState = SETTINGS;    // SETTINGS
    }
        else if (currentState == HOW_TO_PLAY || currentState == SETTINGS) {
        // BACK button
        if (my > -12 && my < -9) {
            currentState = INITIAL_MENU;
        }

        else if (currentState == SETTINGS) {
            // Switch focus by clicking row labels
            if (my > 8.0f && my < 9.5f) selectedSetting = 0;  // paddle
            if (my > 1.0f && my < 2.5f) selectedSetting = 1;  // ball

            // Click any color
            for (int i = 0; i < 6; i++) {
                float cx = -12.0f + i * 4.0f;
                if (my > 6.0f && my < 8.5f && mx > cx - 2.5f && mx < cx + 2.5f) {
                    paddleColor = i;
                    selectedSetting = 0;
                }
                if (my > -3.0f && my < 1.0f && mx > cx - 2.0f && mx < cx + 2.0f) {
                    ballColor = i;
                    selectedSetting = 1;
                }
            }
            glutPostRedisplay();
        }
    }

    else if (currentState == MENU) {
        // Difficulty buttons
        for (int i = 0; i < 3; i++) {
            float btnY = 2 - i*4.2f;
            if (my > btnY - 1.75f && my < btnY + 1.75f) {
                level = i;
                resetGame();
                return;
            }
        }
        // BACK button
        if (my > -11.5f && my < -8.5f) {
            currentState = INITIAL_MENU;
            glutPostRedisplay(); 
        }
    }
    else if (currentState == PAUSED) {
        if (my > -3 && my < -0.2f) {
            currentState = PLAYING;
            timerRunning = true;
        }
    }
    else if (currentState == GAME_OVER || currentState == WIN) {
        if (my > -4 && my < -0.8f) resetGame();
        if (my > -8.5f && my < -5.3f) currentState = INITIAL_MENU;  // Back to splash!
    }
}

void motion(int x, int) {
    if (currentState == PLAYING) {
        paddleX = (x - 450.0f) / 30.0f;
        if (paddleX < -15) paddleX = -15;
        if (paddleX > 15) paddleX = 15;
        if (!ballLaunched) ballX = paddleX;
        glutPostRedisplay();
    }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-20, 20, -15, 15);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(900, 700);
    glutCreateWindow("BRICK BREAKER");
	glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutPassiveMotionFunc(motion);
    srand(time(NULL));
    glutTimerFunc(1000, timer, 0);
    glutMainLoop();
    return 0;
}
