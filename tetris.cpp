//ecrire dans le terminal export LIBGL_ALWAYS_SOFTWARE=1 
// commande de compilation : g++ -o tetris tetris.cpp -lsfml-graphics -lsfml-window -lsfml-system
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
static int casSize = 40;




template <typename T>
class Grille {

    public:
    int lx;
    int ly;
    std::vector<T> contenu;

    Grille(int lx, int ly, T nb) : lx{lx}, ly{ly}, contenu{std::vector<T> (lx*ly, nb)} {};

    T& operator()(int i, int j) {
        return this->contenu[j*lx+i];

    }

    T& operator()(sf::Vector2i coord) {
        return this->contenu[(coord.y)*lx+(coord.x)];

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


class Carre : public sf::Vector2i{
    public:
    static std::vector<sf::Texture> textures;
    int id;
    sf::Sprite sprite;

    Carre(int id) : id{id}, sprite(textures[id])
    {
    }

    static void initTextures(){
        for (const char* nom : {"I", "T", "L", "J", "S", "Z", "O"}) {
            sf::Texture carre;
            const std::string chemin = std::string("textures/carres/") + nom + ".png";
            if (!carre.loadFromFile(chemin)) {
                std::cerr << "Impossible de charger " << chemin << std::endl;
            }
            textures.push_back(std::move(carre));
        }
    }
    void operator=(sf::Vector2f pos){
        x = pos.x/casSize;
        y = pos.y/casSize;
        sprite.setPosition(pos);
    }



    void operator=(sf::Vector2i pos){
        x = pos.x;
        y = pos.y;
        sprite.setPosition(static_cast<sf::Vector2f>(pos*casSize));
    }

    // Carre operator+(sf::Vector2i c){
    //     Carre c_temp;
    //     c_temp.x = this->x + c.x;
    //     c_temp.y = this->y + c.y;
    //     return c_temp;        
    // }

    bool isin(std::vector<Carre*>& li){
        return li.end() != std::find_if(li.begin(), li.end(), [this](Carre* c){return ((c->x == x)&(c->y == y));});
    }

    
};


class Piece {

    public:

    // static std::vector<Piece> listePiece;
    int sens;
    bool surBg;
    int id;
    // Carre carre;
    std::vector<Carre*> carres;
    BigSprite sprite;
    
    virtual std::vector<sf::Vector2i> rotate_dl()=0;

    Piece(int id) : id{id}, surBg{false} // , sf::Vector2f centre = {gridHeight, (gridWidth/2)}
    {
        sens = 0;
        for(int i=0;i<4;i++){

            Carre* carrePtr = new Carre(id);
            carres.push_back(carrePtr);

            sprite.push_back(&(carrePtr->sprite));
            
        }
    }



    // std::vector<sf::Vector2f>::iterator begin(){
    //     return cases.begin();
    // }

    // std::vector<sf::Vector2f>::iterator end(){
    //         return cases.end();
    // }    

    

    
};

// En fait je garde une grille mais je pourrais juste vaoir un vecteur où je stocke les carrés effectivement présents
// étant donné que chacun stocke sa position.
class Background : public Grille<Carre*>{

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

    Background() : Grille<Carre*>(gridWidth/casSize, gridHeight/casSize, nullptr), currentPiece{nullptr}, nextPiece{nullptr}, savedPiece{nullptr} {
        
    }

    static Background& bg() {
        static Background instance;
        return instance;
    }
    // faux et inutile ?
    // bool testPiece(std::vector<Carre>& carres) {
    //     for(auto& pos:carres) {
    //         if ((this->operator()(static_cast<int>(pos.x), static_cast<int>(pos.y)) != nullptr)
    //             &(std::find((*currentPiece).carres.begin(), (*currentPiece).carres.end(), &pos) == (*currentPiece).carres.end()))
    //         {
    //             return false;
    //         }
    //         if (pos.y < 0 | pos.x < 0 | pos.x > (lx-1) | pos.y > ly){
    //             return false;
    //         }
    //     }
    //     return true;
    // }

    void rm(){
        for(auto c:currentPiece->carres){
            this-> operator()(*c) = nullptr;
            this->currentPiece = nullptr;
        }
    }
    void add(std::vector<Carre*> carres){
        for(auto c:carres){
            this-> operator()(*c) = c;
        }
    }
    void addWaiting() {
        sf::RenderTexture rentexture({160, 160});
        rentexture.clear(sf::Color::Transparent);
        int minx = 500;
        for(auto c:nextPiece->carres){
            if (minx>c->x) {minx = c->x;}
        }

        nextPiece->sprite.move(sf::Vector2f(-minx*casSize, 0));
        minxWaiting = minx;
        for(auto c:nextPiece->carres){
            rentexture.draw(c->sprite);
        }
        
        rentexture.display();
        textureWaiting = rentexture.getTexture();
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
        sf::RenderTexture rentexture({160, 160});
        rentexture.clear(sf::Color::Transparent);
        int minx = 500;
        int miny = 900;
        for(auto c:savedPiece->carres){
            if (minx>c->x) {minx = c->x;}
            if (miny>c->y) {miny = c->y;}
        }

        savedPiece->sprite.move(sf::Vector2f(-minx*casSize, -miny*casSize));
        minxSaved = minx;
        minySaved = miny;
        for(auto c:savedPiece->carres){
            rentexture.draw(c->sprite);
        }
        
        rentexture.display();
        textureSaved = rentexture.getTexture();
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

    bool testPiece(std::vector<Carre*>& carres) {
        Carre* nouvellePos;
        for(auto pos_ptr:carres) {
            auto& pos = *pos_ptr;

            if (pos.y < 0 | pos.x < 0 | pos.x > (lx-1) | pos.y > (ly-1)){
                return false;
            }
            nouvellePos = this->operator()(static_cast<int>(pos.x), static_cast<int>(pos.y));
            if ((nouvellePos != nullptr))
            {
                if(std::find(carres.begin(), carres.end(), nouvellePos) ==carres.end()){

                
                return false;
                }
            }
            
        }
        return true;
    }
    

    bool movePiece(const sf::Vector2i dl){
        // copie de Sprites. Pas ouf, à revoir si lag
        if(currentPiece == nullptr){
            return false;
        }
        else{
        

        for(auto c:currentPiece->carres){
            *c = *c + dl;
        }
        bool possible = testPiece(currentPiece->carres);
        for(auto c:currentPiece->carres){
            *c = *c - dl;
        }
        if (possible){
            for (auto c_ptr:currentPiece->carres){
                this->operator()(*c_ptr) = nullptr;
            }
            for (auto c_ptr:currentPiece->carres){
                Carre& c = *c_ptr;
                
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
        
        Carre* c;
        for(int i = 0; i<4; i++){
            c = currentPiece->carres[i];
            *c = *c + dl[i];
        }
        bool possible = testPiece(currentPiece->carres);

        for(int i = 0; i<4; i++){
            c = currentPiece->carres[i];
            *c = *c - dl[i];
        }
        if (possible){
            for (auto c_ptr:currentPiece->carres){
                this->operator()(*c_ptr) = nullptr;
            }
            for(int i = 0; i<4; i++){
                c = currentPiece->carres[i];
                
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
                // auto a = this->operator()(i, j)->sprite.getPosition();
                // auto b = this->operator()(i, j)->sprite.getPosition();
                // sf::RectangleShape test(sf::Vector2f({10, 10}));
                // test.setPosition(155, 595);
                // window.draw(test);
                // int k = 1;
                // window.display();
                }
            }
        }
        // window.display();
    }

    
};

class Tpiece : public Piece {
    public:
    Tpiece() : Piece(1) {
        sf::Vector2i centre(gridWidth/2/casSize, 0 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({0, 1});
        *(this->carres[2]) = centre+sf::Vector2i({1, 0});
        *(this->carres[3]) = centre+sf::Vector2i({-1, 0});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {-1, 1}, {1, -1}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, -1}, {1, 1}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {1, -1}, {-1, 1}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 0 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({-1, 1});
        *(this->carres[2]) = centre+sf::Vector2i({1, 0});
        *(this->carres[3]) = centre+sf::Vector2i({-1, 0});
        // Background::bg().add(carres);

    }
    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 0}, {0, -2}, {-1, 1}, {1, -1}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{0, 0}, {2, 0}, {-1, -1}, {1, 1}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, 0}, {0, 2}, {1, -1}, {-1, 1}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 0 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({1, 0});
        *(this->carres[2]) = centre+sf::Vector2i({-1, 0});
        *(this->carres[3]) = centre+sf::Vector2i({-2, 0});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 1}, {-1, 2}, {1, 0}, {2, -1}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{-1, 0}, {-2, -1}, {0, 1}, {1, 2}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, -1}, {1, -2}, {-1, 0}, {-2, 1}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 0 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({-1, 0});
        *(this->carres[2]) = centre+sf::Vector2i({1, 0});
        *(this->carres[3]) = centre+sf::Vector2i({1, 1});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, 1}, {-2, 0}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {-1, -1}, {0, -2}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {1, -1}, {2, 0}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 1 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({-1, 0});
        *(this->carres[2]) = centre+sf::Vector2i({0, -1});
        *(this->carres[3]) = centre+sf::Vector2i({1, -1});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {1, 1}, {0, 2}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{0, 0}, {1, 1}, {-1, 1}, {-2, 0}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {-1, -1}, {0, -2}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 1 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({1, 0});
        *(this->carres[2]) = centre+sf::Vector2i({0, -1});
        *(this->carres[3]) = centre+sf::Vector2i({-1, -1});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        if (sens==0){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, 1}, {1, 1}, {2, 0}};
        }
        if (sens==1){
            return std::vector<sf::Vector2i> {{0, 0}, {-1, -1}, {-1, 1}, {0, 2}};
        }
        if (sens==2){
            return std::vector<sf::Vector2i> {{0, 0}, {1, -1}, {-1, -1}, {-2, 0}};
        }
        if (sens==3){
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
        sf::Vector2i centre(gridWidth/2/casSize, 0 );
        *(this->carres[0]) = centre;
        *(this->carres[1]) = centre+sf::Vector2i({0, 1});
        *(this->carres[2]) = centre+sf::Vector2i({-1, 0});
        *(this->carres[3]) = centre+sf::Vector2i({-1, 1});
        // Background::bg().add(carres);
    }

    virtual std::vector<sf::Vector2i> rotate_dl() override {
        return std::vector<sf::Vector2i> {{0, 0},{0, 0},{0, 0},{0, 0}};
        
    }
};


std::vector<sf::Texture> Carre::textures;






int main() {



    Carre::initTextures();
    sf::Font police;
    if (!police.openFromFile("fonts/ComicNeue-Bold.ttf")) {
        return -1;
    }

    ShapeRegistrar<Ipiece> regI(0);
    ShapeRegistrar<Tpiece> regT(1);
    ShapeRegistrar<Lpiece> regL(2);
    ShapeRegistrar<Jpiece> regJ(3);
    ShapeRegistrar<Spiece> regS(4);
    ShapeRegistrar<Zpiece> regZ(5);
    ShapeRegistrar<Opiece> regO(6);
    
    ShapeFactory& fac = ShapeFactory::instance();

    srand(time(NULL));
    float lap = 400;
    int moveDelay = 150;
    int rotateDelay = 180;
    int chuteDelay = lap/8;
    int saveDelay = 200;

    const int px = 40;
    int score = 0;
    int niveau = 1;
    int clearedLines = 0;
    const double alpha_niveau = 7.0/200.0/sqrt(10);
    sf::Vector2i directionMouvement(0, 0);
    std::random_device randomSeed;
    std::mt19937 rng(randomSeed());
    std::uniform_int_distribution<int> randPiece(0,6);
    
    sf::Texture backgroundTexture;
    sf::Texture carreTexture;
    if (!backgroundTexture.loadFromFile("textures/background.png")) {
        return -1;
    }

    int winWidth = backgroundTexture.getSize().x;
    int winHeight = backgroundTexture.getSize().y;
    
    sf::RenderWindow window(sf::VideoMode(backgroundTexture.getSize()), "Le super Tetris de Gustave");



    sf::View view;
    view.setSize(sf::Vector2f(winWidth, winHeight));

    view.setCenter({197.f, 404.f});
    window.setView(view);

    window.clear(sf::Color::White);


    sf::Sprite bgSprite(backgroundTexture);
    bgSprite.setPosition({-353.f, -96.f});
    window.draw(bgSprite);

    
    // sf::Sprite carreSprite;

    // carreSprite.setTexture(carreTexture);
    // carreSprite.setPosition(0, 0);
    // window.draw(carreSprite);
    
    // Carre ca(1);
    // ca = sf::Vector2i({5, 5});
    // Lpiece* testT = new Lpiece;
    
    

    bool testSol;
    int compteurSol = 0;
    sf::Text scoreTexte(police, std::to_string(score));
    scoreTexte.setPosition({460.f, 150.f});
    scoreTexte.setFillColor(sf::Color::Black);

    scoreTexte.setCharacterSize(32);
    sf::Text niveauTexte(police, std::to_string(niveau));
    niveauTexte.setPosition({460.f, 215.f});
    niveauTexte.setFillColor(sf::Color::Black);
    niveauTexte.setCharacterSize(32);
    Background& b = Background::bg();
    std::vector<Carre*> ligneVide(b.lx, nullptr);
    b.currentPiece = fac.createShape(rand()%7);
    b.add(b.currentPiece->carres);
    b.nextPiece = fac.createShape(rand()%7);
    b.spriteWaiting.reset();
    b.textureWaiting = sf::Texture();
    b.addWaiting();

    sf::Clock clock;
    sf::Clock moveClock;
    sf::Clock chuteClock;
    sf::Clock rotateClock;
    sf::Clock saveClock;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            // if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::Key::Down) {
            //     lap=lap*8;
            //     accelChute = false;
        // }
        
        
        }

        if (saveClock.getElapsedTime().asMilliseconds() > saveDelay) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
                saveClock.restart();
                if(b.savedPiece == nullptr){
                    b.savedPiece = b.currentPiece;
                    b.addSaved();
                    b.rm();
                    b.nextPiece->sprite.move(sf::Vector2f(b.minxWaiting*casSize, 0));
                    b.currentPiece = b.nextPiece;
                    b.add(b.currentPiece->carres);
                    b.nextPiece = fac.createShape(rand()%7); 
                    b.addWaiting();
                }
                else{
                    int idnew = b.savedPiece->id;
                    for(auto c:b.savedPiece->carres){
                        delete c;
                    }
                    delete b.savedPiece;
                    b.savedPiece = b.currentPiece;
                    b.addSaved();

                    b.rm();
                    
                    b.currentPiece = fac.createShape(idnew);
                    b.add(b.currentPiece->carres);
                    
                }
                window.draw(bgSprite);

            }
        }

        directionMouvement = {0, 0};
        if (moveClock.getElapsedTime().asMilliseconds() > moveDelay) {
            
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
                directionMouvement.x = -1;
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
                directionMouvement.x = 1;
            }
        }
        if(chuteClock.getElapsedTime().asMilliseconds() > chuteDelay){
             if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
                
                directionMouvement.y = 1;
            }
            }

            if (directionMouvement.x != 0 || directionMouvement.y != 0) {
                if(directionMouvement.x ==0){
                    chuteClock.restart(); // Réinitialise le chrono après un déplacement
                }
                else if(directionMouvement.y ==0){
                    moveClock.restart(); // Réinitialise le chrono après un déplacement
                }
                else {
                    moveClock.restart(); // Réinitialise le chrono après un déplacement
                    chuteClock.restart(); // Réinitialise le chrono après un déplacement

                }
                b.movePiece(directionMouvement);
                
                window.draw(bgSprite);

            }
        

        if (rotateClock.getElapsedTime().asMilliseconds() > rotateDelay) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
                rotateClock.restart();
                if (b.movePiece(b.currentPiece->rotate_dl())){
                    b.currentPiece->sens= (b.currentPiece->sens + 1)%4;
                }
                window.draw(bgSprite);
            }
        
        }


        if (clock.getElapsedTime().asMilliseconds() >= lap) {
        clock.restart();
            
            

            testSol  = !(b.movePiece({0, 1})); 
            if(testSol){
            
            if (compteurSol == 2){
                //la pièce est tombé
                if(!(b.testPiece(b.nextPiece->carres))){
                    //fin du jeu
                    sf::RectangleShape rectfin(sf::Vector2f(400, 440));
                    rectfin.setPosition(sf::Vector2f(0, 5*casSize));
                    rectfin.setFillColor(sf::Color(0x666676CF));
                    window.draw(rectfin);
                    sf::Text endMessage(police);
                    endMessage.setString("Vous avez \n   perdu.\n  Score :\n      " + std::to_string(score));
                    endMessage.setFillColor(sf::Color(0xE5E5F3E1));
                    endMessage.setPosition(sf::Vector2f(35, 6*casSize)); //cassSize = 40
                    endMessage.setCharacterSize(70);

                    window.draw(endMessage);
                    window.display();
                    sf::sleep(sf::seconds(3));
                    window.close();
                    break;
                }
                score += 5;
                compteurSol = 0;
                std::set<int> ySet;
                for(auto c:b.currentPiece->carres){
                    ySet.insert(c->y);
                }
                
                b.nextPiece->sprite.move(sf::Vector2f(b.minxWaiting*casSize, 0));
                
                
                delete b.currentPiece;
                b.currentPiece = b.nextPiece;
                b.add(b.currentPiece->carres);
                b.nextPiece = fac.createShape(rand()%7); 
                b.addWaiting();
                int ligneSuppr = 0;
                int maxLigneSuppr = 0;
                bool test_lignePleine;
                for(auto j:ySet){
                    test_lignePleine = true;
                    for(int i = 0; i<b.lx; i++){
                        test_lignePleine = test_lignePleine && (b(i, j) != nullptr);
                        if (!test_lignePleine){break;}
                    }
                    if (test_lignePleine){
                        ligneSuppr++;
                        for(int i = 0; i<b.lx; i++){
                            delete b(i, j);
                        }
                        b.contenu.erase(b.contenu.begin() + j*b.lx, b.contenu.begin() + (j+1)*b.lx);
                        b.contenu.insert(b.contenu.begin(), ligneVide.begin(), ligneVide.end());
                        if (j>maxLigneSuppr){
                            maxLigneSuppr = j;
                        }
                    }
                }

                if (ligneSuppr>0){
                    score += niveau*ligneSuppr*(100+200*(ligneSuppr > 1)+200*(ligneSuppr > 2)+300*(ligneSuppr == 4));
                    clearedLines+=ligneSuppr;
                    if (clearedLines > 9){
                        clearedLines-=10;
                        niveau+=1;
                        // vitesse de chute (cases/ms) : 1/400 au niveau 1, +7/1800 par niveau ; le délai est son inverse
                        lap = 1.0 / (7.0/1800.0*(niveau-1) + 1.0/400.0);
                        chuteDelay = lap/8;

                    }
                for(int j = 0; j<=maxLigneSuppr; j++){
                    
                    for(int i = 0; i<b.lx; i++){
                        Carre* c = b(i, j);
                        if (c!=nullptr) {
                            *c = *c + sf::Vector2i({0, ligneSuppr});
                        }
                    }
                }
            }
            


            }
            else {
                compteurSol++;
            }
            }
            else if (compteurSol > 0) {
                compteurSol = 0;
            
            }
            window.draw(bgSprite);
            
        }

        scoreTexte.setString(std::to_string(score));
        niveauTexte.setString(std::to_string(niveau));
        window.draw(scoreTexte);
        window.draw(niveauTexte);
        b.print(window);
        if (b.spriteWaiting) window.draw(*b.spriteWaiting);
        if (b.spriteSaved) window.draw(*b.spriteSaved);

        window.display();

    }

    for(int i = 0; i<b.lx; i++){
        for(int j; j<b.ly; j++){
            delete b(i, j);
        }
    }
    for(int i = 0; i<4; i++){
        if(b.currentPiece != nullptr){

        delete b.currentPiece->carres[i];
        }
        if(b.nextPiece != nullptr){

            delete b.nextPiece->carres[i];

        }
        if(b.savedPiece != nullptr){

        delete b.savedPiece->carres[i];

        }
    }

    delete b.currentPiece;
    delete b.savedPiece;
    delete b.nextPiece;


    return 0;
}
    




