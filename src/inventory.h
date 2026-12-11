#pragma once

#include "scene.h"

#include <optional>

namespace thiefs_road {

enum class Item { camera, tools, safe, computer, lamp, radio, count };

struct Loot {
    Item _kind;
    const char* _name;
    int _kilograms;
    int _dollars;
    Vector2 _origin;
    Vector2 _position;
    bool _carried{};
    bool _on_display{true};
};

class Inventory final {
public:
    Inventory() { reset(); }
    void reset();
    [[nodiscard]] int weight() const;
    [[nodiscard]] int value() const;
    [[nodiscard]] bool powered(Item item) const;
    [[nodiscard]] std::optional<Item> nearby(Vector2 point, std::span<const scene::Block> blocks) const;
    [[nodiscard]] const Loot& get(Item item) const { return _loot[static_cast<std::size_t>(item)]; }
    void take(Item item);
    void select(int direction);
    [[nodiscard]] bool drop(Vector2 point, Vector2 forward, std::span<const scene::Block> blocks);
    void draw_items(std::optional<Item> highlighted) const;
    void draw_panel(bool blocked) const;

private:
    std::array<Loot, static_cast<std::size_t>(Item::count)> _loot;
    std::optional<Item> _selected;
};

}  // namespace thiefs_road
