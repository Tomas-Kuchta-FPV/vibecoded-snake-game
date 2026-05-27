#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

// --- TFT Screen Pins ---
// SCK is hardware SPI on D13
// SDA is hardware SPI on D11
#define TFT_CS    10
#define TFT_RST   8
#define TFT_DC    9  // Labeled as A0 on your board

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// --- Joystick Pins ---
#define VRX_PIN A3
#define VRY_PIN A4
#define SW_PIN  2

// --- Game Settings ---
#define GRID_SIZE 8 // Size of each snake block in pixels
#define MAX_SNAKE_LENGTH 100

// The 1.8" screen is typically 128x160 pixels
// With an 8px grid, our play area is 16 blocks wide (X) and 20 blocks high (Y)
#define GRID_W 20
#define GRID_H 16

// --- Game State Variables ---
int snakeX[MAX_SNAKE_LENGTH];
int snakeY[MAX_SNAKE_LENGTH];
int snakeLength;
int dir; // 0: UP, 1: RIGHT, 2: DOWN, 3: LEFT
int foodX, foodY;
int score;
bool gameOver;

void setup() {
  Serial.begin(9600);
  
  // Initialize Joystick Pins
  pinMode(VRX_PIN, INPUT);
  pinMode(VRY_PIN, INPUT);
  pinMode(SW_PIN, INPUT_PULLUP); // Use internal pullup for the joystick button

  // Initialize Screen
  tft.initR(INITR_BLACKTAB); // Try INITR_GREENTAB if colors look weird
  tft.setRotation(3);
  
  randomSeed(analogRead(A0)); // Seed random number generator with unused analog pin noise
  
  resetGame();
}

void loop() {
  if (gameOver) {
    // Wait for joystick button press to restart
    if (digitalRead(SW_PIN) == LOW) {
      resetGame();
      delay(300); // Debounce delay
    }
    return;
  }

  readJoystick();
  updateGame();
  delay(180); // Adjust this to change game speed
}

void resetGame() {
  tft.fillScreen(ST77XX_BLACK);
  
  snakeLength = 3;
  dir = 1; // Start moving right
  score = 0;
  gameOver = false;

  // Position starting snake in the middle
  for(int i = 0; i < snakeLength; i++) {
    snakeX[i] = (GRID_W / 2) - i;
    snakeY[i] = (GRID_H / 2);
  }
  
  spawnFood();
}

void readJoystick() {
  int xVal = analogRead(VRX_PIN);
  int yVal = analogRead(VRY_PIN);

  // Note: Depending on how your joystick is physically oriented, 
  // you might need to swap these directions or reverse the logic.
  
  if (xVal < 300 && dir != 1) {
    dir = 3; // LEFT
  } else if (xVal > 700 && dir != 3) {
    dir = 1; // RIGHT
  } else if (yVal < 300 && dir != 2) {
    dir = 2; // UP
  } else if (yVal > 700 && dir != 0) {
    dir = 0; // DOWN
  }
}

void updateGame() {
  // Calculate next head position
  int nextX = snakeX[0];
  int nextY = snakeY[0];

  if (dir == 0) nextY--;      // UP
  else if (dir == 1) nextX++; // RIGHT
  else if (dir == 2) nextY++; // DOWN
  else if (dir == 3) nextX--; // LEFT

  // 1. Check for wall collisions
  if (nextX < 0 || nextX >= GRID_W || nextY < 0 || nextY >= GRID_H) {
    triggerGameOver();
    return;
  }

  // 2. Check for self collisions
  for (int i = 0; i < snakeLength; i++) {
    if (nextX == snakeX[i] && nextY == snakeY[i]) {
      triggerGameOver();
      return;
    }
  }

  // 3. Erase the tail from the screen
  tft.fillRect(snakeX[snakeLength - 1] * GRID_SIZE, snakeY[snakeLength - 1] * GRID_SIZE, GRID_SIZE, GRID_SIZE, ST77XX_BLACK);

  // 4. Shift snake body array
  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  // 5. Set new head position
  snakeX[0] = nextX;
  snakeY[0] = nextY;

  // 6. Draw new head
  tft.fillRect(snakeX[0] * GRID_SIZE, snakeY[0] * GRID_SIZE, GRID_SIZE, GRID_SIZE, ST77XX_GREEN);

  // 7. Check if food is eaten
  if (snakeX[0] == foodX && snakeY[0] == foodY) {
    score++;
    if (snakeLength < MAX_SNAKE_LENGTH) {
      snakeLength++;
    }
    spawnFood();
  }
}

void spawnFood() {
  bool onSnake = true;
  
  // Make sure we don't spawn food on top of the snake's body
  while (onSnake) {
    foodX = random(0, GRID_W);
    foodY = random(0, GRID_H);
    onSnake = false;
    for (int i = 0; i < snakeLength; i++) {
      if (snakeX[i] == foodX && snakeY[i] == foodY) {
        onSnake = true;
        break;
      }
    }
  }
  
  // Draw the new food
  tft.fillRect(foodX * GRID_SIZE, foodY * GRID_SIZE, GRID_SIZE, GRID_SIZE, ST77XX_RED);
}

void triggerGameOver() {
  gameOver = true;
  tft.fillScreen(ST77XX_RED);
  tft.setCursor(20, 60);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.print("GAME OVER");
  
  tft.setCursor(30, 90);
  tft.setTextSize(1);
  tft.print("Score: ");
  tft.print(score);
  
  tft.setCursor(10, 120);
  tft.print("Press Joystick to Restart");

  tft.setCursor(5, 5);
  tft.print("vibecoded but it woks \n *shrug :)");
}