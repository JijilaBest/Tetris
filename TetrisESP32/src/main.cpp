#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Configuration des broches pour les boutons (câblage: PIN <--> BOUTON <--> GND)
#define BTN_LEFT 12
#define BTN_RIGHT 13
#define BTN_ROTATE 14
#define BTN_DOWN 27

const int FIELD_WIDTH = 10;
const int FIELD_HEIGHT = 20;
const int BLOCK_SIZE = 3;
const int FIELD_X = 4;
const int FIELD_Y = 2; // Ce qui couvre de y=2 à y=2+20*3=62 pixels.

uint8_t field[FIELD_HEIGHT][FIELD_WIDTH] = {0};

// Les 7 Tétrominos classiques, avec leurs 4 rotations encodées sur 16 bits.
const uint16_t pieces[7][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444}, // I
  {0x0660, 0x0660, 0x0660, 0x0660}, // O
  {0x0E20, 0x44C0, 0x8E00, 0x6440}, // L
  {0x02E0, 0x0C44, 0x0E80, 0x4460}, // J
  {0x0C60, 0x4C80, 0x0C60, 0x4C80}, // S
  {0x06C0, 0x8C40, 0x06C0, 0x8C40}, // Z
  {0x0E40, 0x4C40, 0x4E00, 0x4640}  // T
};

int currentPiece = 0;
int currentRot = 0;
int currentX = 0;
int currentY = 0;
int score = 0;
bool gameOver = false;

unsigned long lastDropTime = 0;
int dropDelay = 500;

bool checkCollision(int x, int y, int rot) {
  uint16_t p = pieces[currentPiece][rot];
  for(int r = 0; r < 4; r++) {
    for(int c = 0; c < 4; c++) {
      if(p & (1 << (15 - (r * 4 + c)))) {
        int nx = x + c;
        int ny = y + r;
        
        // Dépassement des limites
        if(nx < 0 || nx >= FIELD_WIDTH || ny >= FIELD_HEIGHT) return true;
        
        // Empilement des blocs
        if(ny >= 0 && field[ny][nx]) return true;
      }
    }
  }
  return false;
}

void lockPiece() {
  uint16_t p = pieces[currentPiece][currentRot];
  for(int r = 0; r < 4; r++) {
    for(int c = 0; c < 4; c++) {
      if(p & (1 << (15 - (r * 4 + c)))) {
        int nx = currentX + c;
        int ny = currentY + r;
        if(ny >= 0 && ny < FIELD_HEIGHT && nx >= 0 && nx < FIELD_WIDTH) {
          field[ny][nx] = 1;
        }
      }
    }
  }
}

void clearLines() {
  int linesCleared = 0;
  for(int y = FIELD_HEIGHT - 1; y >= 0; y--) {
    bool full = true;
    for(int x = 0; x < FIELD_WIDTH; x++) {
      if(!field[y][x]) { full = false; break; }
    }
    if(full) {
      linesCleared++;
      // Décaler toutes les lignes au-dessus vers le bas
      for(int yy = y; yy > 0; yy--) {
        for(int x = 0; x < FIELD_WIDTH; x++) {
          field[yy][x] = field[yy-1][x];
        }
      }
      // Vider la ligne du haut
      for(int x = 0; x < FIELD_WIDTH; x++) {
        field[0][x] = 0;
      }
      y++; // Revérifier cette même ligne
    }
  }
  
  if(linesCleared == 1) score += 100;
  else if(linesCleared == 2) score += 300;
  else if(linesCleared == 3) score += 500;
  else if(linesCleared == 4) score += 800;
  
  // Augmenter la difficulté
  dropDelay = max(100, 500 - (score / 1000) * 50);
}

void spawnPiece() {
  currentPiece = random(7);
  currentRot = 0;
  // Position initiale centrée
  currentX = FIELD_WIDTH / 2 - 2;
  currentY = -1; // Commence légèrement en haut pour que ce soit fluide
  
  // Si ça touche directement, la partie est terminée
  if(checkCollision(currentX, 0, currentRot)) {
    gameOver = true;
  }
}

void resetGame() {
  memset(field, 0, sizeof(field));
  score = 0;
  dropDelay = 500;
  gameOver = false;
  spawnPiece();
}

void drawBlock(int x, int y, int color) {
  display.fillRect(FIELD_X + x * BLOCK_SIZE, FIELD_Y + y * BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE, color);
}

void drawField() {
  // Dessiner la bordure autour du Tetris
  display.drawRect(FIELD_X - 1, FIELD_Y - 1, FIELD_WIDTH * BLOCK_SIZE + 2, FIELD_HEIGHT * BLOCK_SIZE + 2, SSD1306_WHITE);
  
  // Dessiner les blocs du terrain
  for(int y = 0; y < FIELD_HEIGHT; y++) {
    for(int x = 0; x < FIELD_WIDTH; x++) {
      if(field[y][x]) {
        drawBlock(x, y, SSD1306_WHITE);
      }
    }
  }
}

void drawPiece() {
  uint16_t p = pieces[currentPiece][currentRot];
  for(int r = 0; r < 4; r++) {
    for(int c = 0; c < 4; c++) {
      if(p & (1 << (15 - (r * 4 + c)))) {
        if (currentY + r >= 0) { // Ne pas dessiner au-dessus de l'écran
          drawBlock(currentX + c, currentY + r, SSD1306_WHITE);
        }
      }
    }
  }
}

void displayGame() {
  display.clearDisplay();
  
  if (gameOver) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(45, 20);
    display.print("GAME OVER");
    display.setCursor(45, 35);
    display.print("Score:");
    display.print(score);
    display.display();
    return;
  }
  
  drawField();
  drawPiece();
  
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(45, 5);
  display.print("Score:");
  display.setCursor(45, 15);
  display.print(score);
  
  // Affichage d'informations pour les contrôles sur l'écran
  display.setCursor(45, 35);
  display.print("Controls:");
  display.setCursor(45, 45);
  display.print("12,13 : L/R");
  display.setCursor(45, 55);
  display.print("14,27 : Rot/Drp");
  
  display.display();
}

// Variables pour mémoriser l'état des boutons (anti-rebonds basique)
bool btnLeftWasLow = false;
bool btnRightWasLow = false;
bool btnRotWasLow = false;
bool btnDownWasLow = false;

void readInput() {
  bool l = (digitalRead(BTN_LEFT) == LOW);
  bool r = (digitalRead(BTN_RIGHT) == LOW);
  bool rot = (digitalRead(BTN_ROTATE) == LOW);
  bool d = (digitalRead(BTN_DOWN) == LOW);
  
  // Touche Gauche
  if(l && !btnLeftWasLow) {
    if(!checkCollision(currentX - 1, currentY, currentRot)) currentX--;
  }
  
  // Touche Droite
  if(r && !btnRightWasLow) {
    if(!checkCollision(currentX + 1, currentY, currentRot)) currentX++;
  }
  
  // Touche Rotation
  if(rot && !btnRotWasLow) {
    int nextRot = (currentRot + 1) % 4;
    // Vérifier si la rotation est possible (Simple, pas de wall-kick)
    if(!checkCollision(currentX, currentY, nextRot)) currentRot = nextRot;
  }
  
  // Touche Descente Rapide (Appui continu autorisé)
  if(d) {
     if(!checkCollision(currentX, currentY + 1, currentRot)) {
         currentY++;
     }
  }
  
  btnLeftWasLow = l;
  btnRightWasLow = r;
  btnRotWasLow = rot;
  btnDownWasLow = d;
}

void setup() {
  Serial.begin(115200);
  
  // On utilise INPUT_PULLUP, ce qui évite de rajouter des résistances sur le schéma
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_ROTATE, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed. Check I2C Wiring."));
    for(;;);
  }
  
  randomSeed(analogRead(0));
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(30, 30);
  display.print("TETRIS ESP32");
  display.display();
  delay(2000);
  
  resetGame();
}

void loop() {
  if (gameOver) {
    // Relancer la partie si on appuie sur Rotation ou Descente
    if (digitalRead(BTN_ROTATE) == LOW || digitalRead(BTN_DOWN) == LOW) {
      resetGame();
      delay(200); // Eviter de faire tourner la pièce instantanément au démarrage
    }
    displayGame();
    delay(100);
    return;
  }
  
  readInput();
  
  // Descente automatique basée sur le temps
  if (millis() - lastDropTime > dropDelay) {
    if(!checkCollision(currentX, currentY + 1, currentRot)) {
      currentY++;
    } else {
      // Si on atterrit, on verrouille la pièce
      lockPiece();
      clearLines();
      spawnPiece();
    }
    lastDropTime = millis();
  }
  
  displayGame();
  
  // Petit délai pour alléger la boucle et créer un "debouncing" grossier
  delay(30);
}
