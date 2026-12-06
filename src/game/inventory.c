#include "inventory.h"

void inventory_init(Inventory* inv) {
    memset(inv, 0, sizeof(*inv));
    inv->slots[0] = (InventorySlot){MAT_OAK_PLANKS, 128};
    inv->slots[1] = (InventorySlot){MAT_STONE, 128};
    inv->slots[2] = (InventorySlot){MAT_GLASS, 64};
    inv->slots[3] = (InventorySlot){MAT_TORCH, 64};
    inv->slots[4] = (InventorySlot){MAT_LANTERN, 32};
    inv->slots[5] = (InventorySlot){MAT_LOG_OAK, 64};
    inv->slots[6] = (InventorySlot){MAT_ROOF_WOOD, 64};
    inv->slots[7] = (InventorySlot){MAT_LEAVES_APPLE, 16};
    inv->slots[8] = (InventorySlot){MAT_SLEEPSACK, 8};
}

bool inventory_add(Inventory* inv, Material m, int32_t count) {
    if (m == MAT_AIR || count <= 0) return false;
    for (int i = 0; i < INVENTORY_SLOTS; i++)
        if (inv->slots[i].mat == m) {
            inv->slots[i].count += count;
            return true;
        }
    for (int i = 0; i < INVENTORY_SLOTS; i++)
        if (inv->slots[i].count == 0) {
            inv->slots[i].mat = (uint8_t)m;
            inv->slots[i].count = count;
            return true;
        }
    return false;
}

bool inventory_take(Inventory* inv, Material m, int32_t count) {
    for (int i = 0; i < INVENTORY_SLOTS; i++)
        if (inv->slots[i].mat == m && inv->slots[i].count >= count) {
            inv->slots[i].count -= count;
            return true;
        }
    return false;
}

Material inventory_selected(const Inventory* inv, int selected) {
    if (selected < 0 || selected >= INVENTORY_SLOTS) return MAT_AIR;
    return (Material)inv->slots[selected].mat;
}

int inventory_count(const Inventory* inv, Material m) {
    for (int i = 0; i < INVENTORY_SLOTS; i++)
        if (inv->slots[i].mat == m) return inv->slots[i].count;
    return 0;
}
