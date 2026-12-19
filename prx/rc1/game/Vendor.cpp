#include <lib/shk.h>
#include <lib/types.h>
#include "rc1/game/Moby.h"
#include "rc1/game/Vendor.h"
#include <rc1/rc1.h>

using namespace vendor_game;

//-----------------------------------------------------------------------------------------

typedef struct CUSTOM_VENDOR_ITEM {
    int idx;
    int icon;
    int helpid;
    int oClass;
    int baseprice;
    int discount;
} CUSTOM_VENDOR_ITEM;

// Only 12 items in the vendor registry table, so we only register 12 custom items.
// If we wanted to allow for registering more items it would cause SO MANY ISSUES. SO WE WILL STAY COMFORTABLY IN THIS RANGE.
// A second case where this would be a problem:
// g_purchasableVendorItems[iVar10] = (byte)item | 0x40; in function MB_UnlockItem
// Since we're only doing 35 (original) + 19 (custom for each level) we fall just barely under with 0x36.
// This would likely have to be changed across a bunch of functions to support more items
#define ITEMCNT 12

static CUSTOM_VENDOR_ITEM CustomItems[ITEMCNT];
static int CustomCnt = 0;

// Method for registering custom items.
int add_custom_vendor_item_def(CUSTOM_VENDOR_ITEM* customItem) {
    for (int i = 0; i < CustomCnt; i++) {
        if (CustomItems[i].idx == customItem->idx) {
            CustomItems[i] = *customItem;
            return 1;
        }
    }

    if (CustomCnt >= ITEMCNT)
        return 0;

    CustomItems[CustomCnt++] = *customItem;
    return 1;
}

//-----------------------------------------------------------------------------------------
// new functions written into the replacements.

static CUSTOM_VENDOR_ITEM* VENDHACK_getCustomItem(int item) {
    if (item < 0x24) // 0x23 is the last "real" item in the list.
        return 0; 

    for (int i = 0; i < CustomCnt; i++) {
        if (CustomItems[i].idx == item)
            return &CustomItems[i];
    }

    return 0;
}

static int VENDHACK_getIconFrame(int item, int frame) {
    CUSTOM_VENDOR_ITEM* customItem = VENDHACK_getCustomItem(item);

    if (customItem)
        return customItem->icon;

    return GetIconFrame(gadgets[item].iconTex, frame);
}

static char* VENDHACK_getItemName(int item) {
    CUSTOM_VENDOR_ITEM* customItem = VENDHACK_getCustomItem(item);

    if (customItem) 
        return msg_string(customItem->helpid); 
        // This could probably be changed to allow for fully custom strings,
        // but I don't know how that would work with the server stuff.

    return msg_string(gadgets[item].nameHelpId);
}

// Replaces the g_vendorPriceTable bolt price reads in PurchaseHandler
static int VENDHACK_getItemPrice(int item) {
    CUSTOM_VENDOR_ITEM* customItem = VENDHACK_getCustomItem(item);

    if (customItem) {
        if (persuader_unlocked)
            return customItem->discount;
        else
            return customItem->baseprice;
    }

    if (persuader_unlocked)
        return vendor_price_table[item].gadgetDiscount;
    else
        return vendor_price_table[item].gadgetPrice;
}


static void VENDHACK_purchase(int item) {
    // mirrors purchase logic from MB_UnlockItem
    for (int i = 0; i < 12; i++) {
        if (purchasable_vendor_items[i] == 0xFF)
            break;

        if ((purchasable_vendor_items[i] & 0x3F) == item) {
            purchasable_vendor_items[i] = item | 0x40;
            break;
        }
    }

    // TODO: Implement actual logic with the server, and probably connect it to the existing unlock_item thing
}

//-----------------------------------------------------------------------------------------
// reimplementations.

extern "C" {


SHK_HOOK(void, vendor_SpawnPreviewMoby_hook);
SHK_HOOK(void, vendor_DrawWeaponIcons_hook);
SHK_HOOK(void, vendor_DrawWeaponStrings_hook);
SHK_HOOK(void, vendor_PurchaseHandler_hook);
SHK_HOOK(void, vendor_SetScrollText_hook, char*);

void vendor_SpawnPreviewMoby() // og function @ 0x16C6B8
{ 
    Moby* menuMoby = vendor.pMenuMoby;

    int item = vendor.rows[vendor.selectedIndex].item;
    int oClass = gadgets[item].oClass;

    // no clue man
    /*
    u8* viewState = (u8*)0x8FA564;
    void** vt = *(void***)viewState;
    if (viewState[0x11] == 0x81 && ((*(u32*)(viewState+0x14) >> 1) & 1) == 0)
        ((void(*)(void*))vt[6])(viewState);
    ((void(*)(void*))vt[6])(viewState);
    *(int*)(viewState + 0x1A8C) += 2;
    */
   
    // vendor hack entry ---------------------------------------
    CUSTOM_VENDOR_ITEM* customItem = VENDHACK_getCustomItem(item);
    if(customItem)
        oClass = customItem->oClass;


    if(item == 0x18) // drone device has its own override
        oClass = 479;
    else if (customItem == 0) // DONT LOAD A NORMAL MOBY VIA THIS FUNCTION.
        LoadGadgetMobyModel(oClass, -1);
    // ---------------------------------------------------------

        
    // MENU MOBY 1: Preview in top left corner box.
    // What a fucking waste of time could've just put the chicken
    InitMobyInstance(&menuMoby[1], oClass);
    menuMoby[1].draw_distance = 0x40;
    menuMoby[1].collision = 0;

    int selected = vendor.selectedIndex;
    Moby* vendorMoby = vendor.pVendorMoby;

    Vec4* rMtx = vendorMoby->transform;
    Vec4* origin = &spinning_vendor_moby_origin;

    // Mtx3 mult
    menuMoby[1].position.x = rMtx[0].x * origin->x 
                           + rMtx[1].x * origin->y
                           + rMtx[2].x * origin->z
                           + vendorMoby->position.x;

    menuMoby[1].position.y = rMtx[0].y * origin->x 
                           + rMtx[1].y * origin->y
                           + rMtx[2].y * origin->z
                           + vendorMoby->position.y;
                        

    menuMoby[1].position.z = rMtx[0].z * origin->x 
                           + rMtx[1].z * origin->y
                           + rMtx[2].z * origin->z
                           + vendorMoby->position.z;

    menuMoby[1].position.w = rMtx[0].w * origin->x 
                           + rMtx[1].w * origin->y
                           + rMtx[2].w * origin->z
                           + origin->w;

    menuMoby[1].rotation.x = 0.0f;
    menuMoby[1].rotation.y = 0.0f;
    menuMoby[1].rotation.z = vendorMoby->rotation.z;

    PostUpdateMoby(&menuMoby[1]);
    MB_snapAnim(&menuMoby[1], 0,0);
    if(1 < (menuMoby[1].p_class)->seq_cnt) {
        MB_snapAnim(&menuMoby[1], 1, 0);
    }

    menuMoby[1].field34_0x58 = 0.0f;
    menuMoby[1].animation_frame = 0;
    UpdateMobyFrameData(&menuMoby[1]);
    SetMobyLights(&menuMoby[1], 0x202020, 0xe, 0xe, 0);


    int fuckassOclass = *(int*)(0x739240 + item * 0x40);

    // vendor hack entry ---------------------------------------
    if(customItem)
        fuckassOclass = 0;
    // ---------------------------------------------------------

    // MENU MOBY 2: ?????????????
    if(fuckassOclass != 0) {
        InitMobyInstance(&menuMoby[2], fuckassOclass);
        menuMoby[2].draw_distance = 0x40;
        PostUpdateMoby(&menuMoby[2]);
        SetMobyLights(&menuMoby[2], 0x202020, 0xe,0xe,0);
    }

    // MENU MOBY 3: SPIN?
    InitMobyInstance(&menuMoby[3],oClass);
    menuMoby[3].draw_distance = 0x40;
    menuMoby[3].collision = 0;
    
    PostUpdateMoby(&menuMoby[3]);
    MB_snapAnim(&menuMoby[3],0,0);
    
    if(1 < (menuMoby[3].p_class->seq_cnt)) {
        MB_snapAnim(&menuMoby[3],1,0);
    }

    menuMoby[3].field34_0x58 = 0.0f;
    menuMoby[3].animation_frame = 0;
    UpdateMobyFrameData(&menuMoby[3]);
    menuMoby[3].mode_bits |= 256; // LOCK ROTATION
    SetMobyLights(&menuMoby[3], 0x202020, 0xe, 0xe, 0);


    vendor_selection_changed = 0;
    // SHK_CALL_HOOK(vendor_SpawnPreviewMoby_hook);
}

///////////////////////////////////////////////////////////////////////////////

void vendor_DrawWeaponIcons() // og function @ 0x17007C
{ 
    // Non scroll state
    if(vendor.row_count < 8) {
        int selectedX = vendor.selectedIndex * 0x38;

        // movable
        DrawEffectTex(selectedX + 8, 2, 0x38, 0x38, 0, 0, 0x10, 0x10, 0x80ffffff, GetEffectTex(0x16)); // white outline
        DrawEffectTex(selectedX + 10, 4, 0x34, 0x34, 0, 0, 0x10, 0x10, 0x80000000, GetEffectTex(0x16)); // black

        int idx = 0;
        int xpos = 0xc;
        u32 icon;

        if(0 < vendor.row_count) {
            do {

                // vendor hack entry ---------------------------------------
                if (vendor.rows[idx].isAmmo == 0x01)
                    icon = VENDHACK_getIconFrame(vendor.rows[idx].item, 2);
                else
                    icon = VENDHACK_getIconFrame(vendor.rows[idx].item, 0);
                // -----------------------------------------------------------
                
                DrawSprite(icon, xpos, 6, 0x30, 0x30, 0x80);

                idx += 1;
                xpos += 0x38;
            } while(idx < vendor.row_count);
            }
        }
        // Scroll state
        else {
            if(vendor.scroll < 0) {
                vendor.scroll += 4;
            }
            else if (vendor.scroll < 1) {
                // centered
                DrawEffectTex(0xb0, 2, 0x38, 0x38, 0, 0, 0x10, 0x10, 0x80ffffff, GetEffectTex(0x16)); // white outline
                DrawEffectTex(0xb2, 4, 0x34, 0x34, 0, 0, 0x10, 0x10, 0x80000000, GetEffectTex(0x16)); // black
            }
            else {
                vendor.scroll += -4;
            }

            int idx = -2;
            int xpos = vendor.scroll + -100;
            u32 icon;

            do { 
                int rowIdx = (vendor.row_count * 2 + idx + vendor.selectedIndex - 3) % vendor.row_count;
                
                // vendor hack entry ---------------------------------------
                if(vendor.rows[rowIdx].isAmmo == 1) 
                    icon = VENDHACK_getIconFrame(vendor.rows[rowIdx].item, 2);
                else
                    icon = VENDHACK_getIconFrame(vendor.rows[rowIdx].item, 0);
                // ----------------------------------------------------------
            
                DrawSprite(icon, xpos, 6, 0x30, 0x30, 0x80808080);
                idx += 1;
                xpos += 0x38;
            } while(idx < 9);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////

static void formatBolts(char* buff, int price) 
{
    if (price < 1000) 
        sprintf(buff, "%d", price);

    else 
        sprintf(buff, "%d,%03d", price / 1000, price % 1000);
    
}

#define PRICE_TBL_SELECTED vendor_price_table[vendor.rows[vendor.selectedIndex].item]

void vendor_DrawWeaponStrings() // original function @ 0x170490
{ 
    char pricebuff[128];

    Moby* menuMoby = vendor.pMenuMoby;
    MB_AddToDrawList(&menuMoby[1], 1);
    MB_AddToDrawList(&menuMoby[0], 1);
    
    // vendor hack entry ---------------------------------------
    int gadgetHelpId = gadgets[vendor.rows[vendor.selectedIndex].item].nameHelpId;
    int item = vendor.rows[vendor.selectedIndex].item;
    CUSTOM_VENDOR_ITEM* customItem = VENDHACK_getCustomItem(item);
    // ---------------------------------------------------------

    // Prints ammo label for gadget.
    if(vendor.rows[vendor.selectedIndex].isAmmo == 0x01) {
        char* gadgetName = msg_string(gadgetHelpId); /* print gadget name */
        FontPrintScaled(6.0f, 8.0f, 0x80f0f0f0, gadgetName, -1, 1.0f);
        FontPrintSmallLeft(0x18, 0x18, 0x80f0f0f0, "Ammo", -1); 

        // Print ammo price.
        int ammoPrice = PRICE_TBL_SELECTED.ammoPrice;
        formatBolts(pricebuff, ammoPrice);
        FontPrintSmallRight(0x76, 0x65, 0x80f0f0f0, pricebuff, -1);

        // persuader discount on ammo
        if(vendor.lastVendorWasPda != 0)
        {
            int len = FontLen(pricebuff, -1);
            DrawFlatOverlay(0x75 - len,0x6d,0x7b,0x70,0x20959544,0);
            DrawFlatOverlay(0x76 - len,0x6d,0x7a,0x70,0x30959544,0);
            DrawFlatOverlay(0x77 - len,0x6d,0x79,0x70,0x40959544,0);
            DrawFlatOverlay(0x78 - len,0x6d,0x78,0x70,0x50959544,0);
            DrawFlatOverlay(0x79 - len,0x6d,0x77,0x70,0x60959544,0);
            DrawFlatOverlay(0x7a - len,0x6d,0x76,0x70,0x70959544,0);
            DrawFlatOverlay(0x7b - len,0x6d,0x75,0x70,0x80959544,0);

            // there seems to be some weird redunant check in the original code
            // testing this to see if that can be simplified 
            // UPDATE: it works
            ammoPrice = PRICE_TBL_SELECTED.ammoDiscount;
            formatBolts(pricebuff, ammoPrice);
            FontPrintSmallRight(0x76, 0x55, 0x80f0f0f0, pricebuff, -1);
        }
    }
    else {
        // Print gadget price

        // vendor hack entry ---------------------------------------
        //char* gadgetName = msg_string(gadgetHelpId); /* print gadget name */
        char* gadgetName = VENDHACK_getItemName(item);
        
        FontPrintScaled(6.0f, 8.0f, 0x80f0f0f0, gadgetName, -1, 1.0f);

        int basePrice;
        if (customItem)
            basePrice = customItem->baseprice;
        else
            basePrice = PRICE_TBL_SELECTED.gadgetPrice;

        // ---------------------------------------------------------
        formatBolts(pricebuff, basePrice);
        FontPrintSmallRight(0x76, 0x65, 0x80f0f0f0, pricebuff, -1);

        if(persuader_unlocked) {
            int len = FontLen(pricebuff, -1);
            DrawFlatOverlay(0x75 - len,0x6d,0x7b,0x70,0x20959544,0);
            DrawFlatOverlay(0x76 - len,0x6d,0x7a,0x70,0x30959544,0);
            DrawFlatOverlay(0x77 - len,0x6d,0x79,0x70,0x40959544,0);
            DrawFlatOverlay(0x78 - len,0x6d,0x78,0x70,0x50959544,0);
            DrawFlatOverlay(0x79 - len,0x6d,0x77,0x70,0x60959544,0);
            DrawFlatOverlay(0x7a - len,0x6d,0x76,0x70,0x70959544,0);
            DrawFlatOverlay(0x7b - len,0x6d,0x75,0x70,0x80959544,0);

            // vendor hack entry ---------------------------------------
            if (customItem)
                basePrice = customItem->discount;
            else
                basePrice = PRICE_TBL_SELECTED.gadgetDiscount;
            /////////////////////////////////////////////////////////////

            formatBolts(pricebuff, basePrice);
            FontPrintSmallRight(0x76,0x55,0x80f0f0f0,pricebuff,-1);

        }
    }

}

///////////////////////////////////////////////////////////////////////////////

void vendor_PurchaseHandler()  // og function @ 0x16CC50
{
    if (vendor.state == 0)
        return;

    int item = vendor.rows[vendor.selectedIndex].item;

    // Run original code if we're selecting an ammo item
    // Rewriting this whole shit with the ammo path would've been extremely unnecessary.
    if (vendor.rows[vendor.selectedIndex].isAmmo == 1) {
        SHK_CALL_HOOK(vendor_PurchaseHandler_hook);
        return;
    }

    Moby* menuMoby = vendor.pMenuMoby;
    Moby* vendorMoby = vendor.pVendorMoby;

    if (vendor.state == 1) {
        purchase_confirmed = 0;
        ammo_quantity = 1;

        InitMobyInstance(&menuMoby[4], 1137);
        menuMoby[4].draw_distance = 0x40;
        menuMoby[4].position.x = vendorMoby->position.x;
        menuMoby[4].position.y = vendorMoby->position.y;
        menuMoby[4].position.z = vendorMoby->position.z;
        menuMoby[4].position.w = 0.0f;

        menuMoby[4].rotation.x = vendorMoby->rotation.x;
        menuMoby[4].rotation.y = vendorMoby->rotation.y;
        menuMoby[4].rotation.z = vendorMoby->rotation.z;
        menuMoby[4].rotation.w = vendorMoby->rotation.w;

        MB_snapAnim(&menuMoby[4], 0, 0);

        if (*(char*)(*(int*)&(menuMoby[4].p_class)->type + 0x10) < 2) {
            menuMoby[4].field34_0x58 = 0.0f;
            menuMoby[4].animation_frame = 0;
            UpdateMobyFrameData(&menuMoby[4]);
        }
        PostUpdateMoby(&menuMoby[4]);
        SetMobyLights(&menuMoby[4], *(char*)0x101010, 0xe, 0xe, 0);
        ammo_adjust = 0;

        // vendor hack entry ---------------------------------------
        // play the ERRRRRRRRR sound if the item is too expensive
        int gadgetprice = VENDHACK_getItemPrice(item);
        if (player_bolts < gadgetprice)
            PlayMobySound(2, 0, vendorMoby);
        // ---------------------------------------------------------

        vendor.state = 2;
    }
    
    else if (vendor.state == 2) {
        if ((pad_pressed & 0x10) == 0) { // 0x10 TRIANGLE
            if ((pad_pressed & 0x40) == 0) { // 0x40 X 
                UpdateMobyAnimFrame(&menuMoby[4]);

                if ((menuMoby[4].animation_id == 0) && ((menuMoby[4].field43_0x70 & 2) != 0))
                    MB_transAnim(&menuMoby[4], 1, 0, 1);

                PostUpdateMoby(&menuMoby[4]);
            }
            else {
                vendor.state = 3;
                purchase_confirmed = 1;
                MB_transAnim(&menuMoby[4], 0, (u64)*(u8*)(*(int*)&(menuMoby[4].p_class)->type + 0x10) - 1, 8);
                PostUpdateMoby(&menuMoby[4]);
            }
        }
        else {
            vendor.state = 3;
            purchase_confirmed = 0;
            MB_transAnim(&menuMoby[4], 0, (u64)*(u8*)(*(int*)&(menuMoby[4].p_class)->type + 0x10) - 1, 1);
            PostUpdateMoby(&menuMoby[4]);
        }
    }
    else if (vendor.state == 3) {
        UpdateMobyAnimFrame(&menuMoby[4]);
        if ((menuMoby[4].animation_id == 0) && ((menuMoby[4].field43_0x70 & 2) != 0)) {
            menuMoby[4].field34_0x58 = -1.0f;
            vendor.state = 4;
        }
        PostUpdateMoby(&menuMoby[4]);
    }
    else if (vendor.state == 4) {
        UpdateMobyAnimFrame(&menuMoby[4]);

        if ((menuMoby[4].field43_0x70 & 2) != 0) {
            if (purchase_confirmed == 1) {

                // vendor hack entry ----------------------------------------
                // 
                int gadgetprice = VENDHACK_getItemPrice(item);
                // ---------------------------------------------------------

                if (player_bolts < gadgetprice) {
                    Vendor_CopyScrollString("You can't afford that.");
                    PlayMobySound(0, 0, vendorMoby);
                }
                else {
                    Vendor_PlayDudeSpeech(2);

                    // vendor hack entry ----------------------------------------
                    // Custom items should only run through the custom function

                    if (VENDHACK_getCustomItem(item))
                        VENDHACK_purchase(item);
                    else
                        MB_UnlockItem(item, 1);
                    // ---------------------------------------------------------

                    vendor.purchasedItem = item;
                    if (vendor.purchasedItem == 0x18) // DRONE DEVICE 0x18
                        drone_device_purchased = 1;

                    player_bolts -= gadgetprice;
                    LoadVendorItems(vendor.lastVendorWasPda != 0);

                    if (vendor.helpStringId != -1)
                        Hud_SetEntryValueById(vendor.helpStringId, 0);
                    vendor.helpStringId = -1;

                    if (vendor.row_count - 1 < vendor.selectedIndex)
                        vendor.selectedIndex = vendor.row_count - 1;
                    vendor_SpawnPreviewMoby();

                    Vendor_CopyScrollString("THANK YOU!");
                    PlayMobySound(7, 0, vendorMoby);
                }
            }
            else {
                PlayMobySound(0, 0, vendorMoby);
            }
            vendor.state = 0;
        }
        PostUpdateMoby(&menuMoby[4]);
    }
}

///////////////////////////////////////////////////////////////////////////////

static char* CUSTOM_ITEM_SCROLL_MSGS[] = {
    "HAHAHAHAHAHA PLS BUY THIS",
    "UMMMM",
    "I LOVE YOU. HERE IS MY GIFT TO YOU. MERRY CHRISTMAS. HAPPY BIRTHDAY.",
    "TEST MESSAGE! TEST MESSAGE! . . . . YEAH",
    "WOW YOU FOUND THE SECRET MESSAGE HAVE A COOKIE"
};

#define CUSTOM_MSG_CNT 5


void vendor_SetScrollText(char* text) // @ 0x16BC20
{ 
    // Override all scrolling messages with custom ones. 
    int random = MB_randInt(CUSTOM_MSG_CNT);
    text = (char*)CUSTOM_ITEM_SCROLL_MSGS[random];

    SHK_CALL_HOOK(vendor_SetScrollText_hook, text);
}

///////////////////////////////////////////////////////////////////////////////

// TODO: Implement this for the server.

static CUSTOM_VENDOR_ITEM CUSTOM_ITEMS_TEST[] = {
//    item  icon name    moby bolts  discount.
    { 0x24, 117, 0x4E74, 270,  1000,  800 },   // ZOOMERATOR
    { 0x25, 118, 0x4E75, 270,  2500,  2000 },  // RARITANIUM
    { 0x26, 119, 0x4E77, 270,  5000,  4000 },  // CODEBOT
    { 0x27, 120, 0x4E73, 270,  10000, 8000 },  // PERSUADER
    { 0x28, 10,  0x4E9F, 1134, 2000,  9999 },  // GOLD BOLT TEST. probably not a good idea to use.
    { 0x29, 217, 0x4EDC, 750,  1000,  67},     // KALEBO III INFOBOT TEST.
    { 0x2a, 134, 0x51BC, 774,  1666,  1337 }   // fish / plumber test. PROB CRASHES THE GAME ON PLANETS THAT ARENT NOVALIS/BATALIA
};

static void setup_custom_item_list() {
    for (int i = 0; i < (int)(sizeof(CUSTOM_ITEMS_TEST) / sizeof(CUSTOM_ITEMS_TEST[0])); i++)
        add_custom_vendor_item_def(&CUSTOM_ITEMS_TEST[i]);
}

///////////////////////////////////////////////////////////////////////////////


void vendor_init() {
    setup_custom_item_list();

    SHK_BIND_HOOK(vendor_SpawnPreviewMoby_hook, vendor_SpawnPreviewMoby);
    SHK_BIND_HOOK(vendor_DrawWeaponIcons_hook, vendor_DrawWeaponIcons);
    SHK_BIND_HOOK(vendor_DrawWeaponStrings_hook, vendor_DrawWeaponStrings);
    SHK_BIND_HOOK(vendor_PurchaseHandler_hook, vendor_PurchaseHandler);
    SHK_BIND_HOOK(vendor_SetScrollText_hook, vendor_SetScrollText);
}


//////////////////////////////////////////////////////////////////////////////