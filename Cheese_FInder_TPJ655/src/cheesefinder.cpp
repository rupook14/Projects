//this file contains all the code for the cheesefinder game

#include "sharedfunctions.h"
#include "images.h"
#include "GameAudio.h"
//global variables

struct Cell{
  bool isTrap, isRevealed, isFlagged, isCheese;
  int adjacentTraps, distancetoCheese;
};

enum GameStatus{
  NotStarted, 
  Playing, 
  Won, 
  Lost,
  Escape
};

//row offset to build radius to find distance to cheese
static const int rowOff[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
static const int colOff[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

const int gameRows=16, gameColumns=16;
const int numTraps=40, numCheese=10,numLives=3;
const int cellSize = 15;
const unsigned long JSPollingRate = 120;

int livesLeft=3, cheeseRemaining=10;

static int cursorRow = 0, cursorCol = 0;
static unsigned long lastJSRead=0;
static Cell gameBoard[gameRows][gameColumns];
static GameStatus status;

// side panel
const int panelX=240, panelY=240, panelW=78, panelH=238;
const int panelRows=60, panelColumns=20;

//escape
const int escapeBarW = 200, escapeBarH = 20;
const unsigned long escapeTimeLimit = 5000;
const unsigned long escapeDebounce = 25;

constexpr float ESCAPE_GAIN_PER_CLICK = 14.0f;
constexpr float ESCAPE_DRAIN_PER_SECOND = 25.0f;
static float escapeMeter = 50.0f;
static unsigned long escapeMeterUpdatedAt;
static unsigned long escapeStart;

static unsigned long escapeButtonChanged;
static bool escapeRawPressed, escapeStablePressed;
static bool wasPressed = false;

//function prototypes
bool BoundsCheck(int row, int col);

void PlaceTraps();
void PlaceNumbers();
void PlaceCheese();

int CountAdjacentTraps(int row, int col);
bool CheckIfCheeseInsideRadius(int row, int col, int radius);
int DistanceToNearestCheese(int row, int col);
uint16_t DistanceToColour(int distance);

void DrawCell(int r, int c);
void RevealCell(int row, int col);
void MoveCursor(int rowChange, int colChange);
void CalculateJSDirection();
void DrawBoard();
void NewGame();

void SetupCheesefinder();
void HandleCheesefinder();
static bool HandleFSRPause();

void SetupEscape();
void HandleEscape();
void DrawEscapeMeter();
void FinishEscape(bool escaped);

void DrawLives();
void LoseLife();
void DrawCheese();
void EatCheese();

void RevealTile();
void RevealEmptyNeighbours(int r, int c);

void PrintStatus();

/**function definitions**/

//prints current status of the game [playing, won, lost, escape]
void PrintStatus(){

  const char* statusText="";
  uint16_t colour=TFT_WHITE;

  switch (status){

    case NotStarted:
      //statusText=" ";
      break;

    case Playing:
      statusText="PLAYING";
      //tft.setTextColor(TFT_WHITE);
      colour=TFT_WHITE;
      //tft.drawString("PLAYING",panelX+40,panelY-10,1);
      break;

    case Won:

      //tft.setTextColor(TFT_GREEN);
      statusText="WON!";
      colour=TFT_GREEN;
      //tft.drawString("YOU WIN!",panelX+40,panelY-10,1);
      break;

    case Lost:

      //tft.setTextColor(TFT_RED);
      statusText="GAME OVER";
      colour=TFT_RED;
     // tft.drawString("GAME OVER",panelX+40,panelY-10,1)
    break;
  }
  
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(colour,TFT_BLACK);
  tft.setTextPadding(panelW);
  tft.drawString(statusText,panelX+panelW/2,panelY-10,1);
  tft.setTextPadding(0);

  if (status == Won || status == Lost) {
    delay(3000);
    NewGame();
  }

}

//reveal tile when joystick button is pressed, as well as vibrate based on tile type
void RevealTile() {
  const bool isPressed = !ReadJSButton();

  // Handle one reveal per joystick press.
  if (isPressed && !wasPressed && status != Lost && status != Won) {
    Cell &cell = gameBoard[cursorRow][cursorCol];
    const bool firstReveal = !cell.isRevealed;

    if (firstReveal) {
      if (status == NotStarted) {
        status = Playing;
        PrintStatus();
      }

      if (cell.isTrap || cell.isCheese) {
        cell.isRevealed = true;
        DrawCell(cursorRow, cursorCol);
      }

      if (cell.isTrap) {
        --livesLeft;
        Vibrate(52);

        // The last life goes straight to Game Over.
        if (livesLeft <= 0) {
          FinishEscape(false);
        } else {
          playSound(Sound::Trap);
          SetupEscape();
        }
      } else if (cell.isCheese) {
        playSound(Sound::Cheese);
        Vibrate(27);
        EatCheese();
      } else {
        playSound(Sound::Tile);
        Vibrate(7);
        RevealEmptyNeighbours(cursorRow, cursorCol);
      }
    }
  }

  // Holding the button won't trigger another reveal.
  wasPressed = isPressed;
}

//reveal adjacent tiles around the revealed tile if they are empty
void RevealEmptyNeighbours(int r, int c){
  if (BoundsCheck(r, c)){

    Cell &cell=gameBoard[r][c];

    if (!cell.isRevealed && !cell.isTrap && !cell.isCheese){

      cell.isRevealed=true;
      DrawCell(r,c);

      if (cell.adjacentTraps <=0){

        for (int i=0;i<8;i++){

          RevealEmptyNeighbours(r + rowOff[i], c + colOff[i]);

        }

      }

    }

  }

}

//used in other functions to check if tile is within the bounds of the game board, returns bool value
bool BoundsCheck( int row, int col) {

  return row>=0 && row < gameRows && col>=0 && col<gameColumns;

}

//place traps on the game board based on numTraps value
void PlaceTraps(){

  int trapsPlaced=0;

  while (trapsPlaced<numTraps) {

    int pos_row=random(0,gameRows), pos_col=random(gameColumns);

    if (!gameBoard[pos_row][pos_col].isTrap && !gameBoard[pos_row][pos_col].isCheese){

      gameBoard[pos_row][pos_col].isTrap=true;
      trapsPlaced++;

    }
  }
}

//place numbers on the board that indicate number of traps in adjacent tiles
void PlaceNumbers(){

  for (int rowNum = 0; rowNum < gameRows; rowNum++) {

    for (int colNum = 0; colNum < gameColumns; colNum++) {

      gameBoard[rowNum][colNum].adjacentTraps = CountAdjacentTraps(rowNum, colNum);

    }
  }
}

//place cheese pieces around the board, based on numCheese
void PlaceCheese(){

  int cheesePlaced=0;

  while (cheesePlaced<numCheese){

    int pos_row=random(0,gameRows), pos_col=random(0,gameColumns);

    if (!gameBoard[pos_row][pos_col].isTrap && !gameBoard[pos_row][pos_col].isCheese){

      gameBoard[pos_row][pos_col].isCheese=true;
      
      cheesePlaced++;

    }
  }
}

//count the number of traps adjacent to a tile, returns the trap count
int CountAdjacentTraps(int row, int col){

  int trapCount=0;

  for (int i=0;i<8;i++){

    int nr=row+rowOff[i];
    int nc=col+colOff[i];

    if (BoundsCheck(nr, nc) && gameBoard[nr][nc].isTrap){

      trapCount++;

    }
  }

  return trapCount;
}

//takes row, column, and a radius, and checks if there is cheese in the specified radius. 
//returns a bool value, indicating whether or not cheese is found within the radius.
bool CheckIfCheeseInsideRadius(int row, int col, int radius){

  bool foundCheese=false;
  int rowAbove=row-radius, rowBelow=row+radius, colLeft=col-radius, colRight=col+radius;

  for (int r=rowAbove; r<=rowBelow;r++){
    for (int c = colLeft; c<=colRight;c++){

      if (BoundsCheck(r, c) && gameBoard[r][c].isCheese && !gameBoard[r][c].isRevealed){
        foundCheese=true;
      }

    }
  }
  return foundCheese;
}

//takes specified row and column
//using return value of CheckIfCheeseInsideRadius(int row, int col, int radius) - true if cheese found, false if not
//returns the integer(nearestCheese) corresponding to the radius if cheesefound
int DistanceToNearestCheese(int row, int col){

  int nearestCheese=0; 

  if (CheckIfCheeseInsideRadius(row,col,1)) { nearestCheese = 1;} 
  else if (CheckIfCheeseInsideRadius(row,col,2)) { nearestCheese = 2;}
  else if (CheckIfCheeseInsideRadius(row,col,3)) { nearestCheese = 3;}
  else if (CheckIfCheeseInsideRadius(row,col,4)) { nearestCheese = 4;}
  else{ nearestCheese=5; }

  return nearestCheese;
}

//takes the distance to cheese and returns the colour that the cell should be coloured
//also sets the LED colour to the same value
uint16_t DistanceToColour(int distance){

  uint16_t cellColour=TFT_WHITE;

  if (distance==3){ 
    cellColour= TFT_GREEN;
    SetColour(0,0,255);
  }
  else if (distance==2){
    cellColour=TFT_YELLOW;
    SetColour(255, 0, 128);
  }
  else if (distance <=1) {
    cellColour=TFT_RED;
    SetColour(255,0,0);
  }
  else
  {
    cellColour=TFT_CYAN;
    SetColour(0,255,255);
  }

  return cellColour;

}

//Main function that draws each cell of the game board. takes a row and column value. 
//calculates the cell size, als
void DrawCell(int r, int c){

  int x = c * cellSize, y = r * cellSize, cx = x + cellSize/2, cy = y + cellSize/2;
  
  Cell &cell = gameBoard[r][c];
  bool isCursor = false;

  uint16_t revealedBG = TFT_DARKGREY;
  uint16_t coveredBG = TFT_LIGHTGREY;
  
  //uint16_t cursorBG;

  if (cell.isRevealed){


    if (r==cursorRow && c==cursorCol){

      //isCursor=true;
      revealedBG=DistanceToColour(DistanceToNearestCheese(r,c));
  
    }

    tft.fillRect(x+1, y+1, cellSize-1, cellSize-1, revealedBG);

    tft.setTextDatum(MC_DATUM);

    if (cell.isTrap) {
    
      tft.setTextColor(TFT_RED);
      tft.drawString("T", cx, cy, 1);

    } else if (cell.isCheese) {

      tft.setTextColor(TFT_YELLOW);
      tft.drawString("C", cx, cy, 1);


    } else if (cell.adjacentTraps > 0) {

      tft.setTextColor(TFT_CYAN);
      tft.drawNumber(cell.adjacentTraps, cx, cy, 1);

    }


  } else {

    if (r==cursorRow && c==cursorCol){

      //isCursor=true;
      coveredBG=DistanceToColour(DistanceToNearestCheese(r,c));
  
    }

    tft.fillRect(x+1, y+1, cellSize-1, cellSize-1, coveredBG);

  }

}

//takes the row and column changed (called by CalculateJSDirection())
//checks if it's in bounds
//Calls DrawCell() to redraw previous and current cell that JS is on
void MoveCursor(int rowChange, int colChange){

  int newRow=cursorRow+rowChange;
  int newCol=cursorCol+colChange;

  if (BoundsCheck(newRow, newCol)){

    int oldRow=cursorRow;
    int oldCol=cursorCol;
    
    cursorRow=newRow;
    cursorCol=newCol;

    DrawCell(oldRow, oldCol);
    DrawCell(cursorRow, cursorCol);
    playSound(Sound::Move);  // Play the cursor movement sound

  }

}

//takes the value returned by ReadJSAxis - and translates into movement by calling MoveCursor
void CalculateJSDirection(){

  if (millis()-lastJSRead<JSPollingRate) return;
  lastJSRead=millis();

  int x = 2048, y = 2048;  //Initialize to center position (not motiving)
  ReadJSAxis(x, y);
  const int direction = tft.getRotation() == 3 ? -1 : 1;
  //Serial.printf("X: %d  Y: %d\n", x, y);

  if ((x >= 1600 && x <= 2100) && (y >= 3000 && y <= 4095)) MoveCursor(-direction, 0);  // Up
  if ((x >= 1600 && x <= 2100) && (y >= 0 && y <= 1000))    MoveCursor(direction, 0);   // Down
  if ((x >= 3000 && x <= 4095) && (y >= 1900 && y <= 2200)) MoveCursor(0, -direction);  // Left
  if ((x >= 0 && x <= 1000) && (y >= 1900 && y <= 2200))    MoveCursor(0, direction);   // Right

}

//draws each cell by looping through gameRows and gameColumns
void DrawBoard() {

  for (int r = 0; r < gameRows; r++) {
    for (int c = 0; c < gameColumns; c++) {
      DrawCell(r, c);
    }
  }
}

//uses numLives defined at the top
//draw the number of lives in the panel- 3 alive mouse to start
//redraws to a dead mouse if it is called by LoseLife
void DrawLives(){

  tft.setSwapBytes(true);

  for (int i=0; i<numLives;i++){
    
    int x = panelX + (panelW - mouseW) / 2;
    int y = 15 + i * mouseH;

    if (i < livesLeft){

      tft.pushImage(x, y, mouseW, mouseH, mouseImg);

    }
    
    else {

    tft.pushImage(x, y, mouseW, mouseH, mouseDeadImg);

    }              

  }

}

//calls DrawLives to redraw mice if a life is lost
//changes value of status to "Lost"
//calls PrintStatus() to display status on screen
void LoseLife(){

  if (livesLeft>0){
    livesLeft--;
    DrawLives();
  } 

  if (livesLeft==0){
    status=Lost;
    playSound(Sound::GameOver);
    PrintStatus();
  }

}

//handles the drawing of cheese icons in the panel
//draws to eaten cheese if it is called by EatCheese
void DrawCheese(){
  
  for (int i = 0; i < numCheese; i++) {
    int col = i % 5;     // 0 or 1
    int row = i / 5;     // 0 to 4

    if (i<cheeseRemaining){

      tft.pushImage(panelX + 7 + col * 15, (mouseH*4) + row * 15, cheeseW, cheeseH, cheeseImg);
    
    }
    else {

      tft.pushImage(panelX + 7 + col * 15, (mouseH*4) + row * 15, cheeseW, cheeseH, cheeseEatedImg);
    
    }
  }
}

//calls DrawCheese() to redraw to eaten cheese cheese is eaten
//changes status to "Won"
//calls PrintStatus to change status on screen to "Won" if all the cheese is found
void EatCheese(){

  if (cheeseRemaining>0) {
    cheeseRemaining--;
    DrawCheese();
  } 
  
  if(cheeseRemaining==0){
    status=Won;
    PrintStatus();
  }

}
static void DrawEscapeTimer(unsigned long secondsLeft) {
  const int x = tft.width() / 2;
  const int y = tft.height() / 2 + 46;

  char label[24];
  snprintf(label, sizeof(label), "Time left: %lus", secondsLeft);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(label, x, y, 2);
}
void SetupEscape(){
  status = Escape;
  escapeMeter = 50.0f;

  const int centerX = tft.width() / 2;
  const int centerY = tft.height() / 2;
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_RED);
  tft.drawString("ESCAPE THE TRAP!", centerX, centerY - 38, 2);
  tft.setTextColor(TFT_WHITE);
  tft.drawString("Press the JoyStick button to ESCAPE!", centerX, centerY - 12, 1);
  tft.drawRect(centerX - escapeBarW / 2, centerY + 10,
               escapeBarW, escapeBarH, TFT_YELLOW);
  DrawEscapeMeter();
  DrawEscapeTimer((escapeTimeLimit + 999) / 1000);

  // The press that revealed the trap only opens this screen.
  escapeRawPressed = escapeStablePressed = true;
  escapeButtonChanged = escapeStart = millis();
  escapeMeterUpdatedAt = escapeStart;
}

void DrawEscapeMeter() {
  const int x = (tft.width() - escapeBarW) / 2 + 1;
  const int y = tft.height() / 2 + 11;
  const int width = escapeBarW - 2;
  const int height = escapeBarH - 2;
  const int greenWidth = static_cast<int>(escapeMeter * width / 100.0f);

  if (greenWidth > 0) {
    tft.fillRect(x, y, greenWidth, height, TFT_GREEN);
  }

  if (greenWidth < width) {
    tft.fillRect(x + greenWidth, y, width - greenWidth, height, TFT_RED);
  }
}

void FinishEscape(bool escaped) {
  // A timeout or running out of lives ends the game.
  status = (escaped && livesLeft > 0) ? Playing : Lost;

  // Play once if the escape failed or the trap took the last life.
if (status == Lost) {
  playSound(Sound::GameOver);
}

  // Require a fresh joystick click when the board returns.
  wasPressed = true;

  tft.fillScreen(TFT_BLACK);
  DrawBoard();
  DrawLives();
  DrawCheese();
  PrintStatus();
}

void HandleEscape() {
  const unsigned long now = millis();
  const unsigned long elapsed = now - escapeStart;

  if (elapsed >= escapeTimeLimit) {
    FinishEscape(false);
    return;
  }

  // Redraw the countdown only when the displayed second changes.
  const unsigned long previousElapsed = escapeMeterUpdatedAt - escapeStart;
  const unsigned long secondsLeft = (escapeTimeLimit - elapsed + 999) / 1000;
  const unsigned long previousSecondsLeft =
      (escapeTimeLimit - previousElapsed + 999) / 1000;

  if (secondsLeft != previousSecondsLeft) {
    DrawEscapeTimer(secondsLeft);
  }

  const int width = escapeBarW - 2;
  const int oldGreenWidth = static_cast<int>(escapeMeter * width / 100.0f);

  // Let red grow between clicks.
  const float seconds = (now - escapeMeterUpdatedAt) / 1000.0f;
  escapeMeterUpdatedAt = now;
  escapeMeter -= ESCAPE_DRAIN_PER_SECOND * seconds;
  if (escapeMeter <= 0.0f) {
  FinishEscape(false);
  return;
}

  // Count one click per press.
  const bool pressed = !ReadJSButton();
  if (pressed != escapeRawPressed) {
    escapeRawPressed = pressed;
    escapeButtonChanged = now;
  }

  if (pressed != escapeStablePressed &&
      now - escapeButtonChanged >= escapeDebounce) {
    escapeStablePressed = pressed;
    if (pressed) {
      escapeMeter += ESCAPE_GAIN_PER_CLICK;
    }
  }

  if (escapeMeter >= 100.0f) {
    escapeMeter = 100.0f;
    DrawEscapeMeter();
    FinishEscape(true);
    return;
  }

  const int newGreenWidth = static_cast<int>(escapeMeter * width / 100.0f);
  if (newGreenWidth != oldGreenWidth) {
    DrawEscapeMeter();
  }
}

//refreshes the game and board, to restart to a new game
void NewGame(){

  for (int r = 0; r < gameRows; r++){
    for (int c = 0; c < gameColumns; c++){
      gameBoard[r][c] = Cell();
    }
  }

  cursorRow = 0;
  cursorCol = 0;
  status = NotStarted;

  randomSeed(esp_random());
  PlaceCheese();
  PlaceTraps();
  PlaceNumbers();

  tft.fillScreen(TFT_BLACK);
  DrawBoard();
  livesLeft=numLives;
  cheeseRemaining=numCheese;  
  DrawLives();
  DrawCheese();
  PrintStatus();

}

//called in the Setup() function of main to initialize the game
void SetupCheesefinder(){

  NewGame();

}

//called in loop, functions that need to run repeatedly throughout the game
void HandleCheesefinder(){
  
  if (status == Escape) {
    HandleEscape();
    return;
  }
  if (HandleFSRPause()) return;  // Skip joystick input while paused.

  const uint8_t rotation = DashboardRotation(GetDisplayRotation());
  if (rotation != tft.getRotation()) {
    tft.setRotation(rotation);
    tft.fillScreen(TFT_BLACK);
    DrawBoard();
    DrawLives();
    DrawCheese();
    PrintStatus();
  }

  CalculateJSDirection();
  RevealTile();
  
}

// pause/play FSR
static bool HandleFSRPause() {
  static bool paused = false;  // Remember the state between loop calls.

  if (!ReadFSRTap()) return paused;

  paused = !paused;  // Toggle exactly once per tap.

  if (paused) {
    Serial.println("FSR -> PAUSED");

    const int x = tft.width() / 2;
    const int y = tft.height() / 2;

    tft.fillRect(x - 65, y - 15, 130, 30, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("GAME PAUSED", x, y, 2);
  } else {
    Serial.println("FSR -> RESUMED");

    // Restore the same board and cursor.
    tft.fillScreen(TFT_BLACK);
    DrawBoard();
    DrawLives();
    DrawCheese();
    PrintStatus();
  }

  return paused;
}