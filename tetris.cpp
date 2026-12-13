// Build instructions: see README.md
// Under WSL, if the window fails to open, run first: export LIBGL_ALWAYS_SOFTWARE=1
#include <iostream>
#include <vector>
#include <set>
#include <utility>
#include <array>
#include <algorithm>
#include <thread>
#include "stdio.h"
#include <time.h>
#include "stdlib.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <chrono> 
#include <vector>
#include <random>
#include <functional>
#include <math.h>
#include <optional>
#include "shape_factory.cpp"

static int gridWidth = 400;
static int gridHeight = 800;
static int cellSize = 40;




template <typename T>
class Grid {

    public:
    int lx;
    int ly;
    std::vector<T> cells;

    Grid(int lx, int ly, T fill) : lx{lx}, ly{ly}, cells{std::vector<T> (lx*ly, fill)} {};

    T& operator()(int i, int j) {
        return this->cells[j*lx+i];

    }

    T& operator()(sf::Vector2i coord) {
        return this->cells[(coord.y)*lx+(coord.x)];

    }
    
};

class BigSprite : public std::vector<sf::Sprite*>{
    public:

    void print(sf::RenderWindow& window){
        for(auto s:*this)
        {
            window.draw(*s);
        }
    }

    void setPos(std::vector<sf::Vector2f> coord){
        for(int i = 0; i<4; i++){
            (*(*this)[i]).setPosition(coord[i]);
        }
    }

    void move(sf::Vector2f dl){
        for(auto s:*this){
            s->move(dl);
        }
    }
};

class Background;


class Square : public sf::Vector2i{
    public:
    static std::vector<sf::Texture> textures;
    int id;
    sf::Sprite sprite;

    Square(int id) : id{id}, sprite(textures[id])
    {
    }

    static void initTextures(){
        for (const char* name : {"I", "T", "L", "J", "S", "Z", "O"}) {
            sf::Texture square;
            const std::string path = std::string("textures/squares/") + name + ".png";
            if (!square.loadFromFile(path)) {
                std::cerr << "Could not load " << path << std::endl;
            }
            textures.push_back(std::move(square));
        }
    }
    void operator=(sf::Vector2f pos){
        x = pos.x/cellSize;
        y = pos.y/cellSize;
        sprite.setPosition(pos);
    }



    void operator=(sf::Vector2i pos){
        x = pos.x;
        y = pos.y;
        sprite.setPosition(static_cast<sf::Vector2f>(pos*cellSize));
    }

    bool isIn(std::vector<Square*>& list){
        return list.end() != std::find_if(list.begin(), list.end(), [this](Square* c){return ((c->x == x)&(c->y == y));});
    }

    
};


class Piece {

    public:

    int orientation;
    bool onBackground;
    int id;
    std::vector<Square*> squares;
    BigSprite sprite;
    
    virtual std::vector<sf::Vector2i> rotate_dl()=0;

    Piece(int id) : onBackground{false}, id{id}
    {
        orientation = 0;
        for(int i=0;i<4;i++){

            Square* squarePtr = new Square(id);
            squares.push_back(squarePtr);

            sprite.push_back(&(squarePtr->sprite));
            
        }
    }
};

// I keep a full grid here, but a plain vector of the squares actually on the board
// would be enough, since each square already stores its own position.
class Background : public Grid<Square*>{

    public:
    Piece* currentPiece;
    Piece* nextPiece;
    Piece* savedPiece;
    int minxWaiting;
    int minxSaved;
    int minySaved;
    sf::Texture textureWaiting;
    std::optional<sf::Sprite> spriteWaiting;
    sf::Texture textureSaved;
    std::optional<sf::Sprite> spriteSaved;

    Background() : Grid<Square*>(gridWidth/cellSize, gridHeight/cellSize, nullptr), currentPiece{nullptr}, nextPiece{nullptr}, savedPiece{nullptr} {
        
    }

    static Background& bg() {
        static Background instance;
        return instance;
    }
    void rm(){
        for(auto c:currentPiece->squares){
            this-> operator()(*c) = nullptr;
            this->currentPiece = nullptr;
        }
    }
    void add(std::vector<Square*> squares){
        for(auto c:squares){
            this-> operator()(*c) = c;
        }
    }
    void addWaiting() {
        sf::RenderTexture renderTex({160, 160});
        renderTex.clear(sf::Color::Transparent);
        int minx = 500;
        for(auto c:nextPiece->squares){
            if (minx>c->x) {minx = c->x;}
        }

        nextPiece->sprite.move(sf::Vector2f(-minx*cellSize, 0));
        minxWaiting = minx;
        for(auto c:nextPiece->squares){
            renderTex.draw(c->sprite);
        }
        
        renderTex.display();
        textureWaiting = renderTex.getTexture();
        spriteWaiting.emplace(textureWaiting);
        if (nextPiece->id == 0){
            spriteWaiting->setScale({0.5f, 0.5f});
            spriteWaiting->setPosition({450.f, 40.f});
        }

        else if(nextPiece->id == 6){
            spriteWaiting->setScale({0.65f, 0.65f});
            spriteWaiting->setPosition({465.f, 30.f});
        }

        else {
            spriteWaiting->setScale({0.65f, 0.65f});
            spriteWaiting->setPosition({450.f, 30.f});
        }

    }
    
    void addSaved() {
        sf::RenderTexture renderTex({160, 160});
        renderTex.clear(sf::Color::Transparent);
        int minx = 500;
        int miny = 900;
        for(auto c:savedPiece->squares){
            if (minx>c->x) {minx = c->x;}
            if (miny>c->y) {miny = c->y;}
        }

        savedPiece->sprite.move(sf::Vector2f(-minx*cellSize, -miny*cellSize));
        minxSaved = minx;
        minySaved = miny;
        for(auto c:savedPiece->squares){
            renderTex.draw(c->sprite);
        }
        
        renderTex.display();
        textureSaved = renderTex.getTexture();
        spriteSaved.emplace(textureSaved);
        if (savedPiece->id == 0){
            spriteSaved->setScale({0.5f, 0.5f});
            spriteSaved->setPosition({-130.f, 30.f});
        }

        else if(savedPiece->id == 6){
            spriteSaved->setScale({0.65f, 0.65f});
            spriteSaved->setPosition({-120.f, 25.f});
        }

        else {
            spriteSaved->setScale({0.65f, 0.65f});
            spriteSaved->setPosition({-130.f, 30.f});
        }

    }

    bool testPiece(std::vector<Square*>& squares) {
        Square* newPos;
        for(auto pos_ptr:squares) {
            auto& pos = *pos_ptr;

            if (pos.y < 0 | pos.x < 0 | pos.x > (lx-1) | pos.y > (ly-1)){
                return false;
            }
            newPos = this->operator()(static_cast<int>(pos.x), static_cast<int>(pos.y));
            if ((newPos != nullptr))
            {
                if(std::find(squares.begin(), squares.end(), newPos) ==squares.end()){

                
                return false;
                }
            }
            
        }
        return true;
    }
    

    bool movePiece(const sf::Vector2i dl){
        // Copies sprites around: not great, revisit if it lags
        if(currentPiece == nullptr){
            return false;
        }
        else{
        

        for(auto c:currentPiece->squares){
            *c = *c + dl;
        }
        bool possible = testPiece(currentPiece->squares);
        for(auto c:currentPiece->squares){
            *c = *c - dl;
        }
        if (possible){
            for (auto c_ptr:currentPiece->squares){
                this->operator()(*c_ptr) = nullptr;
            }
            for (auto c_ptr:currentPiece->squares){
                Square& c = *c_ptr;
                
                c = c+dl;
                this->operator()(c) = &c;
            }
        }
       
        return possible;
        }
    }

    bool movePiece(const std::vector<sf::Vector2i> dl){
        if(currentPiece == nullptr){
            return false;
        }
        else{
        
        Square* c;
        for(int i = 0; i<4; i++){
            c = currentPiece->squares[i];
            *c = *c + dl[i];
        }
        bool possible = testPiece(currentPiece->squares);

        for(int i = 0; i<4; i++){
            c = currentPiece->squares[i];
            *c = *c - dl[i];
        }
        if (possible){
            for (auto c_ptr:currentPiece->squares){
                this->operator()(*c_ptr) = nullptr;
            }
            for(int i = 0; i<4; i++){
                c = currentPiece->squares[i];
                
                *c = *c + dl[i];
                this->operator()(*c) = c;
            }
        }
       
        return possible;
        }
    }

    void print(sf::RenderWindow& window){
        for(int i = 0; i<lx; i++){
            for(int j = 0; j<ly; j++){
                if(this->operator()(i, j) != nullptr){
                window.draw(this->operator()(i, j)->sprite);
                }
            }
        }
    }

    
};

class Tpiece : public Piece {
    public:
    Tpiece() : Piece(1) {
        sf::Vector2i centre(gridWidth/2/cellSize, 0 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({0, 1});
        *(this->squares[2]) = centre+sf::Vector2i({1, 0});
        *(this->squares[3]) = centre+sf::Vector2i({-1, 0});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {-1, 1}, {1, -1}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, -1}, {1, 1}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {1, -1}, {-1, 1}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {1, 1}, {-1, -1}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};

class Lpiece : public Piece {
    public:
    Lpiece() : Piece(2) {
        sf::Vector2i centre(gridWidth/2/cellSize, 0 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({-1, 1});
        *(this->squares[2]) = centre+sf::Vector2i({1, 0});
        *(this->squares[3]) = centre+sf::Vector2i({-1, 0});

    }
    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 0}, {0, -2}, {-1, 1}, {1, -1}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{0, 0}, {2, 0}, {-1, -1}, {1, 1}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, 0}, {0, 2}, {1, -1}, {-1, 1}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{0, 0}, {-2, 0}, {1, 1}, {-1, -1}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};

class Ipiece : public Piece {
    public:
    Ipiece() : Piece(0) {
        sf::Vector2i centre(gridWidth/2/cellSize, 0 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({1, 0});
        *(this->squares[2]) = centre+sf::Vector2i({-1, 0});
        *(this->squares[3]) = centre+sf::Vector2i({-2, 0});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 1}, {-1, 2}, {1, 0}, {2, -1}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{-1, 0}, {-2, -1}, {0, 1}, {1, 2}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, -1}, {1, -2}, {-1, 0}, {-2, 1}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{1, 0}, {2, 1}, {0, -1}, {-1, -2}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};


class Jpiece : public Piece {
    public:
    Jpiece() : Piece(3) {
        sf::Vector2i centre(gridWidth/2/cellSize, 0 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({-1, 0});
        *(this->squares[2]) = centre+sf::Vector2i({1, 0});
        *(this->squares[3]) = centre+sf::Vector2i({1, 1});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, 1}, {-2, 0}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {-1, -1}, {0, -2}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {1, -1}, {2, 0}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {1, 1}, {0, 2}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};


class Spiece : public Piece {
    public:
    Spiece() : Piece(4) {
        sf::Vector2i centre(gridWidth/2/cellSize, 1 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({-1, 0});
        *(this->squares[2]) = centre+sf::Vector2i({0, -1});
        *(this->squares[3]) = centre+sf::Vector2i({1, -1});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {1, 1}, {0, 2}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {-1, 1}, {-2, 0}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {-1, -1}, {0, -2}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {1, -1}, {2, 0}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};


class Zpiece : public Piece {
    public:
    Zpiece() : Piece(5) {
        sf::Vector2i centre(gridWidth/2/cellSize, 1 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({1, 0});
        *(this->squares[2]) = centre+sf::Vector2i({0, -1});
        *(this->squares[3]) = centre+sf::Vector2i({-1, -1});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (orientation==0){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {1, 1}, {2, 0}};
        }
        if (orientation==1){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {-1, 1}, {0, 2}};
        }
        if (orientation==2){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, -1}, {-2, 0}};
        }
        if (orientation==3){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {1, -1}, {0, -2}};
        }
        else{
            return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        }
    }
};


class Opiece : public Piece {
    public:
    Opiece() : Piece(6) {
        sf::Vector2i centre(gridWidth/2/cellSize, 0 );
        *(this->squares[0]) = centre;
        *(this->squares[1]) = centre+sf::Vector2i({0, 1});
        *(this->squares[2]) = centre+sf::Vector2i({-1, 0});
        *(this->squares[3]) = centre+sf::Vector2i({-1, 1});
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        
    }
};


std::vector<sf::Texture> Square::textures;






int main() {



    Square::initTextures();
    sf::Font font;
    if (!font.openFromFile("fonts/ComicNeue-Bold.ttf")) {
        return -1;
    }

    ShapeRegistrar<Ipiece> regI(0);
    ShapeRegistrar<Tpiece> regT(1);
    ShapeRegistrar<Lpiece> regL(2);
    ShapeRegistrar<Jpiece> regJ(3);
    ShapeRegistrar<Spiece> regS(4);
    ShapeRegistrar<Zpiece> regZ(5);
    ShapeRegistrar<Opiece> regO(6);
    
    ShapeFactory& factory = ShapeFactory::instance();

    srand(time(NULL));
    float lap = 400;
    int moveDelay = 150;
    int rotateDelay = 180;
    int fallDelay = lap/8;
    int saveDelay = 200;

    int score = 0;
    int level = 1;
    int clearedLines = 0;
    sf::Vector2i moveDirection(0, 0);
    std::random_device randomSeed;
    std::mt19937 rng(randomSeed());
    std::uniform_int_distribution<int> randPiece(0,6);
    
    sf::Texture backgroundTexture;
    if (!backgroundTexture.loadFromFile("textures/background.png")) {
        return -1;
    }

    int winWidth = backgroundTexture.getSize().x;
    int winHeight = backgroundTexture.getSize().y;
    
    sf::RenderWindow window(sf::VideoMode(backgroundTexture.getSize()), "Gustave's Super Tetris");



    sf::View view;
    view.setSize(sf::Vector2f(winWidth, winHeight));

    view.setCenter({197.f, 404.f});
    window.setView(view);

    sf::Sprite bgSprite(backgroundTexture);
    bgSprite.setPosition({-353.f, -96.f});

    bool onGround;
    int groundCounter = 0;
    sf::Text scoreText(font, std::to_string(score));
    scoreText.setPosition({460.f, 150.f});
    scoreText.setFillColor(sf::Color::Black);

    scoreText.setCharacterSize(32);
    sf::Text levelText(font, std::to_string(level));
    levelText.setPosition({460.f, 215.f});
    levelText.setFillColor(sf::Color::Black);
    levelText.setCharacterSize(32);
    Background& b = Background::bg();
    std::vector<Square*> emptyRow(b.lx, nullptr);
    b.currentPiece = factory.createShape(rand()%7);
    b.add(b.currentPiece->squares);
    b.nextPiece = factory.createShape(rand()%7);
    b.spriteWaiting.reset();
    b.textureWaiting = sf::Texture();
    b.addWaiting();

    // Redraws the whole frame from scratch. It must run every frame: the back buffer
    // is not preserved between two display() calls (on Windows it alternates between
    // two buffers), so drawing only what changed makes the screen flicker.
    auto drawScene = [&]() {
        window.clear(sf::Color::White);
        window.draw(bgSprite);
        scoreText.setString(std::to_string(score));
        levelText.setString(std::to_string(level));
        window.draw(scoreText);
        window.draw(levelText);
        b.print(window);
        if (b.spriteWaiting) window.draw(*b.spriteWaiting);
        if (b.spriteSaved) window.draw(*b.spriteSaved);
    };

    sf::Clock clock;
    sf::Clock moveClock;
    sf::Clock fallClock;
    sf::Clock rotateClock;
    sf::Clock saveClock;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        if (saveClock.getElapsedTime().asMilliseconds() > saveDelay) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
                saveClock.restart();
                // Take the current piece off the board
                Piece* heldPiece = b.currentPiece;
                const int heldId = heldPiece->id;
                b.rm();
                for(auto c:heldPiece->squares){
                    delete c;
                }
                delete heldPiece;

                if(b.savedPiece == nullptr){
                    // Nothing held yet: play the next piece
                    b.nextPiece->sprite.move(sf::Vector2f(b.minxWaiting*cellSize, 0));
                    b.currentPiece = b.nextPiece;
                    b.add(b.currentPiece->squares);
                    b.nextPiece = factory.createShape(rand()%7);
                    b.addWaiting();
                }
                else{
                    // Swap with the held piece
                    const int newId = b.savedPiece->id;
                    for(auto c:b.savedPiece->squares){
                        delete c;
                    }
                    delete b.savedPiece;
                    b.currentPiece = factory.createShape(newId);
                    b.add(b.currentPiece->squares);
                }

                // Hold a fresh piece of the same type, in its spawn orientation, so the
                // preview always fits its box (a rotated piece could overflow it)
                b.savedPiece = factory.createShape(heldId);
                b.addSaved();
            }
        }

        moveDirection = {0, 0};
        if (moveClock.getElapsedTime().asMilliseconds() > moveDelay) {
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
                moveDirection.x = -1;
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
                moveDirection.x = 1;
            }
        }
        if(fallClock.getElapsedTime().asMilliseconds() > fallDelay){
             if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
                
                moveDirection.y = 1;
            }
            }

            if (moveDirection.x != 0 || moveDirection.y != 0) {
                if(moveDirection.x ==0){
                    fallClock.restart(); // Restart the timer after a move
                }
                else if(moveDirection.y ==0){
                    moveClock.restart(); // Restart the timer after a move
                }
                else {
                    moveClock.restart(); // Restart the timer after a move
                    fallClock.restart(); // Restart the timer after a move

                }
                b.movePiece(moveDirection);
            }
        

        if (rotateClock.getElapsedTime().asMilliseconds() > rotateDelay) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
                rotateClock.restart();
                if (b.movePiece(b.currentPiece->rotate_dl())){
                    b.currentPiece->orientation= (b.currentPiece->orientation + 1)%4;
                }
            }
        
        }


        if (clock.getElapsedTime().asMilliseconds() >= lap) {
        clock.restart();
            
            

            onGround  = !(b.movePiece({0, 1})); 
            if(onGround){
            
            if (groundCounter == 2){
                // The piece has landed: its squares stay in the grid, the piece itself is done
                score += 5;
                groundCounter = 0;
                std::set<int> ySet;
                for(auto c:b.currentPiece->squares){
                    ySet.insert(c->y);
                }
                delete b.currentPiece;
                b.currentPiece = nullptr;

                // Clear the full rows (only rows touched by the piece can be full)
                int rowsCleared = 0;
                bool rowIsFull;
                for(auto j:ySet){
                    rowIsFull = true;
                    for(int i = 0; i<b.lx; i++){
                        rowIsFull = rowIsFull && (b(i, j) != nullptr);
                        if (!rowIsFull){break;}
                    }
                    if (rowIsFull){
                        rowsCleared++;
                        for(int i = 0; i<b.lx; i++){
                            delete b(i, j);
                        }
                        b.cells.erase(b.cells.begin() + j*b.lx, b.cells.begin() + (j+1)*b.lx);
                        b.cells.insert(b.cells.begin(), emptyRow.begin(), emptyRow.end());
                    }
                }

                if (rowsCleared>0){
                    score += level*rowsCleared*(100+200*(rowsCleared > 1)+200*(rowsCleared > 2)+300*(rowsCleared == 4));
                    clearedLines+=rowsCleared;
                    if (clearedLines > 9){
                        clearedLines-=10;
                        level+=1;
                        // Fall delay: 400 ms at level 1, 15% faster each level, never below 50 ms
                        lap = std::max(50.0, 400.0 * pow(0.85, level-1));
                        fallDelay = lap/8;

                    }
                    // Each square stores its own position: put every square back in sync
                    // with the cell it now occupies. Shifting them all by rowsCleared would
                    // be wrong when the cleared rows are not adjacent.
                    for(int j = 0; j<b.ly; j++){
                        for(int i = 0; i<b.lx; i++){
                            Square* c = b(i, j);
                            if (c!=nullptr) {
                                *c = sf::Vector2i(i, j);
                            }
                        }
                    }
                }

                // Spawn the next piece, or end the game if there is no room for it
                if(!(b.testPiece(b.nextPiece->squares))){
                    // Game over: draw the final board, then the overlay on top of it
                    drawScene();
                    sf::RectangleShape endOverlay(sf::Vector2f(400, 440));
                    endOverlay.setPosition(sf::Vector2f(0, 5*cellSize));
                    endOverlay.setFillColor(sf::Color(0x666676CF));
                    window.draw(endOverlay);
                    sf::Text endMessage(font);
                    endMessage.setString("  Game\n  over!\n Score:\n      " + std::to_string(score));
                    endMessage.setFillColor(sf::Color(0xE5E5F3E1));
                    endMessage.setPosition(sf::Vector2f(35, 6*cellSize));
                    endMessage.setCharacterSize(70);

                    window.draw(endMessage);
                    window.display();
                    sf::sleep(sf::seconds(3));
                    window.close();
                    break;
                }
                b.nextPiece->sprite.move(sf::Vector2f(b.minxWaiting*cellSize, 0));
                b.currentPiece = b.nextPiece;
                b.add(b.currentPiece->squares);
                b.nextPiece = factory.createShape(rand()%7);
                b.addWaiting();
            }
            else {
                groundCounter++;
            }
            }
            else if (groundCounter > 0) {
                groundCounter = 0;

            }
        }

        drawScene();
        window.display();

    }

    for(int i = 0; i<b.lx; i++){
        for(int j; j<b.ly; j++){
            delete b(i, j);
        }
    }
    for(int i = 0; i<4; i++){
        if(b.currentPiece != nullptr){

        delete b.currentPiece->squares[i];
        }
        if(b.nextPiece != nullptr){

            delete b.nextPiece->squares[i];

        }
        if(b.savedPiece != nullptr){

        delete b.savedPiece->squares[i];

        }
    }

    delete b.currentPiece;
    delete b.savedPiece;
    delete b.nextPiece;


    return 0;
}
    




