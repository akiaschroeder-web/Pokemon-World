#ifndef GUARD_SHOP_H
#define GUARD_SHOP_H

extern struct ItemSlot gMartPurchaseHistory[3];

void CreatePokemartMenu(const u16 *itemsForSale);
void CreatePokemartBuyMenu(const u16 *itemsForSale, void (*callback)(void));
void CreatePricedMartBuyMenu(const u16 *itemsForSale, const u16 *prices, bool32 bp, void (*callback)(void));
void CreateDecorationShop1Menu(const u16 *itemsForSale);
void CreateDecorationShop2Menu(const u16 *itemsForSale);
void CB2_ExitSellMenu(void);

#endif // GUARD_SHOP_H
