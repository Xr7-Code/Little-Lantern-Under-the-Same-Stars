#ifndef LL_INVENTORY_H
#define LL_INVENTORY_H

#include "../world/blocks.h"

typedef struct {
    uint8_t mat;
    int32_t count;
} InventorySlot;

#define INVENTORY_SLOTS 9

typedef struct Inventory {
    InventorySlot slots[INVENTORY_SLOTS];
} Inventory;

void inventory_init(Inventory* inv);
bool inventory_add(Inventory* inv, Material m, int32_t count);
bool inventory_take(Inventory* inv, Material m, int32_t count);
Material inventory_selected(const Inventory* inv, int selected);
int inventory_count(const Inventory* inv, Material m);

#define ITEM_BERRY MAT_CLOTH_RED
#define ITEM_APPLE MAT_LEAVES_APPLE

#endif
