#include <iostream>
#include <unordered_map>
#include <functional>
#include <string>
#include <stdexcept>

class Piece;
class Tpiece;

// Factory class
class ShapeFactory {
public:
    using CreateFunction = std::function<Piece*()>;

    // Delete all constructors for singleton 
    ShapeFactory(const ShapeFactory&) = delete;
    ShapeFactory& operator=(const ShapeFactory&) = delete;
    ShapeFactory(ShapeFactory&&) = delete;
    ShapeFactory& operator=(ShapeFactory&&) = delete;

    static ShapeFactory& instance() {
        static ShapeFactory factoryInstance;
        return factoryInstance;
    }

    void registerShape(const int id, CreateFunction createFunc) {
        registry[id] = createFunc;
    }

    // Create a Piece from a keyword
    Piece* createShape(const int& id) const {
        if (registry.find(id) != registry.end()) {
            return registry.at(id)();
        }
        throw std::runtime_error("Piece not found: " + std::to_string(id));
    }

private:
    ShapeFactory() = default; 
    ~ShapeFactory() = default;

    std::unordered_map<int, CreateFunction> registry;
};

// Helper class for automatic registration
template <typename T>
class ShapeRegistrar {
public:
    ShapeRegistrar(const int& id) {
        ShapeFactory::instance().registerShape(id, []() -> Piece* {
            return new T();
        });
    }
};

