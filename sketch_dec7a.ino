/*
  ESP32 Game Console - 24 games in one file
  OLED 128x64 + Joystick
  
  Controls:
  - In menu: joystick up/down, button - select game
  - In game: joystick - control, button - action
  - Hold button 2 sec: exit to menu
  - Double click button: restart game
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Joystick pins
#define JOYSTICK_X 34
#define JOYSTICK_Y 35
#define JOYSTICK_BTN 32

// Constants
#define LONG_PRESS 2000
#define DOUBLE_CLICK_MAX 400
#define MENU_ITEMS 24

// Game variables declarations (added here)
int grid2048[4][4] = {0};
int score2048 = 0;
int blocksGrid[8][16] = {0};
int blocksScore = 0;

// Global variables
int gameState = 0; // 0=menu, 1-24=games
int menuPos = 0;
unsigned long btnPressTime = 0;
unsigned long btnReleaseTime = 0;
bool btnPressed = false;
int clickCount = 0;
bool inGameFlag = false;

// Game names
const char* gameNames[] = {
  "1. Snake",
  "2. Tetris", 
  "3. Flappy Bird",
  "4. Pong",
  "5. Space Invaders",
  "6. Runner",
  "7. Maze",
  "8. 15 Puzzle",
  "9. Arkanoid",
  "10. Racing",
  "11. Memory",
  "12. Tic-Tac-Toe",
  "13. Breakout",
  "14. Asteroids",
  "15. Platformer",
  "16. Fishing",
  "17. Zombie Defense",
  "18. Shooter",
  "19. 2048",
  "20. Dino",
  "21. Reaction",
  "22. Slots",
  "23. Blocks",
  "24. Space War"
};

void setup() {
  Serial.begin(115200);
  
  // Display initialization
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED error");
    while(true);
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  
  // Pin setup
  pinMode(JOYSTICK_BTN, INPUT_PULLUP);
  pinMode(JOYSTICK_X, INPUT);
  pinMode(JOYSTICK_Y, INPUT);
  
  // Welcome screen
  display.setTextSize(2);
  display.setCursor(20, 10);
  display.print("GAMEBOX");
  display.setTextSize(1);
  display.setCursor(15, 40);
  display.print("24 games in one!");
  display.display();
  delay(2000);
}

void loop() {
  handleInput();
  
  if(gameState == 0) {
    drawMenu();
  } else {
    runGame();
  }
}

void handleInput() {
  bool btn = digitalRead(JOYSTICK_BTN) == LOW;
  unsigned long now = millis();
  
  // Button press
  if(btn && !btnPressed) {
    btnPressed = true;
    btnPressTime = now;
  }
  
  // Button release
  if(!btn && btnPressed) {
    btnPressed = false;
    btnReleaseTime = now;
    unsigned long pressDuration = btnReleaseTime - btnPressTime;
    
    // Short press - click
    if(pressDuration < 500) {
      clickCount++;
      
      // Double click within 400ms
      if(clickCount == 2 && (btnReleaseTime - btnPressTime) < DOUBLE_CLICK_MAX) {
        if(gameState > 0) {
          inGameFlag = false; // Restart game
        }
        clickCount = 0;
        return;
      }
    }
  }
  
  // Single click processing
  if(clickCount == 1 && (now - btnReleaseTime) > DOUBLE_CLICK_MAX) {
    // Single click - select game or action in game
    if(gameState == 0) {
      // In menu - select game
      gameState = menuPos + 1;
      inGameFlag = false;
    }
    clickCount = 0;
  }
  
  // Long press processing
  if(btnPressed && (now - btnPressTime) > LONG_PRESS) {
    if(gameState > 0) {
      gameState = 0; // Exit to menu
      inGameFlag = false;
    }
    btnPressed = false;
    clickCount = 0;
  }
  
  // Menu navigation with joystick
  if(gameState == 0) {
    int dir = getJoystickDir();
    static unsigned long lastNav = 0;
    
    if(now - lastNav > 200) {
      if(dir == 1) { // Up
        menuPos--;
        if(menuPos < 0) menuPos = MENU_ITEMS - 1;
        lastNav = now;
      } 
      else if(dir == 3) { // Down
        menuPos++;
        if(menuPos >= MENU_ITEMS) menuPos = 0;
        lastNav = now;
      }
    }
  }
}

void drawMenu() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(40, 0);
  display.print("MENU");
  
  display.setTextSize(1);
  display.drawLine(0, 16, 128, 16, WHITE);
  
  // Show 5 menu items
  int start = max(0, min(menuPos - 2, MENU_ITEMS - 5));
  for(int i = 0; i < 5; i++) {
    int idx = start + i;
    if(idx >= MENU_ITEMS) break;
    
    int y = 18 + i * 9;
    
    if(idx == menuPos) {
      display.fillRect(0, y-1, 128, 9, WHITE);
      display.setTextColor(BLACK);
    } else {
      display.setTextColor(WHITE);
    }
    
    display.setCursor(2, y);
    display.print(gameNames[idx]);
    if(idx == menuPos) display.setTextColor(WHITE);
  }
  
  // Instructions
  display.setCursor(0, 56);
  display.print("Btn:select Hold:exit 2x:restart");
  display.display();
}

int getJoystickDir() {
  int x = analogRead(JOYSTICK_X);
  int y = analogRead(JOYSTICK_Y);
  int dead = 500;
  int mid = 2048;
  
  if(x < mid - dead) return 4; // Left
  if(x > mid + dead) return 2; // Right
  if(y < mid - dead) return 1; // Up
  if(y > mid + dead) return 3; // Down
  return 0;
}

// ==================== HELPER FUNCTIONS ====================
void rotate2048Board() {
  int temp[4][4];
  for(int y=0; y<4; y++)
    for(int x=0; x<4; x++)
      temp[x][3-y] = grid2048[y][x];
      
  memcpy(grid2048, temp, sizeof(grid2048));
}

bool is2048GameOver() {
  for(int y=0; y<4; y++)
    for(int x=0; x<4; x++)
      if(grid2048[y][x]==0) return false;
      
  for(int y=0; y<4; y++)
    for(int x=0; x<3; x++)
      if(grid2048[y][x]==grid2048[y][x+1]) return false;
      
  for(int x=0; x<4; x++)
    for(int y=0; y<3; y++)
      if(grid2048[y][x]==grid2048[y+1][x]) return false;
      
  return true;
}

void addRandom2048Tile() {
  int empty = 0;
  for(int y=0; y<4; y++)
    for(int x=0; x<4; x++)
      if(grid2048[y][x]==0) empty++;
      
  if(empty==0) return;
  
  int pos = random(empty);
  int val = (random(10)==0)?4:2;
  
  for(int y=0; y<4; y++) {
    for(int x=0; x<4; x++) {
      if(grid2048[y][x]==0) {
        if(pos==0) {
          grid2048[y][x] = val;
          return;
        }
        pos--;
      }
    }
  }
}

bool move2048Left() {
  bool moved = false;
  for(int y=0; y<4; y++) {
    int pos = 0;
    for(int x=0; x<4; x++) {
      if(grid2048[y][x]!=0) {
        grid2048[y][pos] = grid2048[y][x];
        if(pos!=x) {
          grid2048[y][x]=0;
          moved=true;
        }
        pos++;
      }
    }
    for(int x=0; x<3; x++) {
      if(grid2048[y][x]==grid2048[y][x+1] && grid2048[y][x]!=0) {
        grid2048[y][x] *= 2;
        score2048 += grid2048[y][x];
        grid2048[y][x+1]=0;
        moved=true;
        for(int i=x+1; i<3; i++) {
          grid2048[y][i] = grid2048[y][i+1];
        }
        grid2048[y][3]=0;
      }
    }
  }
  return moved;
}

bool move2048Right() {
  rotate2048Board();
  rotate2048Board();
  bool moved = move2048Left();
  rotate2048Board();
  rotate2048Board();
  return moved;
}

bool move2048Up() {
  rotate2048Board();
  rotate2048Board();
  rotate2048Board();
  bool moved = move2048Left();
  rotate2048Board();
  return moved;
}

bool move2048Down() {
  rotate2048Board();
  bool moved = move2048Left();
  rotate2048Board();
  rotate2048Board();
  rotate2048Board();
  return moved;
}

void checkBlocksGame() {
  bool changed;
  do {
    changed = false;
    
    for(int y=0; y<8; y++) {
      for(int x=0; x<14; x++) {
        if(blocksGrid[y][x] > 0 &&
           blocksGrid[y][x] == blocksGrid[y][x+1] &&
           blocksGrid[y][x] == blocksGrid[y][x+2]) {
          blocksScore += 30;
          blocksGrid[y][x] = blocksGrid[y][x+1] = blocksGrid[y][x+2] = 0;
          changed = true;
        }
      }
    }
    
    for(int x=0; x<16; x++) {
      for(int y=0; y<6; y++) {
        if(blocksGrid[y][x] > 0 &&
           blocksGrid[y][x] == blocksGrid[y+1][x] &&
           blocksGrid[y][x] == blocksGrid[y+2][x]) {
          blocksScore += 30;
          blocksGrid[y][x] = blocksGrid[y+1][x] = blocksGrid[y+2][x] = 0;
          changed = true;
        }
      }
    }
    
    for(int x=0; x<16; x++) {
      for(int y=7; y>0; y--) {
        if(blocksGrid[y][x] == 0 && blocksGrid[y-1][x] > 0) {
          blocksGrid[y][x] = blocksGrid[y-1][x];
          blocksGrid[y-1][x] = 0;
          changed = true;
        }
      }
    }
  } while(changed);
}

// ==================== GAME 1: SNAKE ====================
int snakeX[50], snakeY[50];
int snakeLen = 3;
int snakeDir = 2;
int foodX, foodY;
unsigned long snakeTimer = 0;
int snakeSpeed = 200;
int snakeScore = 0;

void snakeGame() {
  if(!inGameFlag) {
    snakeLen = 3;
    snakeDir = 2;
    snakeScore = 0;
    snakeSpeed = 200;
    for(int i=0; i<snakeLen; i++) {
      snakeX[i] = 5-i;
      snakeY[i] = 5;
    }
    foodX = random(2, 30);
    foodY = random(2, 14);
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir != 0 && dir != snakeDir) {
    if(!(dir==1 && snakeDir==3) && !(dir==3 && snakeDir==1) &&
       !(dir==2 && snakeDir==4) && !(dir==4 && snakeDir==2)) {
      snakeDir = dir;
    }
  }
  
  // Update
  if(millis() - snakeTimer > snakeSpeed) {
    for(int i=snakeLen-1; i>0; i--) {
      snakeX[i] = snakeX[i-1];
      snakeY[i] = snakeY[i-1];
    }
    
    switch(snakeDir) {
      case 1: snakeY[0]--; break;
      case 2: snakeX[0]++; break;
      case 3: snakeY[0]++; break;
      case 4: snakeX[0]--; break;
    }
    
    // Borders
    if(snakeX[0] < 0 || snakeX[0] >= 32 || snakeY[0] < 0 || snakeY[0] >= 16) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    // Self collision
    for(int i=1; i<snakeLen; i++) {
      if(snakeX[0]==snakeX[i] && snakeY[0]==snakeY[i]) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
    
    // Food
    if(snakeX[0]==foodX && snakeY[0]==foodY) {
      snakeLen++;
      snakeScore += 10;
      if(snakeSpeed > 50) snakeSpeed -= 5;
      foodX = random(0, 32);
      foodY = random(0, 16);
    }
    
    snakeTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  for(int i=0; i<snakeLen; i++) {
    display.fillRect(snakeX[i]*4, snakeY[i]*4, 3, 3, WHITE);
  }
  display.fillRect(foodX*4, foodY*4, 3, 3, WHITE);
  
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(snakeScore);
  display.setCursor(70,0);
  display.print("Len:");
  display.print(snakeLen);
  
  display.display();
}

// ==================== GAME 2: TETRIS ====================
int tetrisField[16][8] = {0};
int tetrisPiece[4][2];
int tetrisType = 0;
int tetrisRot = 0;
int tetrisX = 3, tetrisY = 0;
unsigned long tetrisTimer = 0;
int tetrisScore = 0;
const int tetrisShapes[7][4][2] = {
  {{0,0},{1,0},{0,1},{1,1}}, // O
  {{0,0},{1,0},{2,0},{3,0}}, // I
  {{0,0},{1,0},{2,0},{2,1}}, // L
  {{0,1},{1,1},{2,1},{2,0}}, // J
  {{0,0},{1,0},{1,1},{2,1}}, // S
  {{0,1},{1,1},{1,0},{2,0}}, // Z
  {{0,0},{1,0},{2,0},{1,1}}  // T
};

void tetrisGame() {
  if(!inGameFlag) {
    memset(tetrisField, 0, sizeof(tetrisField));
    tetrisScore = 0;
    tetrisNewPiece();
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  
  if(millis() - lastMove > 150) {
    if(dir == 4 && tetrisCheckMove(-1,0)) tetrisX--;
    if(dir == 2 && tetrisCheckMove(1,0)) tetrisX++;
    if(dir == 3 && tetrisCheckMove(0,1)) tetrisY++;
    if(dir == 1) { // Rotate
      tetrisRotate();
    }
    lastMove = millis();
  }
  
  // Auto fall
  if(millis() - tetrisTimer > 800 - min(tetrisScore, 500)) {
    if(tetrisCheckMove(0,1)) {
      tetrisY++;
    } else {
      tetrisPlacePiece();
      tetrisClearLines();
      tetrisNewPiece();
      if(!tetrisCheckMove(0,0)) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
    tetrisTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Field
  for(int y=0; y<16; y++) {
    for(int x=0; x<8; x++) {
      if(tetrisField[y][x]) {
        display.fillRect(x*8, y*4, 7, 3, WHITE);
      }
    }
  }
  
  // Current piece
  for(int i=0; i<4; i++) {
    int x = tetrisX + tetrisPiece[i][0];
    int y = tetrisY + tetrisPiece[i][1];
    display.fillRect(x*8, y*4, 7, 3, WHITE);
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(70, 0);
  display.print("Score:");
  display.print(tetrisScore);
  
  display.display();
}

void tetrisNewPiece() {
  tetrisType = random(0,7);
  tetrisRot = 0;
  tetrisX = 3;
  tetrisY = 0;
  for(int i=0; i<4; i++) {
    tetrisPiece[i][0] = tetrisShapes[tetrisType][i][0];
    tetrisPiece[i][1] = tetrisShapes[tetrisType][i][1];
  }
}

bool tetrisCheckMove(int dx, int dy) {
  for(int i=0; i<4; i++) {
    int x = tetrisX + tetrisPiece[i][0] + dx;
    int y = tetrisY + tetrisPiece[i][1] + dy;
    if(x<0 || x>=8 || y>=16 || (y>=0 && tetrisField[y][x])) return false;
  }
  return true;
}

void tetrisRotate() {
  int temp[4][2];
  for(int i=0; i<4; i++) {
    temp[i][0] = tetrisPiece[i][0];
    temp[i][1] = tetrisPiece[i][1];
  }
  
  for(int i=0; i<4; i++) {
    int x = temp[i][0];
    int y = temp[i][1];
    tetrisPiece[i][0] = -y;
    tetrisPiece[i][1] = x;
  }
  
  if(!tetrisCheckMove(0,0)) {
    for(int i=0; i<4; i++) {
      tetrisPiece[i][0] = temp[i][0];
      tetrisPiece[i][1] = temp[i][1];
    }
  }
}

void tetrisPlacePiece() {
  for(int i=0; i<4; i++) {
    int x = tetrisX + tetrisPiece[i][0];
    int y = tetrisY + tetrisPiece[i][1];
    if(y >= 0) tetrisField[y][x] = 1;
  }
}

void tetrisClearLines() {
  for(int y=15; y>=0; y--) {
    bool full = true;
    for(int x=0; x<8; x++) {
      if(!tetrisField[y][x]) full = false;
    }
    if(full) {
      tetrisScore += 100;
      for(int yy=y; yy>0; yy--) {
        for(int x=0; x<8; x++) {
          tetrisField[yy][x] = tetrisField[yy-1][x];
        }
      }
      y++;
    }
  }
}

// ==================== GAME 3: FLAPPY BIRD ====================
int birdY = 32;
int birdVel = 0;
int pipes[3][2] = {{40,20},{80,30},{120,25}};
int flappyScore = 0;
unsigned long flappyTimer = 0;

void flappyGame() {
  if(!inGameFlag) {
    birdY = 32;
    birdVel = 0;
    flappyScore = 0;
    pipes[0][0]=40; pipes[0][1]=20;
    pipes[1][0]=80; pipes[1][1]=30;
    pipes[2][0]=120; pipes[2][1]=25;
    inGameFlag = true;
  }
  
  // Jump on button press
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    birdVel = -4;
  }
  
  // Physics
  birdVel += 1;
  birdY += birdVel;
  
  if(birdY < 0) birdY = 0;
  if(birdY > 63) {
    inGameFlag = false;
    gameState = 0;
    return;
  }
  
  // Pipe movement
  if(millis() - flappyTimer > 50) {
    for(int i=0; i<3; i++) {
      pipes[i][0] -= 2;
      if(pipes[i][0] < -20) {
        pipes[i][0] = 128;
        pipes[i][1] = random(10, 40);
        flappyScore++;
      }
      
      // Collision
      if(pipes[i][0] < 15 && pipes[i][0] > -15) {
        if(birdY < pipes[i][1] || birdY > pipes[i][1] + 20) {
          inGameFlag = false;
          gameState = 0;
          return;
        }
      }
    }
    flappyTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Bird
  display.fillCircle(15, birdY, 3, WHITE);
  
  // Pipes
  for(int i=0; i<3; i++) {
    display.fillRect(pipes[i][0], 0, 15, pipes[i][1], WHITE);
    display.fillRect(pipes[i][0], pipes[i][1]+20, 15, 64-pipes[i][1]-20, WHITE);
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(50, 0);
  display.print("Score:");
  display.print(flappyScore);
  
  display.display();
}

// ==================== GAME 4: PONG ====================
int paddleY = 27;
int ballX = 64, ballY = 32;
int ballVX = 2, ballVY = 1;
int pongScore = 0;

void pongGame() {
  if(!inGameFlag) {
    paddleY = 27;
    ballX = 64; ballY = 32;
    ballVX = random(1,3); ballVY = random(-2,3);
    pongScore = 0;
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 1 && paddleY > 0) paddleY -= 3;
  if(dir == 3 && paddleY < 54) paddleY += 3;
  
  // Ball movement
  ballX += ballVX;
  ballY += ballVY;
  
  // Wall bounce
  if(ballY <= 0 || ballY >= 63) ballVY = -ballVY;
  
  // Paddle bounce
  if(ballX <= 5 && ballY >= paddleY && ballY <= paddleY+10) {
    ballVX = -ballVX;
    pongScore++;
    ballVY = random(-3, 4);
  }
  
  // Miss
  if(ballX < 0) {
    inGameFlag = false;
    gameState = 0;
    return;
  }
  
  // Right wall bounce
  if(ballX >= 127) ballVX = -ballVX;
  
  // Draw
  display.clearDisplay();
  
  // Paddle
  display.fillRect(0, paddleY, 3, 10, WHITE);
  
  // Ball
  display.fillCircle(ballX, ballY, 2, WHITE);
  
  // Score
  display.setTextSize(1);
  display.setCursor(50, 0);
  display.print("Score:");
  display.print(pongScore);
  
  display.display();
}

// ==================== GAME 5: SPACE INVADERS ====================
int shipX = 60;
int invaders[5][3];
int invBullets[3][2];
int invaderBullets[5][2];
int invaderScore = 0;
unsigned long invaderTimer = 0;
int invaderDir = 1;

void invadersGame() {
  if(!inGameFlag) {
    shipX = 60;
    invaderScore = 0;
    for(int i=0; i<5; i++) {
      invaders[i][0] = i*20+10;
      invaders[i][1] = i%2*10+10;
      invaders[i][2] = 1;
    }
    for(int i=0; i<3; i++) invBullets[i][0] = -10;
    for(int i=0; i<5; i++) invaderBullets[i][0] = -10;
    inGameFlag = true;
  }
  
  // Ship control
  int dir = getJoystickDir();
  if(dir == 4 && shipX > 0) shipX -= 2;
  if(dir == 2 && shipX < 120) shipX += 2;
  
  // Shoot
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    for(int i=0; i<3; i++) {
      if(invBullets[i][0] < 0) {
        invBullets[i][0] = shipX + 3;
        invBullets[i][1] = 60;
        break;
      }
    }
  }
  
  // Invader movement
  if(millis() - invaderTimer > 500) {
    bool changeDir = false;
    for(int i=0; i<5; i++) {
      if(invaders[i][2]) {
        invaders[i][0] += invaderDir;
        if(invaders[i][0] < 5 || invaders[i][0] > 120) changeDir = true;
      }
    }
    if(changeDir) {
      invaderDir = -invaderDir;
      for(int i=0; i<5; i++) {
        if(invaders[i][2]) invaders[i][1] += 5;
        if(invaders[i][1] > 55) {
          inGameFlag = false;
          gameState = 0;
          return;
        }
      }
    }
    
    // Invader shooting
    for(int i=0; i<5; i++) {
      if(invaders[i][2] && random(100) < 20) {
        for(int j=0; j<5; j++) {
          if(invaderBullets[j][0] < 0) {
            invaderBullets[j][0] = invaders[i][0] + 4;
            invaderBullets[j][1] = invaders[i][1] + 4;
            break;
          }
        }
      }
    }
    
    invaderTimer = millis();
  }
  
  // Player bullets
  for(int i=0; i<3; i++) {
    if(invBullets[i][0] >= 0) {
      invBullets[i][1] -= 3;
      if(invBullets[i][1] < 0) invBullets[i][0] = -10;
      
      // Hit check
      for(int j=0; j<5; j++) {
        if(invaders[j][2] && 
           abs(invBullets[i][0] - invaders[j][0]) < 8 &&
           abs(invBullets[i][1] - invaders[j][1]) < 8) {
          invaders[j][2] = 0;
          invBullets[i][0] = -10;
          invaderScore += 100;
        }
      }
    }
  }
  
  // Invader bullets
  for(int i=0; i<5; i++) {
    if(invaderBullets[i][0] >= 0) {
      invaderBullets[i][1] += 2;
      if(invaderBullets[i][1] > 64) invaderBullets[i][0] = -10;
      
      // Hit player
      if(abs(invaderBullets[i][0] - shipX) < 6 &&
         abs(invaderBullets[i][1] - 60) < 6) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
  }
  
  // Draw
  display.clearDisplay();
  
  // Player ship
  display.fillTriangle(shipX, 60, shipX+6, 60, shipX+3, 54, WHITE);
  
  // Invaders
  for(int i=0; i<5; i++) {
    if(invaders[i][2]) {
      if(i % 2 == 0) {
        display.fillRect(invaders[i][0], invaders[i][1], 8, 4, WHITE);
        display.fillRect(invaders[i][0]+2, invaders[i][1]+4, 4, 4, WHITE);
      } else {
        display.fillRect(invaders[i][0], invaders[i][1]+2, 8, 4, WHITE);
        display.fillRect(invaders[i][0]+2, invaders[i][1], 4, 2, WHITE);
        display.fillRect(invaders[i][0]+2, invaders[i][1]+6, 4, 2, WHITE);
      }
    }
  }
  
  // Bullets
  for(int i=0; i<3; i++) {
    if(invBullets[i][0] >= 0) {
      display.fillRect(invBullets[i][0], invBullets[i][1], 1, 3, WHITE);
    }
  }
  for(int i=0; i<5; i++) {
    if(invaderBullets[i][0] >= 0) {
      display.fillRect(invaderBullets[i][0], invaderBullets[i][1], 1, 3, WHITE);
    }
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(invaderScore);
  
  display.display();
}

// ==================== GAME 6: RUNNER ====================
int runnerX = 20;
int runnerY = 40;
int obstacles[3][2] = {{128,40},{170,45},{210,35}};
int runnerScore = 0;
unsigned long runnerTimer = 0;
bool runnerJump = false;
int jumpPower = 0;

void runnerGame() {
  if(!inGameFlag) {
    runnerX = 20;
    runnerY = 40;
    runnerScore = 0;
    obstacles[0][0]=128; obstacles[0][1]=40;
    obstacles[1][0]=170; obstacles[1][1]=45;
    obstacles[2][0]=210; obstacles[2][1]=35;
    inGameFlag = true;
  }
  
  // Jump
  if(digitalRead(JOYSTICK_BTN) == LOW && !runnerJump) {
    runnerJump = true;
    jumpPower = 10;
  }
  
  // Jump physics
  if(runnerJump) {
    runnerY -= jumpPower;
    jumpPower -= 1;
    if(runnerY >= 40) {
      runnerY = 40;
      runnerJump = false;
    }
  }
  
  // Obstacle movement
  if(millis() - runnerTimer > 20) {
    for(int i=0; i<3; i++) {
      obstacles[i][0] -= 3;
      if(obstacles[i][0] < -10) {
        obstacles[i][0] = 128 + random(0,50);
        obstacles[i][1] = 40 + random(-10,10);
        runnerScore++;
      }
      
      // Collision
      if(obstacles[i][0] < runnerX+5 && obstacles[i][0] > runnerX-5 &&
         abs(runnerY - obstacles[i][1]) < 8) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
    runnerTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Player
  display.fillRect(runnerX, runnerY-10, 5, 10, WHITE);
  
  // Obstacles
  for(int i=0; i<3; i++) {
    display.fillRect(obstacles[i][0], obstacles[i][1]-5, 8, 5, WHITE);
  }
  
  // Ground
  display.drawLine(0, 40, 127, 40, WHITE);
  
  // Score
  display.setTextSize(1);
  display.setCursor(50, 0);
  display.print("Score:");
  display.print(runnerScore);
  
  display.display();
}

// ==================== GAME 7: MAZE ====================
uint8_t maze[8][16] = {
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,1,0,1,0,1,1,1,0,1,1,1,1,0,1},
  {1,0,1,0,0,0,0,0,1,0,0,0,0,0,0,1},
  {1,0,1,1,1,1,1,0,1,1,1,1,1,1,0,1},
  {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
  {1,0,1,1,1,0,1,1,1,1,1,1,1,1,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};
int playerX = 1, playerY = 1;
int exitX = 14, exitY = 6;

void mazeGame() {
  if(!inGameFlag) {
    playerX = 1; playerY = 1;
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  
  if(millis() - lastMove > 150) {
    int newX = playerX, newY = playerY;
    
    if(dir == 1) newY--;
    if(dir == 2) newX++;
    if(dir == 3) newY++;
    if(dir == 4) newX--;
    
    if(maze[newY][newX] == 0) {
      playerX = newX;
      playerY = newY;
    }
    
    // Exit found
    if(playerX == exitX && playerY == exitY) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    lastMove = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Maze
  for(int y=0; y<8; y++) {
    for(int x=0; x<16; x++) {
      if(maze[y][x] == 1) {
        display.fillRect(x*8, y*8, 8, 8, WHITE);
      }
    }
  }
  
  // Player
  display.fillCircle(playerX*8+4, playerY*8+4, 3, WHITE);
  
  // Exit
  display.drawRect(exitX*8+2, exitY*8+2, 4, 4, WHITE);
  
  display.display();
}

// ==================== GAME 8: 15 PUZZLE ====================
int puzzle[4][4];
int emptyX = 3, emptyY = 3;

void puzzleGame() {
  if(!inGameFlag) {
    int nums = 1;
    for(int y=0; y<4; y++) {
      for(int x=0; x<4; x++) {
        puzzle[y][x] = nums++;
      }
    }
    puzzle[3][3] = 0;
    emptyX = 3; emptyY = 3;
    
    // Shuffle
    for(int i=0; i<1000; i++) {
      int dir = random(4);
      int newX = emptyX, newY = emptyY;
      
      if(dir==0 && newY>0) newY--;
      if(dir==1 && newX<3) newX++;
      if(dir==2 && newY<3) newY++;
      if(dir==3 && newX>0) newX--;
      
      puzzle[emptyY][emptyX] = puzzle[newY][newX];
      puzzle[newY][newX] = 0;
      emptyX = newX; emptyY = newY;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  
  if(millis() - lastMove > 200) {
    int moveX = emptyX, moveY = emptyY;
    
    if(dir == 1 && emptyY < 3) moveY++;
    if(dir == 2 && emptyX > 0) moveX--;
    if(dir == 3 && emptyY > 0) moveY--;
    if(dir == 4 && emptyX < 3) moveX++;
    
    if(moveX != emptyX || moveY != emptyY) {
      puzzle[emptyY][emptyX] = puzzle[moveY][moveX];
      puzzle[moveY][moveX] = 0;
      emptyX = moveX; emptyY = moveY;
    }
    
    // Win check
    bool win = true;
    int num = 1;
    for(int y=0; y<4; y++) {
      for(int x=0; x<4; x++) {
        if(y==3 && x==3) {
          if(puzzle[y][x] != 0) win = false;
        } else {
          if(puzzle[y][x] != num) win = false;
        }
        num++;
      }
    }
    
    if(win) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    lastMove = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  for(int y=0; y<4; y++) {
    for(int x=0; x<4; x++) {
      if(puzzle[y][x] != 0) {
        display.drawRect(x*32, y*16, 31, 15, WHITE);
        display.setTextSize(1);
        display.setCursor(x*32+10, y*16+4);
        display.print(puzzle[y][x]);
      }
    }
  }
  
  display.display();
}

// ==================== GAME 9: ARKANOID ====================
int arkanoidPad = 50;
int arkanoidBallX = 64, arkanoidBallY = 30;
int arkanoidBallVX = 2, arkanoidBallVY = 2;
int arkanoidBlocks[5][3];
int arkanoidLives = 3;
int arkanoidScore = 0;

void arkanoidGame() {
  if(!inGameFlag) {
    arkanoidPad = 50;
    arkanoidBallX = 64; arkanoidBallY = 30;
    arkanoidBallVX = random(1,3); arkanoidBallVY = 2;
    arkanoidLives = 3;
    arkanoidScore = 0;
    
    for(int i=0; i<5; i++) {
      arkanoidBlocks[i][0] = i*25+5;
      arkanoidBlocks[i][1] = 10;
      arkanoidBlocks[i][2] = 1;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && arkanoidPad > 0) arkanoidPad -= 3;
  if(dir == 2 && arkanoidPad < 100) arkanoidPad += 3;
  
  // Ball movement
  arkanoidBallX += arkanoidBallVX;
  arkanoidBallY += arkanoidBallVY;
  
  // Wall bounce
  if(arkanoidBallX <= 0 || arkanoidBallX >= 127) arkanoidBallVX = -arkanoidBallVX;
  if(arkanoidBallY <= 0) arkanoidBallVY = -arkanoidBallVY;
  
  // Paddle bounce
  if(arkanoidBallY >= 55 && arkanoidBallY <= 57 &&
     arkanoidBallX >= arkanoidPad && arkanoidBallX <= arkanoidPad+20) {
    arkanoidBallVY = -arkanoidBallVY;
    arkanoidBallVX = (arkanoidBallX - (arkanoidPad+10))/3;
  }
  
  // Block check
  for(int i=0; i<5; i++) {
    if(arkanoidBlocks[i][2] == 1 &&
       arkanoidBallX >= arkanoidBlocks[i][0] &&
       arkanoidBallX <= arkanoidBlocks[i][0]+20 &&
       arkanoidBallY >= arkanoidBlocks[i][1] &&
       arkanoidBallY <= arkanoidBlocks[i][1]+8) {
      arkanoidBlocks[i][2] = 0;
      arkanoidBallVY = -arkanoidBallVY;
      arkanoidScore += 50;
    }
  }
  
  // Ball loss
  if(arkanoidBallY > 64) {
    arkanoidLives--;
    if(arkanoidLives <= 0) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    arkanoidBallX = 64;
    arkanoidBallY = 30;
    arkanoidBallVX = random(1,3);
    arkanoidBallVY = 2;
  }
  
  // Draw
  display.clearDisplay();
  
  // Paddle
  display.fillRect(arkanoidPad, 55, 20, 3, WHITE);
  
  // Ball
  display.fillCircle(arkanoidBallX, arkanoidBallY, 2, WHITE);
  
  // Blocks
  for(int i=0; i<5; i++) {
    if(arkanoidBlocks[i][2] == 1) {
      display.fillRect(arkanoidBlocks[i][0], arkanoidBlocks[i][1], 20, 8, WHITE);
    }
  }
  
  // Score and lives
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(arkanoidScore);
  display.setCursor(70,0);
  display.print("Lives:");
  display.print(arkanoidLives);
  
  display.display();
}

// ==================== GAME 10: RACING ====================
int carX = 60;
int roadPos = 0;
int obstaclesR[3][2];
int raceScore = 0;
unsigned long raceTimer = 0;

void raceGame() {
  if(!inGameFlag) {
    carX = 60;
    roadPos = 0;
    raceScore = 0;
    
    for(int i=0; i<3; i++) {
      obstaclesR[i][0] = random(20, 100);
      obstaclesR[i][1] = -i*30-20;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && carX > 20) carX -= 3;
  if(dir == 2 && carX < 100) carX += 3;
  
  // Road movement
  roadPos += 2;
  if(roadPos >= 10) roadPos = 0;
  
  // Obstacle movement
  if(millis() - raceTimer > 50) {
    for(int i=0; i<3; i++) {
      obstaclesR[i][1] += 3;
      if(obstaclesR[i][1] > 64) {
        obstaclesR[i][0] = random(20, 100);
        obstaclesR[i][1] = -20;
        raceScore++;
      }
      
      // Collision
      if(abs(obstaclesR[i][0] - carX) < 10 &&
         abs(obstaclesR[i][1] - 50) < 10) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
    raceTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Road
  for(int i=0; i<8; i++) {
    display.fillRect(50, i*10-roadPos, 3, 5, WHITE);
    display.fillRect(75, i*10-roadPos, 3, 5, WHITE);
  }
  
  // Player car
  display.fillRect(carX, 50, 12, 8, WHITE);
  display.fillRect(carX+2, 45, 8, 5, WHITE);
  
  // Obstacles
  for(int i=0; i<3; i++) {
    display.fillRect(obstaclesR[i][0], obstaclesR[i][1], 10, 8, WHITE);
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(raceScore);
  
  display.display();
}

// ==================== GAME 11: MEMORY ====================
int memoryCards[8];
bool memoryRevealed[8];
int memorySelected = -1;
int memoryPairs = 0;
unsigned long memoryTimer = 0;
bool memoryWaiting = false;
int memoryCursor = 0;

void memoryGame() {
  if(!inGameFlag) {
    for(int i=0; i<8; i++) {
      memoryCards[i] = i/2;
      memoryRevealed[i] = false;
    }
    
    for(int i=0; i<100; i++) {
      int a = random(8);
      int b = random(8);
      int temp = memoryCards[a];
      memoryCards[a] = memoryCards[b];
      memoryCards[b] = temp;
    }
    
    memorySelected = -1;
    memoryPairs = 0;
    memoryWaiting = false;
    memoryCursor = 0;
    inGameFlag = true;
  }
  
  // Control and card selection
  if(!memoryWaiting) {
    int dir = getJoystickDir();
    static unsigned long lastMove = 0;
    
    if(millis() - lastMove > 200) {
      if(dir == 4 && memoryCursor > 0) memoryCursor--;
      if(dir == 2 && memoryCursor < 7) memoryCursor++;
      if(dir == 1 && memoryCursor > 3) memoryCursor -= 4;
      if(dir == 3 && memoryCursor < 4) memoryCursor += 4;
      lastMove = millis();
    }
    
    // Card selection
    if(digitalRead(JOYSTICK_BTN) == LOW && !memoryRevealed[memoryCursor]) {
      if(memorySelected == -1) {
        memorySelected = memoryCursor;
        memoryRevealed[memoryCursor] = true;
      } else if(memorySelected != memoryCursor) {
        memoryRevealed[memoryCursor] = true;
        memoryWaiting = true;
        memoryTimer = millis();
        
        // Match check
        if(memoryCards[memorySelected] == memoryCards[memoryCursor]) {
          memoryPairs++;
          memorySelected = -1;
        }
      }
    }
    
    // Cursor draw
    display.drawRect((memoryCursor%4)*32, (memoryCursor/4)*32, 31, 31, WHITE);
  } else {
    // Pause between moves
    if(millis() - memoryTimer > 1000) {
      if(memoryPairs < 4) {
        for(int i=0; i<8; i++) {
          if(memoryRevealed[i] && 
             (i == memorySelected || i == memoryCursor) &&
             memoryCards[memorySelected] != memoryCards[memoryCursor]) {
            memoryRevealed[i] = false;
          }
        }
        memorySelected = -1;
        memoryWaiting = false;
      } else {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
  }
  
  // Draw
  display.clearDisplay();
  
  for(int i=0; i<8; i++) {
    int x = (i%4)*32;
    int y = (i/4)*32;
    
    if(memoryRevealed[i]) {
      display.drawRect(x, y, 31, 31, WHITE);
      display.setTextSize(2);
      display.setCursor(x+10, y+8);
      display.print(memoryCards[i]);
    } else {
      display.fillRect(x, y, 31, 31, WHITE);
      display.drawRect(x+2, y+2, 27, 27, BLACK);
    }
  }
  
  display.display();
}

// ==================== GAME 12: TIC-TAC-TOE ====================
int tttBoard[3][3] = {0};
int tttTurn = 1;
int tttCursorX = 1, tttCursorY = 1;

void tictactoeGame() {
  if(!inGameFlag) {
    memset(tttBoard, 0, sizeof(tttBoard));
    tttTurn = 1;
    tttCursorX = 1; tttCursorY = 1;
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  
  if(millis() - lastMove > 200) {
    if(dir == 4 && tttCursorX > 0) tttCursorX--;
    if(dir == 2 && tttCursorX < 2) tttCursorX++;
    if(dir == 1 && tttCursorY > 0) tttCursorY--;
    if(dir == 3 && tttCursorY < 2) tttCursorY++;
    lastMove = millis();
  }
  
  // Move
  if(digitalRead(JOYSTICK_BTN) == LOW && tttBoard[tttCursorY][tttCursorX] == 0) {
    tttBoard[tttCursorY][tttCursorX] = tttTurn;
    
    // Win check
    if(checkTTTWin()) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    // Draw check
    bool draw = true;
    for(int y=0; y<3; y++) {
      for(int x=0; x<3; x++) {
        if(tttBoard[y][x] == 0) draw = false;
      }
    }
    if(draw) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    // Switch turn
    tttTurn = (tttTurn == 1) ? 2 : 1;
  }
  
  // Draw
  display.clearDisplay();
  
  // Grid
  for(int i=1; i<3; i++) {
    display.drawLine(i*42, 0, i*42, 63, WHITE);
    display.drawLine(0, i*21, 127, i*21, WHITE);
  }
  
  // Pieces
  for(int y=0; y<3; y++) {
    for(int x=0; x<3; x++) {
      int x1 = x*42 + 10;
      int y1 = y*21 + 3;
      
      if(tttBoard[y][x] == 1) {
        // X
        display.drawLine(x1, y1, x1+20, y1+15, WHITE);
        display.drawLine(x1+20, y1, x1, y1+15, WHITE);
      } else if(tttBoard[y][x] == 2) {
        // O
        display.drawCircle(x1+10, y1+7, 8, WHITE);
      }
    }
  }
  
  // Cursor
  display.drawRect(tttCursorX*42, tttCursorY*21, 41, 20, WHITE);
  
  // Turn indicator
  display.setTextSize(1);
  display.setCursor(90, 55);
  display.print("Turn:");
  display.print(tttTurn==1?"X":"O");
  
  display.display();
}

bool checkTTTWin() {
  for(int i=0; i<3; i++) {
    if(tttBoard[i][0] != 0 && 
       tttBoard[i][0] == tttBoard[i][1] && 
       tttBoard[i][1] == tttBoard[i][2]) return true;
       
    if(tttBoard[0][i] != 0 && 
       tttBoard[0][i] == tttBoard[1][i] && 
       tttBoard[1][i] == tttBoard[2][i]) return true;
  }
  
  if(tttBoard[0][0] != 0 && 
     tttBoard[0][0] == tttBoard[1][1] && 
     tttBoard[1][1] == tttBoard[2][2]) return true;
     
  if(tttBoard[0][2] != 0 && 
     tttBoard[0][2] == tttBoard[1][1] && 
     tttBoard[1][1] == tttBoard[2][0]) return true;
     
  return false;
}

// ==================== GAME 13: BREAKOUT ====================
int breakoutBallX = 64, breakoutBallY = 40;
int breakoutBallVX = 2, breakoutBallVY = 2;
int breakoutPad = 54;
int breakoutBlocks[6][3];
int breakoutScore = 0;
int breakoutLives = 3;

void breakoutGame() {
  if(!inGameFlag) {
    breakoutBallX = 64; breakoutBallY = 40;
    breakoutBallVX = random(1,3); breakoutBallVY = 2;
    breakoutPad = 54;
    breakoutScore = 0;
    breakoutLives = 3;
    
    for(int i=0; i<6; i++) {
      breakoutBlocks[i][0] = i*20+5;
      breakoutBlocks[i][1] = 10;
      breakoutBlocks[i][2] = 1;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && breakoutPad > 0) breakoutPad -= 3;
  if(dir == 2 && breakoutPad < 108) breakoutPad += 3;
  
  // Ball movement
  breakoutBallX += breakoutBallVX;
  breakoutBallY += breakoutBallVY;
  
  // Wall bounce
  if(breakoutBallX <= 0 || breakoutBallX >= 127) breakoutBallVX = -breakoutBallVX;
  if(breakoutBallY <= 0) breakoutBallVY = -breakoutBallVY;
  
  // Paddle bounce
  if(breakoutBallY >= 55 && breakoutBallY <= 57 &&
     breakoutBallX >= breakoutPad && breakoutBallX <= breakoutPad+15) {
    breakoutBallVY = -breakoutBallVY;
    breakoutBallVX = (breakoutBallX - (breakoutPad+7))/2;
  }
  
  // Block check
  for(int i=0; i<6; i++) {
    if(breakoutBlocks[i][2] == 1 &&
       breakoutBallX >= breakoutBlocks[i][0] &&
       breakoutBallX <= breakoutBlocks[i][0]+15 &&
       breakoutBallY >= breakoutBlocks[i][1] &&
       breakoutBallY <= breakoutBlocks[i][1]+8) {
      breakoutBlocks[i][2] = 0;
      breakoutBallVY = -breakoutBallVY;
      breakoutScore += 10;
    }
  }
  
  // Ball loss
  if(breakoutBallY > 64) {
    breakoutLives--;
    if(breakoutLives <= 0) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    breakoutBallX = 64;
    breakoutBallY = 40;
    breakoutBallVX = random(1,3);
    breakoutBallVY = 2;
  }
  
  // Draw
  display.clearDisplay();
  
  // Paddle
  display.fillRect(breakoutPad, 55, 15, 3, WHITE);
  
  // Ball
  display.fillCircle(breakoutBallX, breakoutBallY, 2, WHITE);
  
  // Blocks
  for(int i=0; i<6; i++) {
    if(breakoutBlocks[i][2] == 1) {
      display.fillRect(breakoutBlocks[i][0], breakoutBlocks[i][1], 15, 8, WHITE);
    }
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(breakoutScore);
  display.setCursor(70,0);
  display.print("Lives:");
  display.print(breakoutLives);
  
  display.display();
}

// ==================== GAME 14: ASTEROIDS ====================
int shipPos = 64;
float shipAngle = 0;
int asteroidsArr[5][4];
int astBullets[10][2];
int asteroidScore = 0;
unsigned long asteroidTimer = 0;

void asteroidsGame() {
  if(!inGameFlag) {
    shipPos = 64;
    shipAngle = 0;
    asteroidScore = 0;
    
    for(int i=0; i<5; i++) {
      asteroidsArr[i][0] = random(128);
      asteroidsArr[i][1] = random(64);
      asteroidsArr[i][2] = random(-2,3);
      asteroidsArr[i][3] = random(1,3);
    }
    
    for(int i=0; i<10; i++) astBullets[i][0] = -100;
    
    inGameFlag = true;
  }
  
  // Ship control
  int dir = getJoystickDir();
  if(dir == 4) shipAngle -= 0.2;
  if(dir == 2) shipAngle += 0.2;
  
  // Shoot
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    for(int i=0; i<10; i++) {
      if(astBullets[i][0] < 0) {
        astBullets[i][0] = shipPos + cos(shipAngle)*10;
        astBullets[i][1] = 32 + sin(shipAngle)*10;
        break;
      }
    }
  }
  
  // Asteroid movement
  if(millis() - asteroidTimer > 50) {
    for(int i=0; i<5; i++) {
      asteroidsArr[i][0] += asteroidsArr[i][2];
      asteroidsArr[i][1] += asteroidsArr[i][3];
      
      // Borders
      if(asteroidsArr[i][0] < 0) asteroidsArr[i][0] = 127;
      if(asteroidsArr[i][0] > 127) asteroidsArr[i][0] = 0;
      if(asteroidsArr[i][1] < 0) asteroidsArr[i][1] = 63;
      if(asteroidsArr[i][1] > 63) asteroidsArr[i][1] = 0;
    }
    
    // Bullet movement
    for(int i=0; i<10; i++) {
      if(astBullets[i][0] >= 0) {
        astBullets[i][0] += cos(shipAngle)*3;
        astBullets[i][1] += sin(shipAngle)*3;
        
        if(astBullets[i][0] < 0 || astBullets[i][0] > 127 ||
           astBullets[i][1] < 0 || astBullets[i][1] > 63) {
          astBullets[i][0] = -100;
        }
      }
    }
    
    // Collision check
    for(int i=0; i<5; i++) {
      for(int j=0; j<10; j++) {
        if(astBullets[j][0] >= 0 &&
           abs(astBullets[j][0] - asteroidsArr[i][0]) < 6 &&
           abs(astBullets[j][1] - asteroidsArr[i][1]) < 6) {
          astBullets[j][0] = -100;
          asteroidsArr[i][0] = random(128);
          asteroidsArr[i][1] = random(64);
          asteroidScore += 100;
        }
      }
    }
    
    asteroidTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Ship
  int x1 = shipPos + cos(shipAngle)*8;
  int y1 = 32 + sin(shipAngle)*8;
  int x2 = shipPos + cos(shipAngle+2.5)*5;
  int y2 = 32 + sin(shipAngle+2.5)*5;
  int x3 = shipPos + cos(shipAngle-2.5)*5;
  int y3 = 32 + sin(shipAngle-2.5)*5;
  
  display.drawTriangle(x1, y1, x2, y2, x3, y3, WHITE);
  
  // Asteroids
  for(int i=0; i<5; i++) {
    display.drawCircle(asteroidsArr[i][0], asteroidsArr[i][1], 5, WHITE);
  }
  
  // Bullets
  for(int i=0; i<10; i++) {
    if(astBullets[i][0] >= 0) {
      display.fillCircle(astBullets[i][0], astBullets[i][1], 1, WHITE);
    }
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(asteroidScore);
  
  display.display();
}

// ==================== GAME 15: PLATFORMER ====================
int plrX = 10, plrY = 40;
int plrVX = 0, plrVY = 0;
bool plrOnGround = false;
int platforms[5][3] = {{0,50,40},{45,40,30},{80,30,20},{30,20,25},{100,45,20}};

void platformerGame() {
  if(!inGameFlag) {
    plrX = 10; plrY = 40;
    plrVX = 0; plrVY = 0;
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4) plrVX = -2;
  else if(dir == 2) plrVX = 2;
  else plrVX = 0;
  
  if(digitalRead(JOYSTICK_BTN) == LOW && plrOnGround) {
    plrVY = -4;
    plrOnGround = false;
  }
  
  // Physics
  plrVY += 0.2;
  plrX += plrVX;
  plrY += plrVY;
  
  if(plrX < 0) plrX = 0;
  if(plrX > 127) plrX = 127;
  if(plrY > 63) {
    inGameFlag = false;
    gameState = 0;
    return;
  }
  
  // Platform check
  plrOnGround = false;
  for(int i=0; i<5; i++) {
    if(plrY >= platforms[i][1]-4 && plrY <= platforms[i][1] &&
       plrX >= platforms[i][0] && plrX <= platforms[i][0]+platforms[i][2]) {
      plrY = platforms[i][1];
      plrVY = 0;
      plrOnGround = true;
    }
  }
  
  // Goal
  if(plrX > 120) {
    inGameFlag = false;
    gameState = 0;
    return;
  }
  
  // Draw
  display.clearDisplay();
  
  // Player
  display.fillRect(plrX-3, plrY-8, 6, 8, WHITE);
  
  // Platforms
  for(int i=0; i<5; i++) {
    display.fillRect(platforms[i][0], platforms[i][1], platforms[i][2], 3, WHITE);
  }
  
  // Goal
  display.drawRect(120, 30, 8, 20, WHITE);
  
  display.display();
}

// ==================== GAME 16: FISHING ====================
int fishingRod = 0;
int fishingLine = 20;
int fishingFishY = 30;
int fishingScore = 0;
unsigned long fishingTimer = 0;
bool fishingCatch = false;

void fishingGame() {
  if(!inGameFlag) {
    fishingRod = 64;
    fishingLine = 20;
    fishingFishY = 30;
    fishingScore = 0;
    fishingCatch = false;
    inGameFlag = true;
  }
  
  // Rod control
  int dir = getJoystickDir();
  if(dir == 4 && fishingRod > 10) fishingRod -= 2;
  if(dir == 2 && fishingRod < 118) fishingRod += 2;
  
  // Line control
  if(dir == 1 && fishingLine > 10) fishingLine--;
  if(dir == 3 && fishingLine < 40) fishingLine++;
  
  // Fish movement
  if(millis() - fishingTimer > 100) {
    fishingFishY += random(-2,3);
    if(fishingFishY < 10) fishingFishY = 10;
    if(fishingFishY > 50) fishingFishY = 50;
    
    // Catch attempt
    if(digitalRead(JOYSTICK_BTN) == LOW) {
      if(abs(fishingRod - 64) < 10 && abs(fishingLine - fishingFishY) < 5) {
        fishingScore++;
        fishingCatch = true;
      } else {
        fishingScore--;
        if(fishingScore < 0) fishingScore = 0;
      }
    }
    
    fishingTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Rod
  display.drawLine(fishingRod, 0, fishingRod, fishingLine, WHITE);
  
  // Hook
  display.fillCircle(fishingRod, fishingLine, 2, WHITE);
  
  // Fish
  if(!fishingCatch) {
    display.fillRect(60, fishingFishY, 12, 4, WHITE);
    display.fillTriangle(72, fishingFishY, 72, fishingFishY+4, 76, fishingFishY+2, WHITE);
    display.fillCircle(62, fishingFishY+2, 2, BLACK);
  } else {
    display.setCursor(50, 20);
    display.print("Caught!");
    if(millis() - fishingTimer > 1000) fishingCatch = false;
  }
  
  // Water
  display.drawLine(0, 55, 127, 55, WHITE);
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Fish:");
  display.print(fishingScore);
  
  display.display();
}

// ==================== GAME 17: ZOMBIE DEFENSE ====================
int zombiePlayer = 64;
int zombies[5][2];
int zombieBullets[5];
int zombieScore = 0;
int zombieHealth = 100;
unsigned long zombieTimer = 0;

void zombieGame() {
  if(!inGameFlag) {
    zombiePlayer = 64;
    zombieScore = 0;
    zombieHealth = 100;
    
    for(int i=0; i<5; i++) {
      zombies[i][0] = random(128);
      zombies[i][1] = random(20,60);
    }
    
    for(int i=0; i<5; i++) zombieBullets[i] = -10;
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && zombiePlayer > 10) zombiePlayer -= 2;
  if(dir == 2 && zombiePlayer < 118) zombiePlayer += 2;
  
  // Shoot
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    for(int i=0; i<5; i++) {
      if(zombieBullets[i] < 0) {
        zombieBullets[i] = zombiePlayer;
        break;
      }
    }
  }
  
  // Zombie movement
  if(millis() - zombieTimer > 100) {
    for(int i=0; i<5; i++) {
      zombies[i][0] -= 1;
      if(zombies[i][0] < 0) {
        zombies[i][0] = 127;
        zombies[i][1] = random(20,60);
        zombieHealth -= 20;
      }
      
      // Player collision
      if(abs(zombies[i][0] - zombiePlayer) < 8 &&
         zombies[i][1] > 50) {
        zombieHealth -= 10;
        zombies[i][0] = 127;
        zombies[i][1] = random(20,60);
      }
    }
    
    // Bullet movement
    for(int i=0; i<5; i++) {
      if(zombieBullets[i] >= 0) {
        zombieBullets[i] += 4;
        
        // Hit check
        for(int j=0; j<5; j++) {
          if(abs(zombieBullets[i] - zombies[j][0]) < 5 &&
             zombies[j][1] > 50) {
            zombieBullets[i] = -10;
            zombies[j][0] = 127;
            zombies[j][1] = random(20,60);
            zombieScore += 10;
          }
        }
        
        if(zombieBullets[i] > 127) zombieBullets[i] = -10;
      }
    }
    
    // Health check
    if(zombieHealth <= 0) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    zombieTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Player
  display.fillRect(zombiePlayer-4, 55, 8, 6, WHITE);
  
  // Zombies
  for(int i=0; i<5; i++) {
    display.fillRect(zombies[i][0]-3, zombies[i][1]-3, 6, 6, WHITE);
  }
  
  // Bullets
  for(int i=0; i<5; i++) {
    if(zombieBullets[i] >= 0) {
      display.fillRect(zombieBullets[i], 52, 2, 2, WHITE);
    }
  }
  
  // Status
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Health:");
  display.print(zombieHealth);
  display.setCursor(70,0);
  display.print("Score:");
  display.print(zombieScore);
  
  display.display();
}

// ==================== GAME 18: SHOOTER ====================
int shooterX = 64;
int shooterTargets[3][3];
int shooterScore = 0;
unsigned long shooterTimer = 0;

void shooterGame() {
  if(!inGameFlag) {
    shooterX = 64;
    shooterScore = 0;
    
    for(int i=0; i<3; i++) {
      shooterTargets[i][0] = random(20, 100);
      shooterTargets[i][1] = random(10, 40);
      shooterTargets[i][2] = 1;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && shooterX > 10) shooterX -= 3;
  if(dir == 2 && shooterX < 118) shooterX += 3;
  
  // Shoot
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    for(int i=0; i<3; i++) {
      if(shooterTargets[i][2] == 1 &&
         abs(shooterX - shooterTargets[i][0]) < 8 &&
         shooterTargets[i][1] > 10) {
        shooterTargets[i][2] = 0;
        shooterScore += 10;
      }
    }
  }
  
  // Target movement
  if(millis() - shooterTimer > 50) {
    for(int i=0; i<3; i++) {
      if(shooterTargets[i][2] == 1) {
        shooterTargets[i][1]--;
        if(shooterTargets[i][1] < 10) {
          shooterTargets[i][0] = random(20, 100);
          shooterTargets[i][1] = 40;
        }
      } else {
        shooterTargets[i][1] = 50;
        if(random(100) < 5) shooterTargets[i][2] = 1;
      }
    }
    
    shooterTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Crosshair
  display.drawCircle(shooterX, 55, 5, WHITE);
  display.drawLine(shooterX, 50, shooterX, 60, WHITE);
  display.drawLine(shooterX-5, 55, shooterX+5, 55, WHITE);
  
  // Targets
  for(int i=0; i<3; i++) {
    if(shooterTargets[i][2] == 1) {
      display.drawCircle(shooterTargets[i][0], shooterTargets[i][1], 4, WHITE);
    }
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Score:");
  display.print(shooterScore);
  
  display.display();
}

// ==================== GAME 19: 2048 ====================
void puzzle2048Game() {
  if(!inGameFlag) {
    memset(grid2048, 0, sizeof(grid2048));
    score2048 = 0;
    addRandom2048Tile();
    addRandom2048Tile();
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  bool moved = false;
  
  if(millis() - lastMove > 300 && dir != 0) {
    if(dir == 1) moved = move2048Up();
    if(dir == 2) moved = move2048Right();
    if(dir == 3) moved = move2048Down();
    if(dir == 4) moved = move2048Left();
    
    if(moved) {
      addRandom2048Tile();
      lastMove = millis();
    }
  }
  
  // Game over check
  if(is2048GameOver()) {
    inGameFlag = false;
    gameState = 0;
    return;
  }
  
  // Draw
  display.clearDisplay();
  
  for(int y=0; y<4; y++) {
    for(int x=0; x<4; x++) {
      display.drawRect(x*32, y*16, 31, 15, WHITE);
      if(grid2048[y][x] != 0) {
        display.setTextSize(1);
        display.setCursor(x*32+8, y*16+4);
        display.print(grid2048[y][x]);
      }
    }
  }
  
  // Score
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Score:");
  display.print(score2048);
  
  display.display();
}

// ==================== GAME 20: DINO ====================
int dinoY = 40;
int dinoVel = 0;
int dinoObstacles[3] = {128, 180, 230};
int dinoScore = 0;
unsigned long dinoTimer = 0;
bool dinoJumping = false;

void dinoGame() {
  if(!inGameFlag) {
    dinoY = 40;
    dinoVel = 0;
    dinoScore = 0;
    dinoObstacles[0]=128; dinoObstacles[1]=180; dinoObstacles[2]=230;
    dinoJumping = false;
    inGameFlag = true;
  }
  
  // Jump
  if(digitalRead(JOYSTICK_BTN) == LOW && !dinoJumping) {
    dinoVel = -5;
    dinoJumping = true;
  }
  
  // Physics
  dinoVel += 0.5;
  dinoY += dinoVel;
  
  if(dinoY >= 40) {
    dinoY = 40;
    dinoJumping = false;
    dinoVel = 0;
  }
  
  // Obstacle movement
  if(millis() - dinoTimer > 20) {
    for(int i=0; i<3; i++) {
      dinoObstacles[i] -= 3;
      if(dinoObstacles[i] < -10) {
        dinoObstacles[i] = 128 + random(0,50);
        dinoScore++;
      }
      
      // Collision
      if(dinoObstacles[i] < 25 && dinoObstacles[i] > 15 && dinoY > 30) {
        inGameFlag = false;
        gameState = 0;
        return;
      }
    }
    dinoTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Dino
  display.fillRect(20, dinoY-10, 10, 10, WHITE);
  display.fillRect(15, dinoY, 5, 5, WHITE);
  display.fillRect(25, dinoY-3, 3, 3, WHITE);
  
  // Obstacles
  for(int i=0; i<3; i++) {
    display.fillRect(dinoObstacles[i], 35, 5, 10, WHITE);
    display.fillRect(dinoObstacles[i]-2, 30, 9, 5, WHITE);
  }
  
  // Ground
  display.drawLine(0, 40, 127, 40, WHITE);
  
  // Score
  display.setTextSize(1);
  display.setCursor(50, 0);
  display.print("Score:");
  display.print(dinoScore);
  
  display.display();
}

// ==================== GAME 21: REACTION ====================
int reflexState = 0;
unsigned long reflexTimer = 0;
int reflexScore = 0;
int reflexTarget = 0;

void reflexGame() {
  if(!inGameFlag) {
    reflexState = 0;
    reflexScore = 0;
    reflexTimer = millis();
    inGameFlag = true;
  }
  
  switch(reflexState) {
    case 0: // Wait
      display.clearDisplay();
      display.setTextSize(2);
      display.setCursor(20, 20);
      display.print("Wait...");
      display.display();
      
      if(millis() - reflexTimer > random(1000, 3000)) {
        reflexState = 1;
        reflexTimer = millis();
        reflexTarget = random(4);
      }
      break;
      
    case 1: // Ready
      display.clearDisplay();
      display.setTextSize(2);
      display.setCursor(40, 20);
      display.print("READY");
      display.display();
      
      if(millis() - reflexTimer > random(500, 1500)) {
        reflexState = 2;
        reflexTimer = millis();
      }
      break;
      
    case 2: // Target
      display.clearDisplay();
      
      // Draw targets
      display.drawCircle(32, 32, 10, WHITE);
      display.drawCircle(96, 32, 10, WHITE);
      display.drawRect(54, 22, 20, 20, WHITE);
      display.drawTriangle(64, 10, 59, 20, 69, 20, WHITE);
      
      // Highlight correct target
      switch(reflexTarget) {
        case 0: display.fillCircle(32, 32, 8, WHITE); break;
        case 1: display.fillRect(56, 24, 16, 16, WHITE); break;
        case 2: display.fillTriangle(64, 12, 60, 20, 68, 20, WHITE); break;
        case 3: display.fillCircle(96, 32, 8, WHITE); break;
      }
      
      display.display();
      
      // Input check
      int dir = getJoystickDir();
      bool btn = digitalRead(JOYSTICK_BTN) == LOW;
      
      if((reflexTarget == 0 && dir == 4) ||
         (reflexTarget == 1 && dir == 3) ||
         (reflexTarget == 2 && btn) ||
         (reflexTarget == 3 && dir == 2)) {
        reflexScore += 10;
        reflexState = 0;
        reflexTimer = millis();
      } 
      else if(dir != 0 || btn) {
        reflexScore -= 5;
        if(reflexScore < 0) reflexScore = 0;
        reflexState = 0;
        reflexTimer = millis();
      }
      
      // Timeout
      if(millis() - reflexTimer > 1000) {
        reflexScore -= 2;
        if(reflexScore < 0) reflexScore = 0;
        reflexState = 0;
        reflexTimer = millis();
      }
      break;
  }
  
  // Score display
  if(reflexState != 2) {
    display.setTextSize(1);
    display.setCursor(0,0);
    display.print("Score:");
    display.print(reflexScore);
    display.display();
  }
}

// ==================== GAME 22: SLOTS ====================
int slots[3] = {0,0,0};
int slotsScore = 100;
bool slotsSpinning = false;
unsigned long slotsTimer = 0;

void slotsGame() {
  if(!inGameFlag) {
    slots[0]=slots[1]=slots[2]=0;
    slotsScore = 100;
    slotsSpinning = false;
    inGameFlag = true;
  }
  
  // Start
  if(digitalRead(JOYSTICK_BTN) == LOW && !slotsSpinning && slotsScore >= 10) {
    slotsSpinning = true;
    slotsScore -= 10;
    slotsTimer = millis();
  }
  
  // Spin
  if(slotsSpinning) {
    if(millis() - slotsTimer > 100) {
      slots[0] = random(7);
      slots[1] = random(7);
      slots[2] = random(7);
      slotsTimer = millis();
    }
    
    // Stop
    if(millis() - slotsTimer > 2000) {
      slotsSpinning = false;
      
      // Win check
      if(slots[0]==slots[1] && slots[1]==slots[2]) {
        slotsScore += 50;
      } else if(slots[0]==slots[1] || slots[1]==slots[2] || slots[0]==slots[2]) {
        slotsScore += 20;
      }
    }
  }
  
  // Draw
  display.clearDisplay();
  
  // Reels
  for(int i=0; i<3; i++) {
    display.drawRect(i*40+10, 20, 30, 30, WHITE);
    display.setTextSize(2);
    display.setCursor(i*40+20, 28);
    
    switch(slots[i]) {
      case 0: display.print("7"); break;
      case 1: display.print("$"); break;
      case 2: display.print("#"); break;
      case 3: display.print("@"); break;
      case 4: display.print("&"); break;
      case 5: display.print("*"); break;
      case 6: display.print("!"); break;
    }
  }
  
  // Status
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Cash:");
  display.print(slotsScore);
  
  if(slotsSpinning) {
    display.setCursor(40, 55);
    display.print("Spinning...");
  } else {
    display.setCursor(20, 55);
    display.print("Button - play(10)");
  }
  
  display.display();
}

// ==================== GAME 23: BLOCKS ====================
int blocksCursorX = 4, blocksCursorY = 7;
int blocksColor = 1;

void puzzleBlocksGame() {
  if(!inGameFlag) {
    memset(blocksGrid, 0, sizeof(blocksGrid));
    blocksCursorX = 4; blocksCursorY = 7;
    blocksColor = 1;
    blocksScore = 0;
    
    for(int y=0; y<6; y++) {
      for(int x=0; x<16; x++) {
        if(random(100) < 30) blocksGrid[y][x] = random(1,4);
      }
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  static unsigned long lastMove = 0;
  
  if(millis() - lastMove > 150) {
    if(dir == 4 && blocksCursorX > 0) blocksCursorX--;
    if(dir == 2 && blocksCursorX < 15) blocksCursorX++;
    if(dir == 1 && blocksCursorY > 0) blocksCursorY--;
    if(dir == 3 && blocksCursorY < 7) blocksCursorY++;
    
    // Color change
    if(digitalRead(JOYSTICK_BTN) == LOW) {
      blocksColor = (blocksColor % 3) + 1;
    }
    
    // Place block
    if(dir == 0 && digitalRead(JOYSTICK_BTN) == LOW) {
      blocksGrid[blocksCursorY][blocksCursorX] = blocksColor;
      checkBlocksGame();
    }
    
    lastMove = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Grid
  for(int y=0; y<8; y++) {
    for(int x=0; x<16; x++) {
      if(blocksGrid[y][x] > 0) {
        display.fillRect(x*8, y*8, 7, 7, WHITE);
        display.setTextSize(1);
        display.setTextColor(BLACK);
        display.setCursor(x*8+2, y*8+1);
        display.print(blocksGrid[y][x]);
        display.setTextColor(WHITE);
      }
      display.drawPixel(x*8, y*8, WHITE);
    }
  }
  
  // Cursor
  display.drawRect(blocksCursorX*8, blocksCursorY*8, 7, 7, WHITE);
  
  // Status
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Color:");
  display.print(blocksColor);
  display.setCursor(70,0);
  display.print("Score:");
  display.print(blocksScore);
  
  display.display();
}

// ==================== GAME 24: SPACE WAR ====================
int warShipX = 64;
int warBullets[5][2];
int warEnemies[5][2];
int warScore = 0;
int warHealth = 100;
unsigned long warTimer = 0;

void spaceWarGame() {
  if(!inGameFlag) {
    warShipX = 64;
    warScore = 0;
    warHealth = 100;
    
    for(int i=0; i<5; i++) {
      warEnemies[i][0] = random(128);
      warEnemies[i][1] = random(10,40);
      warBullets[i][0] = -10;
    }
    
    inGameFlag = true;
  }
  
  // Control
  int dir = getJoystickDir();
  if(dir == 4 && warShipX > 10) warShipX -= 3;
  if(dir == 2 && warShipX < 118) warShipX += 3;
  
  // Shoot
  if(digitalRead(JOYSTICK_BTN) == LOW) {
    for(int i=0; i<5; i++) {
      if(warBullets[i][0] < 0) {
        warBullets[i][0] = warShipX;
        warBullets[i][1] = 55;
        break;
      }
    }
  }
  
  // Enemy AI
  if(millis() - warTimer > 100) {
    // Enemy movement
    for(int i=0; i<5; i++) {
      warEnemies[i][1] += 1;
      if(warEnemies[i][1] > 60) {
        warEnemies[i][0] = random(128);
        warEnemies[i][1] = random(10,30);
        warHealth -= 10;
      }
      
      // Player collision
      if(abs(warEnemies[i][0] - warShipX) < 8 && warEnemies[i][1] > 50) {
        warHealth -= 20;
        warEnemies[i][0] = random(128);
        warEnemies[i][1] = random(10,30);
      }
    }
    
    // Bullet movement
    for(int i=0; i<5; i++) {
      if(warBullets[i][0] >= 0) {
        warBullets[i][1] -= 3;
        
        // Hit
        for(int j=0; j<5; j++) {
          if(warBullets[i][0] >= 0 &&
             abs(warBullets[i][0] - warEnemies[j][0]) < 6 &&
             abs(warBullets[i][1] - warEnemies[j][1]) < 6) {
            warBullets[i][0] = -10;
            warEnemies[j][0] = random(128);
            warEnemies[j][1] = random(10,30);
            warScore += 10;
          }
        }
        
        if(warBullets[i][1] < 0) warBullets[i][0] = -10;
      }
    }
    
    // Health check
    if(warHealth <= 0) {
      inGameFlag = false;
      gameState = 0;
      return;
    }
    
    warTimer = millis();
  }
  
  // Draw
  display.clearDisplay();
  
  // Player ship
  display.fillTriangle(warShipX, 60, warShipX-6, 55, warShipX+6, 55, WHITE);
  
  // Enemies
  for(int i=0; i<5; i++) {
    display.drawTriangle(warEnemies[i][0], warEnemies[i][1],
                         warEnemies[i][0]-4, warEnemies[i][1]+6,
                         warEnemies[i][0]+4, warEnemies[i][1]+6, WHITE);
  }
  
  // Bullets
  for(int i=0; i<5; i++) {
    if(warBullets[i][0] >= 0) {
      display.fillRect(warBullets[i][0]-1, warBullets[i][1], 2, 4, WHITE);
    }
  }
  
  // Status
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("HP:");
  display.print(warHealth);
  display.setCursor(70,0);
  display.print("Score:");
  display.print(warScore);
  
  display.display();
}

// ==================== MAIN GAME SELECTOR ====================
void runGame() {
  switch(gameState) {
    case 1: snakeGame(); break;
    case 2: tetrisGame(); break;
    case 3: flappyGame(); break;
    case 4: pongGame(); break;
    case 5: invadersGame(); break;
    case 6: runnerGame(); break;
    case 7: mazeGame(); break;
    case 8: puzzleGame(); break;
    case 9: arkanoidGame(); break;
    case 10: raceGame(); break;
    case 11: memoryGame(); break;
    case 12: tictactoeGame(); break;
    case 13: breakoutGame(); break;
    case 14: asteroidsGame(); break;
    case 15: platformerGame(); break;
    case 16: fishingGame(); break;
    case 17: zombieGame(); break;
    case 18: shooterGame(); break;
    case 19: puzzle2048Game(); break;
    case 20: dinoGame(); break;
    case 21: reflexGame(); break;
    case 22: slotsGame(); break;
    case 23: puzzleBlocksGame(); break;
    case 24: spaceWarGame(); break;
  }
}