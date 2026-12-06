#include <iostream>
#include <deque>
#include <vector>
#include <utility>
#include <random>
#include <string>
#include <algorithm>

using namespace std;

using Cell = pair<int, int>; 

int WIDTH_SCREEN = 10;
int HEIGHT_SCREEN = 10;

struct Game {
  deque<Cell> body;  
  Cell direction;
  Cell apple;  

  int applesEaten;   
  bool gameOver;
  bool win;

  //new: constant obstacles
  vector<Cell> obstacles;
  //new: successful move counter
  int moves;
};

//new: Instead of checking “is the cell inside,” we turn it over to the other side.
Cell wrap(const Cell& c) {
  return Cell{(c.first + WIDTH_SCREEN) % WIDTH_SCREEN, (c.second + HEIGHT_SCREEN) % HEIGHT_SCREEN};
}

bool inside(const Cell& c) {
  return c.first >= 0 && c.first < WIDTH_SCREEN && c.second >= 0 && c.second < HEIGHT_SCREEN;
}

//checks whether the cell is on the body; ignoreTail allows you to “ignore” the tail
bool onSnake(const Game& snake, const Cell& c, bool ignoreTail) {
  int lengthSnakeBody = (int)snake.body.size();

  //The tail will be gone on this move — you can enter its cage.
  if (ignoreTail) --lengthSnakeBody;
  for (int indexCell = 0; indexCell < lengthSnakeBody; ++indexCell)
    if (snake.body[indexCell] == c) return true;
  return false;
}

//new: Is the cage occupied by a snake or an obstacle?
bool occupied(const Game& snake, const Cell& c) {
    if (onSnake(snake, c, false)) return true;
    for (const Cell& nextObstacleCell : snake.obstacles)
        if (nextObstacleCell == c) return true;
    return false;
}
vector<Cell> freeCells(const Game& snake) {
    vector<Cell> free;
    for (int y_snake = 0; y_snake < HEIGHT_SCREEN; ++y_snake)
        for (int x_snake = 0; x_snake < WIDTH_SCREEN; ++x_snake)
            if (!occupied(snake, {x_snake, y_snake}))
                free.push_back({x_snake, y_snake});
    return free;
}
Cell pickRandom(vector<Cell>& cells) {
    static mt19937 rng(random_device{}());
    uniform_int_distribution<size_t> randomNumberGenerator(0, cells.size() - 1);
    size_t i = randomNumberGenerator(rng);
    Cell c = cells[i];
    cells.erase(cells.begin() + i); 
    return c;
}

Cell randomFreeCell(const Game& snake) {
  static mt19937 rng(random_device{}());
  vector<Cell> free;
  for (int y_apple = 0; y_apple < HEIGHT_SCREEN; ++y_apple)
    for (int x_apple = 0; x_apple < WIDTH_SCREEN; ++x_apple)
      if (!onSnake(snake, {x_apple, y_apple}, false))
        free.push_back({x_apple, y_apple});
  uniform_int_distribution<size_t> randomNumberGenerator(0, free.size() - 1);
  return free[randomNumberGenerator(rng)];
}

int freeCellCount(const Game& snake) {
  int lengthSnakeBody = 0;
  for (int y_snake = 0; y_snake < HEIGHT_SCREEN; ++y_snake)
    for (int x_snake = 0; x_snake < WIDTH_SCREEN; ++x_snake)
      if (!onSnake(snake, {x_snake, y_snake}, false)) ++lengthSnakeBody;
  return lengthSnakeBody;
}

void rotateBoard(Game& snake) {
  auto rot = [](const Cell& c) {
    return Cell{ HEIGHT_SCREEN - 1 - c.second, c.first };
  };
  deque<Cell> newBodySnake;
  for (const Cell& c : snake.body) newBodySnake.push_back(rot(c));
  snake.body = newBodySnake;
  snake.apple = rot(snake.apple);
  snake.direction = Cell{ -snake.direction.second, snake.direction.first };
  swap(WIDTH_SCREEN, HEIGHT_SCREEN);
}

void print(const Game& snake) {
  for (int y_snake = 0; y_snake < HEIGHT_SCREEN; ++y_snake) {
    for (int x_snake = 0; x_snake < WIDTH_SCREEN; ++x_snake) {
      Cell c{x_snake, y_snake};
      if (c == snake.body.front())       cout << '@';
      else if (onSnake(snake, c, false)) cout << 'o';
      else if (c == snake.apple)         cout << '*';
      else {
        bool isObstacle = false;
        for (const Cell& nextObstacleCell : snake.obstacles)
          if (nextObstacleCell == c) isObstacle = true;
        cout << (isObstacle ? '#' : '.');
      }
    }
    cout << '\n';
  }
  cout << "Apples have been eaten: " << snake.applesEaten << "\n";
  cout << "Command (w/a/s/d, Enter - forward): ";
}

void readCommand(Game& snake) {
  string line;
  getline(cin, line);

  //Empty input — moving forward.
  if (line.empty()) return; 
  Cell newDirection = snake.direction;

  if (line[0] == 'w') newDirection = { 0, -1 };
  else if (line[0] == 's') newDirection = { 0, 1 };
  else if (line[0] == 'a') newDirection = { -1, 0 };
  else if (line[0] == 'd') newDirection = { 1, 0 };

  //We ignore the “straight into the neck” turn.
  Cell head = snake.body.front();
  Cell neck = snake.body[1];
  if (make_pair(head.first + newDirection.first, head.second + newDirection.second) != neck) snake.direction = newDirection;
}

void step(Game& snake) {
  Cell head = snake.body.front();

  Cell newHead{ 
    head.first + snake.direction.first, head.second + snake.direction.second
  };

  //newHead.first = (newHead.first + WIDTH_SCREEN) % WIDTH_SCREEN;
  //newHead.second = (newHead.second + HEIGHT_SCREEN) % HEIGHT_SCREEN;

  //Impact against the wall
  if (!inside(newHead)) {
    snake.gameOver = true; return;
  }

  bool eats = (newHead == snake.apple);
  if (onSnake(snake, newHead, !eats)) {snake.gameOver = true; return;}
  
  //for (const Cell& nextObstacleCell : snake.obstacles) {
  //  if (nextObstacleCell == newHead) {
  //    snake.gameOver = true; return;
  //  }
  //}

  snake.body.push_front(newHead);

  if (eats) {
    snake.applesEaten++;
    //vector<Cell> free = freeCells(snake);
    //if (free.empty()) {snake.win = true; return;}

    //new: After every fifth apple, we place an obstacle.
    //before the apple appears; if only one cell is free, we leave it for the apple.
    //if (snake.applesEaten % 5 == 0 && free.size() > 1) {
      //// pickRandom removes the cage from free
      //Cell newObstacle = pickRandom(free); 
      //snake.obstacles.push_back(newObstacle);
    //}
    //if (free.empty()) {snake.win = true; return;}

    //snake.apple = pickRandom(free);
  //}
  //else {
    //snake.body.pop_back();
  //}
    
    if (freeCellCount(snake) == 0) {
      snake.win = true; return;
    }
    snake.apple = randomFreeCell(snake);
  }
  else {
      snake.body.pop_back();
  }

  ++snake.moves;
  if (snake.moves == 10) {
    rotateBoard(snake);                 
    snake.moves = 0;
  }
}

int main() {
  Game snake;

  // three cells, head on the right
  snake.body = { {2, 5}, {1, 5}, {0, 5} };
  snake.direction = { 1, 0 };
  snake.applesEaten = 0;
  snake.gameOver = snake.win = false;
  snake.apple = randomFreeCell(snake);

  while (!snake.gameOver && !snake.win) {
    print(snake);
    readCommand(snake);
    if (!snake.gameOver) {
      step(snake);
      //new: Every 10 successful moves — rotate the field.
      if (!snake.gameOver && snake.moves % 10 == 0)
        rotateBoard(snake);
    }
  }

  print(snake);
  cout << (snake.win ? "Victory!" : "The game is over.") << "\n";

  return 0;
}
