#include "inc\main.h"
#include "inc\natives.h"
#include "inc\types.h"
#include "inc\enums.h"
#include <vector>
#include <string>

const char* DECOR_CUFF = "KurdRP_CuffState";

struct RoleData {
    std::string title;
    std::string model;
    int group; // 1: Police, 2: Gang, 3: Civil
};

std::vector<RoleData> g_Roles = {
    { "Barewbari Police (Chief)", "s_m_y_sheriff_01",   1 },
    { "Jegri Police (Deputy)",    "s_m_y_cop_01",       1 },
    { "Afsari Police (Officer)",  "s_m_y_hwaycop_01",   1 },
    { "Hezi Taybat (SWAT)",       "s_m_y_swat_01",      1 },
    { "Saroki Gang (Boss)",       "g_m_y_ballaorig_01", 2 },
    { "Jegri Sarok (Underboss)",  "g_m_y_famfor_01",    2 },
    { "Bodyguard",                "s_m_m_highsec_01",   2 },
    { "Hawlati (Business)",       "a_m_y_business_02",  3 },
    { "Hawlati (Bankman)",        "ig_bankman",         3 }
};

std::vector<std::string> g_Vehicles = {
    "police", "police2", "police3", "sheriff", "sheriff2", "fbi", "fbi2", "riot", "baller6"
};

bool g_MenuOpen = false;
int g_Page = 0; // 0: Main, 1: Police, 2: Gang, 3: Civil, 4: Garage, 5: Actions
int g_Index = 0;
bool g_LocalCuffed = false;

void ShowMsg(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY("STRING");
    UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)text);
    UI::_DRAW_NOTIFICATION(false, false);
}

void DrawTxt(const char* text, float x, float y, float scale, int r, int g, int b, int a, bool center) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_SCALE(scale, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_OUTLINE();
    UI::SET_TEXT_CENTRE(center);
    UI::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)text);
    UI::END_TEXT_COMMAND_DISPLAY_TEXT(x, y);
}

void InitDecorators() {
    if (!DECORATOR::DECOR_IS_REGISTERED_AS_TYPE((char*)DECOR_CUFF, 2)) {
        DECORATOR::DECOR_REGISTER((char*)DECOR_CUFF, 2);
    }
}

Ped FindNearestOnlinePlayer(float radius) {
    Ped self = PLAYER::PLAYER_PED_ID();
    Vector3 myCoords = ENTITY::GET_ENTITY_COORDS(self, true);
    Ped nearest = 0;
    float minDist = radius;

    for (int i = 0; i < 32; i++) {
        if (i == PLAYER::PLAYER_ID()) continue;
        if (!NETWORK::NETWORK_IS_PLAYER_ACTIVE(i)) continue;
        Ped target = PLAYER::GET_PLAYER_PED(i);
        if (!ENTITY::DOES_ENTITY_EXIST(target) || ENTITY::IS_ENTITY_DEAD(target)) continue;

        Vector3 tCoords = ENTITY::GET_ENTITY_COORDS(target, true);
        float d = SYSTEM::VDIST(myCoords.x, myCoords.y, myCoords.z, tCoords.x, tCoords.y, tCoords.z);
        if (d < minDist) {
            minDist = d;
            nearest = target;
        }
    }
    return nearest;
}

void SpawnSyncedCar(const char* modelName) {
    Hash model = GAMEPLAY::GET_HASH_KEY((char*)modelName);
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_A_VEHICLE(model)) {
        ShowMsg("~r~Modeli sayara nadrozrayawa!");
        return;
    }

    STREAMING::REQUEST_MODEL(model);
    int waitCount = 0;
    while (!STREAMING::HAS_MODEL_LOADED(model) && waitCount < 100) {
        WAIT(10);
        waitCount++;
    }

    if (STREAMING::HAS_MODEL_LOADED(model)) {
        Ped me = PLAYER::PLAYER_PED_ID();
        Vector3 spawnPos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, 0.0f, 5.0f, 0.5f);
        float heading = ENTITY::GET_ENTITY_HEADING(me);

        Vehicle veh = VEHICLE::CREATE_VEHICLE(model, spawnPos.x, spawnPos.y, spawnPos.z, heading, true, true);
        if (ENTITY::DOES_ENTITY_EXIST(veh)) {
            NETWORK::NETWORK_REGISTER_ENTITY_AS_NETWORKED(veh);
            int netID = NETWORK::VEH_TO_NET(veh);
            if (NETWORK::NETWORK_DOES_NETWORK_ID_EXIST(netID)) {
                NETWORK::SET_NETWORK_ID_EXISTS_ON_ALL_MACHINES(netID, true);
                NETWORK::SET_NETWORK_ID_CAN_MIGRATE(netID, true);
            }
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
            VEHICLE::SET_VEHICLE_ENGINE_ON(veh, true, true, false);
            PED::SET_PED_INTO_VEHICLE(me, veh, -1);
            ShowMsg("~g~Sayara drust kra (Synced)!");
        }
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
    }
}

void SetPlayerRole(const RoleData& role) {
    Hash hash = GAMEPLAY::GET_HASH_KEY((char*)role.model.c_str());
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(hash) || !STREAMING::IS_MODEL_VALID(hash)) return;

    STREAMING::REQUEST_MODEL(hash);
    int waitCount = 0;
    while (!STREAMING::HAS_MODEL_LOADED(hash) && waitCount < 100) {
        WAIT(10);
        waitCount++;
    }

    if (STREAMING::HAS_MODEL_LOADED(hash)) {
        PLAYER::SET_PLAYER_MODEL(PLAYER::PLAYER_ID(), hash);
        Ped newPed = PLAYER::PLAYER_PED_ID();
        PED::SET_PED_DEFAULT_COMPONENT_VARIATION(newPed);
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hash);

        WEAPON::REMOVE_ALL_PED_WEAPONS(newPed, true);
        if (role.group == 1) {
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_NIGHTSTICK"), 1, false, true);
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_STUNGUN"), 1, false, true);
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_COMBATPISTOL"), 250, false, true);
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_CARBINERIFLE"), 500, false, true);
            PED::SET_PED_ARMOUR(newPed, 100);
        } else if (role.group == 2) {
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_SWITCHBLADE"), 1, false, true);
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_PISTOL"), 250, false, true);
            WEAPON::GIVE_WEAPON_TO_PED(newPed, GAMEPLAY::GET_HASH_KEY("WEAPON_ASSAULTRIFLE"), 500, false, true);
            PED::SET_PED_ARMOUR(newPed, 50);
        }

        std::string msg = "~g~Halbzherdra: ~w~" + role.title;
        ShowMsg(msg.c_str());
    }
}

void UpdateSyncState() {
    Ped me = PLAYER::PLAYER_PED_ID();
    if (!ENTITY::DOES_ENTITY_EXIST(me)) return;

    if (DECORATOR::DECOR_EXIST_ON(me, (char*)DECOR_CUFF)) {
        bool cuffed = DECORATOR::DECOR_GET_BOOL(me, (char*)DECOR_CUFF);
        if (cuffed && !g_LocalCuffed) {
            g_LocalCuffed = true;
            WEAPON::SET_CURRENT_PED_WEAPON(me, GAMEPLAY::GET_HASH_KEY("WEAPON_UNARMED"), true);
            PED::SET_ENABLE_HANDCUFFS(me, true);
            ShowMsg("~r~Kalapcha krayt!");
        } else if (!cuffed && g_LocalCuffed) {
            g_LocalCuffed = false;
            PED::SET_ENABLE_HANDCUFFS(me, false);
            AI::CLEAR_PED_TASKS_IMMEDIATELY(me);
            ShowMsg("~g~Kalapchat krayawa!");
        }
    }

    if (g_LocalCuffed) {
        CONTROLS::DISABLE_CONTROL_ACTION(0, 24, true);
        CONTROLS::DISABLE_CONTROL_ACTION(0, 25, true);
        CONTROLS::DISABLE_CONTROL_ACTION(0, 21, true);
        CONTROLS::DISABLE_CONTROL_ACTION(0, 22, true);
        CONTROLS::DISABLE_CONTROL_ACTION(0, 75, true);
    }
}

void RenderMenu() {
    float x = 0.16f;
    float y = 0.15f;
    float w = 0.27f;
    float h = 0.038f;

    GRAPHICS::DRAW_RECT(x, y, w, 0.055f, 15, 25, 45, 235);
    const char* header = "KURD RP (HOST & CLIENT)";
    if (g_Page == 1) header = "JLI POLICE";
    else if (g_Page == 2) header = "JLI GANG";
    else if (g_Page == 3) header = "JLI HAWLATI";
    else if (g_Page == 4) header = "GARAJI SAYARA";
    else if (g_Page == 5) header = "FERMANAKANI YARIZAN";
    DrawTxt(header, x, y - 0.015f, 0.40f, 255, 215, 0, 255, true);

    std::vector<std::string> items;
    std::vector<RoleData> pageRoles;

    if (g_Page == 0) {
        items = {
            "1. Jli Police",
            "2. Jli Gang",
            "3. Jli Hawlati",
            "4. Garaji Sayara",
            "5. Kalapcha & Dargakan"
        };
    } else if (g_Page >= 1 && g_Page <= 3) {
        for (const auto& r : g_Roles) {
            if (r.group == g_Page) {
                items.push_back(r.title);
                pageRoles.push_back(r);
            }
        }
    } else if (g_Page == 4) {
        items = g_Vehicles;
    } else if (g_Page == 5) {
        items = {
            "Kalapcha Krdn / Krdnawa",
            "Xstna Naw Sayara",
            "Krdnaway Dargakani Police"
        };
    }

    int count = (int)items.size();
    if (g_Index >= count) g_Index = 0;
    if (g_Index < 0) g_Index = count - 1;

    for (int i = 0; i < count; i++) {
        float itemY = y + 0.048f + (i * h);
        bool sel = (i == g_Index);
        GRAPHICS::DRAW_RECT(x, itemY, w, h, sel ? 0 : 10, sel ? 120 : 10, sel ? 215 : 10, sel ? 220 : 190);
        std::string txt = (sel ? "> " : "  ") + items[i];
        DrawTxt(txt.c_str(), x - (w / 2.0f) + 0.01f, itemY - 0.013f, 0.34f, 255, 255, 255, 255, false);
    }

    float footY = y + 0.048f + (count * h);
    GRAPHICS::DRAW_RECT(x, footY, w, 0.032f, 0, 0, 0, 220);
    DrawTxt("[Up/Down] Jula | [A] Dagrtin | [B] Garanawa", x, footY - 0.011f, 0.27f, 200, 200, 200, 255, true);

    CONTROLS::DISABLE_CONTROL_ACTION(0, 27, true);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 172, true);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 173, true);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 176, true);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 177, true);

    if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, 172)) {
        g_Index = (g_Index - 1 + count) % count;
    }
    if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, 173)) {
        g_Index = (g_Index + 1) % count;
    }
    if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, 176)) {
        if (g_Page == 0) {
            g_Page = g_Index + 1;
            g_Index = 0;
        } else if (g_Page >= 1 && g_Page <= 3) {
            SetPlayerRole(pageRoles[g_Index]);
            g_MenuOpen = false;
        } else if (g_Page == 4) {
            SpawnSyncedCar(g_Vehicles[g_Index].c_str());
            g_MenuOpen = false;
        } else if (g_Page == 5) {
            if (g_Index == 0) {
                Ped target = FindNearestOnlinePlayer(3.5f);
                if (ENTITY::DOES_ENTITY_EXIST(target)) {
                    bool state = DECORATOR::DECOR_EXIST_ON(target, (char*)DECOR_CUFF) && DECORATOR::DECOR_GET_BOOL(target, (char*)DECOR_CUFF);
                    DECORATOR::DECOR_SET_BOOL(target, (char*)DECOR_CUFF, !state);
                    ShowMsg(!state ? "~g~Yarizan kalapcha kra!" : "~y~Kalapchay yarizan krayawa!");
                } else {
                    ShowMsg("~r~Hich yarizanek la nzikta nya!");
                }
            } else if (g_Index == 1) {
                Ped target = FindNearestOnlinePlayer(4.0f);
                Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(PLAYER::PLAYER_PED_ID(), true);
                if (ENTITY::DOES_ENTITY_EXIST(target) && ENTITY::DOES_ENTITY_EXIST(veh)) {
                    AI::TASK_WARP_PED_INTO_VEHICLE(target, veh, 2);
                    ShowMsg("~g~Xrayata naw sayara!");
                } else {
                    ShowMsg("~r~Sayara yan yarizan la nzik nya!");
                }
            } else if (g_Index == 2) {
                Hash doors[] = { 631614199, -1320876379, 1557126584 };
                for (Hash d : doors) {
                    OBJECT::DOOR_SYSTEM_SET_DOOR_STATE(d, 0, true, true);
                }
                ShowMsg("~g~Dargakani bnkay police kranawa!");
            }
        }
    }
    if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, 177)) {
        if (g_Page > 0) {
            g_Page = 0;
            g_Index = 0;
        } else {
            g_MenuOpen = false;
        }
    }
}

void ScriptMain() {
    InitDecorators();
    bool wasInTransition = true;
    int lastPlayerCount = -1;

    while (true) {
        WAIT(0);

        if (PLAYER::IS_PLAYER_SWITCH_IN_PROGRESS() || NETWORK::NETWORK_IS_IN_TRANSITION()) {
            wasInTransition = true;
            g_MenuOpen = false;
            continue;
        }

        Ped me = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me)) {
            continue;
        }

        int currentPlayers = NETWORK::NETWORK_GET_NUM_CONNECTED_PLAYERS();
        if (wasInTransition || currentPlayers != lastPlayerCount) {
            if (wasInTransition) {
                WAIT(1500); // Chawarwani 1.5 chrka dway Join a Session bo jegirbuni session
                ShowMsg("~g~KurdRP Amadaya (Host & Client)!~n~~w~[Sprint + D-Pad Right] bo menu.");
                wasInTransition = false;
            }
            lastPlayerCount = currentPlayers;
        }

        UpdateSyncState();

        // Krdnaway menu ba Sprint (21) + D-Pad Right (51)
        if (CONTROLS::IS_CONTROL_PRESSED(0, 21) && CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            g_MenuOpen = !g_MenuOpen;
            g_Page = 0;
            g_Index = 0;
        }

        if (g_MenuOpen) {
            RenderMenu();
        }
    }
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        InitDecorators();
        scriptRegister(hInstance, ScriptMain);
        break;
    case DLL_PROCESS_DETACH:
        scriptUnregister(hInstance);
        break;
    }
    return TRUE;
}
