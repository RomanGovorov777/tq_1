#if defined _tq_1_included
    #endinput
#endif
#define _tq_1_included

#define MAX_GREENHOUSES_PER_PLAYER  (5)
#define MAX_GREENHOUSES             (MAX_PLAYERS * MAX_GREENHOUSES_PER_PLAYER)

#define GH_GROWTH_TIME              (10 * 60)   
#define GH_INTERACT_DIST            (3.0)       
#define GH_TIMER_INTERVAL           (1000)      
#define GH_TOTAL_STAGES             (5) 
#define GH_TOTAL_CRATE_OBJECTS      (3)      
#define GH_VISUAL_READY             (GH_TOTAL_STAGES + 1)  

#define GH_BASE_MODEL               (19377)    
#define GH_PLANT_MODEL              (805)       
#define GH_CRATE_MODEL              (1271)     

#define GH_STATE_EMPTY              (0)
#define GH_STATE_GROWING            (1)
#define GH_STATE_READY              (2)

#define GH_COLOR_EMPTY              (0xCCCCCCFF)
#define GH_COLOR_GROWING            (0xFFFF00FF)
#define GH_COLOR_READY              (0x00FF00FF)

enum E_GREENHOUSE
{
    gh_db_id,
    gh_owner_name[MAX_PLAYER_NAME],
    gh_owner_id,                                
    Float:gh_x,
    Float:gh_y,
    Float:gh_z,
    Float:gh_a,
    gh_state,
    gh_planted_time,                           
    bool:gh_upgraded,
    gh_visual_stage,                            
    STREAMER_TAG_OBJECT:gh_base_object,
    STREAMER_TAG_OBJECT:gh_plant_objects[GH_TOTAL_STAGES],
    STREAMER_TAG_OBJECT:gh_crate_objects[GH_TOTAL_CRATE_OBJECTS],
    STREAMER_TAG_3D_TEXT_LABEL:gh_label
};

new gGreenhouse[MAX_GREENHOUSES][E_GREENHOUSE];
new bool:gGreenhouseUsed[MAX_GREENHOUSES];

new gPlayerGreenhouses[MAX_PLAYERS][MAX_GREENHOUSES_PER_PLAYER];
new gPlayerGreenhouseCount[MAX_PLAYERS];

new gGreenhouseTimer = -1;

static const Float:GH_PLANT_OFFSETS[GH_TOTAL_STAGES][3] = {
    {-0.60,  0.30, 0.00},
    { 0.00,  0.30, 0.00},
    { 0.60,  0.30, 0.00},
    {-0.30,  0.90, 0.00},
    { 0.30,  0.90, 0.00}
};

static const Float:GH_CRATE_OFFSETS[3][3] = {
    {-1.50, -0.80, 0.00},
    { 0.00, -1.60, 0.00},
    { 1.50, -0.80, 0.00}
};

forward OnGreenhouseTableReady();
forward OnGreenhouseLoad(playerid);
forward OnGreenhouseInsert(slot);
forward OnGreenhouseDelete();

stock GH_AllocSlot()
{
    for (new i = 0; i < MAX_GREENHOUSES; i++)
    {
        if (!gGreenhouseUsed[i])
        {
            gGreenhouseUsed[i] = true;
            gGreenhouse[i][gh_db_id]        = 0;
            gGreenhouse[i][gh_owner_id]     = INVALID_PLAYER_ID;
            gGreenhouse[i][gh_owner_name][0]= EOS;
            gGreenhouse[i][gh_state]        = GH_STATE_EMPTY;
            gGreenhouse[i][gh_planted_time] = 0;
            gGreenhouse[i][gh_upgraded]     = false;
            gGreenhouse[i][gh_visual_stage] = -1;
            gGreenhouse[i][gh_base_object]  = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            for (new s = 0; s < GH_TOTAL_STAGES; s++) gGreenhouse[i][gh_plant_objects][s] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            for (new c = 0; c < GH_TOTAL_CRATE_OBJECTS; c++)               gGreenhouse[i][gh_crate_objects][c] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gGreenhouse[i][gh_label] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            return i;
        }
    }
    return -1;
}

stock GH_FreeSlot(slot)
{
    if (slot < 0 || slot >= MAX_GREENHOUSES) return;
    gGreenhouseUsed[slot] = false;
}

stock STREAMER_TAG_OBJECT:GH_CreateObject(model, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz)
{
    return CreateDynamicObject(model, x, y, z, rx, ry, rz);
}

stock GH_DestroyObject(STREAMER_TAG_OBJECT:objectid)
{
    if (objectid != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID && IsValidDynamicObject(objectid))
        DestroyDynamicObject(objectid);
}

stock STREAMER_TAG_3D_TEXT_LABEL:GH_CreateLabel(const text[], colour, Float:x, Float:y, Float:z)
{
    return CreateDynamic3DTextLabel(text, colour, x, y, z, 25.0);
}

stock GH_DestroyLabel(STREAMER_TAG_3D_TEXT_LABEL:label)
{
    if (label != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID && IsValidDynamic3DTextLabel(label))
        DestroyDynamic3DTextLabel(label);
}

stock GH_CreateBaseAndLabel(slot)
{
    new Float:x = gGreenhouse[slot][gh_x];
    new Float:y = gGreenhouse[slot][gh_y];
    new Float:z = gGreenhouse[slot][gh_z];

    gGreenhouse[slot][gh_base_object] = GH_CreateObject(GH_BASE_MODEL, x, y, z, 0.0, 0.0, gGreenhouse[slot][gh_a]);
    gGreenhouse[slot][gh_label]       = GH_CreateLabel(" ", GH_COLOR_EMPTY, x, y, z + 1.5);

    GH_RefreshLabel(slot);
}

stock GH_DestroyAllVisuals(slot)
{
    GH_DestroyObject(gGreenhouse[slot][gh_base_object]);
    gGreenhouse[slot][gh_base_object] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;

    for (new s = 0; s < GH_TOTAL_STAGES; s++)
    {
        GH_DestroyObject(gGreenhouse[slot][gh_plant_objects][s]);
        gGreenhouse[slot][gh_plant_objects][s] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new c = 0; c < GH_TOTAL_CRATE_OBJECTS; c++)
    {
        GH_DestroyObject(gGreenhouse[slot][gh_crate_objects][c]);
        gGreenhouse[slot][gh_crate_objects][c] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    GH_DestroyLabel(gGreenhouse[slot][gh_label]);
    gGreenhouse[slot][gh_label] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock GH_RefreshLabel(slot)
{
    if (gGreenhouse[slot][gh_label] == STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) return;

    new text[160], colour;
    switch (gGreenhouse[slot][gh_state])
    {
        case GH_STATE_EMPTY:
        {
            colour = GH_COLOR_EMPTY;
            format(text, sizeof(text), "[ Теплица #%d ]\n%s\nПусто - /plant%s",
                gGreenhouse[slot][gh_db_id],
                gGreenhouse[slot][gh_owner_name],
                gGreenhouse[slot][gh_upgraded] ? (" (x2)") : (""));
        }
        case GH_STATE_GROWING:
        {
            colour = GH_COLOR_GROWING;
            new percent = GH_GetGrowthPercent(slot);
            format(text, sizeof(text), "[ Теплица #%d ]\n%s\nРастёт %d%%%s",
                gGreenhouse[slot][gh_db_id],
                gGreenhouse[slot][gh_owner_name],
                percent,
                gGreenhouse[slot][gh_upgraded] ? (" (x2)") : (""));
        }
        case GH_STATE_READY:
        {
            colour = GH_COLOR_READY;
            format(text, sizeof(text), "[ Теплица #%d ]\n%s\nГотово - /harvest%s",
                gGreenhouse[slot][gh_db_id],
                gGreenhouse[slot][gh_owner_name],
                gGreenhouse[slot][gh_upgraded] ? (" (x2)") : (""));
        }
    }
    UpdateDynamic3DTextLabelText(gGreenhouse[slot][gh_label], colour, text);
}

stock GH_GetGrowthPercent(slot)
{
    if (gGreenhouse[slot][gh_state] != GH_STATE_GROWING) return 0;

    new total = gGreenhouse[slot][gh_upgraded] ? (GH_GROWTH_TIME / 2) : GH_GROWTH_TIME;
    new elapsed = gettime() - gGreenhouse[slot][gh_planted_time];
    if (elapsed < 0)     elapsed = 0;
    if (elapsed > total) elapsed = total;
    return (elapsed * 100) / total;
}

stock GH_GetTargetStage(slot)
{
    if (gGreenhouse[slot][gh_state] != GH_STATE_GROWING)
        return (gGreenhouse[slot][gh_state] == GH_STATE_READY) ? GH_TOTAL_STAGES : 0;

    new total = gGreenhouse[slot][gh_upgraded] ? (GH_GROWTH_TIME / 2) : GH_GROWTH_TIME;
    new elapsed = gettime() - gGreenhouse[slot][gh_planted_time];
    if (elapsed <= 0) return 0;
    if (elapsed >= total) return GH_TOTAL_STAGES;

    new stage = (elapsed * GH_TOTAL_STAGES) / total;
    if (stage < 0) stage = 0;
    if (stage > GH_TOTAL_STAGES - 1) stage = GH_TOTAL_STAGES - 1;
    return stage;
}

stock GH_ApplyVisualStage(slot, target)
{
    new current = gGreenhouse[slot][gh_visual_stage];
    if (current == target) return;

    new Float:x = gGreenhouse[slot][gh_x];
    new Float:y = gGreenhouse[slot][gh_y];
    new Float:z = gGreenhouse[slot][gh_z];

    if (target < current)
    {
        for (new s = 0; s < GH_TOTAL_STAGES; s++)
        {
            GH_DestroyObject(gGreenhouse[slot][gh_plant_objects][s]);
            gGreenhouse[slot][gh_plant_objects][s] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        for (new c = 0; c < GH_TOTAL_CRATE_OBJECTS; c++)
        {
            GH_DestroyObject(gGreenhouse[slot][gh_crate_objects][c]);
            gGreenhouse[slot][gh_crate_objects][c] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        current = 0;
    }
    new plantsTo = (target >= GH_TOTAL_STAGES) ? GH_TOTAL_STAGES : target;

    for (new s = current; s < plantsTo; s++)
    {
        if (s < 0 || s >= GH_TOTAL_STAGES)
        {
            continue;
        }
        if (gGreenhouse[slot][gh_plant_objects][s] == STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            gGreenhouse[slot][gh_plant_objects][s] = GH_CreateObject(
                GH_PLANT_MODEL,
                x + GH_PLANT_OFFSETS[s][0],
                y + GH_PLANT_OFFSETS[s][1],
                z + GH_PLANT_OFFSETS[s][2],
                0.0, 0.0, 0.0
            );
        }
    }

    if (target >= GH_TOTAL_STAGES)
    {
        for (new c = 0; c < GH_TOTAL_CRATE_OBJECTS; c++)
        {
            if (gGreenhouse[slot][gh_crate_objects][c] == STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
            {
                gGreenhouse[slot][gh_crate_objects][c] = GH_CreateObject(
                    GH_CRATE_MODEL,
                    x + GH_CRATE_OFFSETS[c][0],
                    y + GH_CRATE_OFFSETS[c][1],
                    z + GH_CRATE_OFFSETS[c][2],
                    0.0, 0.0, 0.0
                );
            }
        }
    }

    gGreenhouse[slot][gh_visual_stage] = target;
}

/*
 *   CREATE TABLE IF NOT EXISTS `greenhouses` (
 *       `id`           INT UNSIGNED NOT NULL AUTO_INCREMENT,
 *       `owner_name`   VARCHAR(24) NOT NULL,
 *       `pos_x`        FLOAT NOT NULL,
 *       `pos_y`        FLOAT NOT NULL,
 *       `pos_z`        FLOAT NOT NULL,
 *       `pos_a`        FLOAT NOT NULL DEFAULT 0,
 *       `state`        TINYINT UNSIGNED NOT NULL DEFAULT 0,
 *       `progress`     INT UNSIGNED NOT NULL DEFAULT 0,
 *       `upgraded`     TINYINT(1) NOT NULL DEFAULT 0,
 *       `created_at`   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 *       `updated_at`   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
 *       PRIMARY KEY (`id`),
 *       KEY `idx_owner` (`owner_name`)
 *   ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
 */
stock GH_CreateTable()
{
    static const QUERY_CREATE[] = "CREATE TABLE IF NOT EXISTS `greenhouses` (`id` INT UNSIGNED NOT NULL AUTO_INCREMENT,`owner_name` VARCHAR(24) NOT NULL,`pos_x` FLOAT NOT NULL,`pos_y` FLOAT NOT NULL,`pos_z` FLOAT NOT NULL,`pos_a` FLOAT NOT NULL DEFAULT 0,`state` TINYINT UNSIGNED NOT NULL DEFAULT 0,`progress` INT UNSIGNED NOT NULL DEFAULT 0,`upgraded` TINYINT(1) NOT NULL DEFAULT 0,`created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,`updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,PRIMARY KEY (`id`),KEY `idx_owner` (`owner_name`)) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";

    mysql_tquery(mysql, QUERY_CREATE, "OnGreenhouseTableReady");
}

public OnGreenhouseTableReady()
{
    printf("[Greenhouse] Database table is ready.");
    return 1;
}

stock GH_LoadForPlayer(playerid)
{
    new query[160], name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));
    mysql_format(mysql, query, sizeof(query),
        "SELECT * FROM `greenhouses` WHERE `owner_name`='%e' LIMIT %d",
        name, MAX_GREENHOUSES_PER_PLAYER);
    mysql_tquery(mysql, query, "OnGreenhouseLoad", "i", playerid);
}

public OnGreenhouseLoad(playerid)
{
    if (!IsPlayerConnected(playerid)) return 1;

    new rows = cache_num_rows();
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));

    for (new r = 0; r < rows && gPlayerGreenhouseCount[playerid] < MAX_GREENHOUSES_PER_PLAYER; r++)
    {
        new slot = GH_AllocSlot();
        if (slot == -1) break;

        cache_get_value_name_int  (r, "id",       gGreenhouse[slot][gh_db_id]);
        cache_get_value_name_float(r, "pos_x",    gGreenhouse[slot][gh_x]);
        cache_get_value_name_float(r, "pos_y",    gGreenhouse[slot][gh_y]);
        cache_get_value_name_float(r, "pos_z",    gGreenhouse[slot][gh_z]);
        cache_get_value_name_float(r, "pos_a",    gGreenhouse[slot][gh_a]);
        cache_get_value_name_int  (r, "state",    gGreenhouse[slot][gh_state]);

        new progress, upgraded;
        cache_get_value_name_int(r, "progress", progress);
        cache_get_value_name_int(r, "upgraded", upgraded);
        gGreenhouse[slot][gh_upgraded] = (upgraded != 0);

        gGreenhouse[slot][gh_owner_id] = playerid;
        format(gGreenhouse[slot][gh_owner_name], MAX_PLAYER_NAME, "%s", name);

        if (gGreenhouse[slot][gh_state] == GH_STATE_GROWING)
            gGreenhouse[slot][gh_planted_time] = gettime() - progress;

        gPlayerGreenhouses[playerid][gPlayerGreenhouseCount[playerid]++] = slot;

        GH_CreateBaseAndLabel(slot);
        GH_ApplyVisualStage(slot, GH_GetTargetStage(slot));
        GH_RefreshLabel(slot);
    }
    return 1;
}

stock GH_Insert(slot)
{
    new query[256];
    mysql_format(mysql, query, sizeof(query),
        "INSERT INTO `greenhouses` (`owner_name`,`pos_x`,`pos_y`,`pos_z`,`pos_a`,`state`,`progress`,`upgraded`) VALUES ('%e',%f,%f,%f,%f,%d,%d,%d)",
        gGreenhouse[slot][gh_owner_name],
        gGreenhouse[slot][gh_x], gGreenhouse[slot][gh_y], gGreenhouse[slot][gh_z], gGreenhouse[slot][gh_a],
        gGreenhouse[slot][gh_state], 0, gGreenhouse[slot][gh_upgraded] ? 1 : 0);

    mysql_tquery(mysql, query, "OnGreenhouseInsert", "i", slot);
}

public OnGreenhouseInsert(slot)
{
    if (slot < 0 || slot >= MAX_GREENHOUSES) return 1;
    if (!gGreenhouseUsed[slot]) return 1;

    gGreenhouse[slot][gh_db_id] = cache_insert_id();
    GH_RefreshLabel(slot);
    return 1;
}

stock GH_Save(slot)
{
    if (!gGreenhouseUsed[slot]) return;
    if (gGreenhouse[slot][gh_db_id] <= 0) return;

    new progress = 0;
    if (gGreenhouse[slot][gh_state] == GH_STATE_GROWING)
    {
        new total = gGreenhouse[slot][gh_upgraded] ? (GH_GROWTH_TIME / 2) : GH_GROWTH_TIME;
        progress = gettime() - gGreenhouse[slot][gh_planted_time];
        if (progress < 0)     progress = 0;
        if (progress > total) progress = total;
    }

    new query[256];
    mysql_format(mysql, query, sizeof(query),
        "UPDATE `greenhouses` SET `state`=%d,`progress`=%d,`upgraded`=%d,`pos_x`=%f,`pos_y`=%f,`pos_z`=%f,`pos_a`=%f WHERE `id`=%d",
        gGreenhouse[slot][gh_state], progress, gGreenhouse[slot][gh_upgraded] ? 1 : 0,
        gGreenhouse[slot][gh_x], gGreenhouse[slot][gh_y], gGreenhouse[slot][gh_z], gGreenhouse[slot][gh_a],
        gGreenhouse[slot][gh_db_id]);
    mysql_tquery(mysql, query);
}

stock GH_Delete(slot)
{
    if (!gGreenhouseUsed[slot]) return;
    if (gGreenhouse[slot][gh_db_id] <= 0) return;

    new query[96];
    format(query, sizeof(query), "DELETE FROM `greenhouses` WHERE `id`=%d", gGreenhouse[slot][gh_db_id]);
    mysql_tquery(mysql, query, "OnGreenhouseDelete");
}

public OnGreenhouseDelete()
{
    return 1;
}

stock GH_DetachFromPlayer(playerid, slot)
{
    new cnt = gPlayerGreenhouseCount[playerid];
    for (new i = 0; i < cnt; i++)
    {
        if (gPlayerGreenhouses[playerid][i] == slot)
        {
            gPlayerGreenhouses[playerid][i] = gPlayerGreenhouses[playerid][cnt - 1];
            gPlayerGreenhouses[playerid][cnt - 1] = -1;
            gPlayerGreenhouseCount[playerid]--;
            return;
        }
    }
}

stock GH_FindNearestForPlayer(playerid)
{
    new bestSlot = -1;
    new Float:bestDist = GH_INTERACT_DIST + 0.001;
    new cnt = gPlayerGreenhouseCount[playerid];
    for (new i = 0; i < cnt; i++)
    {
        new slot = gPlayerGreenhouses[playerid][i];
        new Float:d = GetPlayerDistanceFromPoint(playerid,
            gGreenhouse[slot][gh_x], gGreenhouse[slot][gh_y], gGreenhouse[slot][gh_z]);
        if (d < bestDist)
        {
            bestDist = d;
            bestSlot = slot;
        }
    }
    return bestSlot;
}

stock Greenhouse_OnGameModeInit()
{
    for (new i = 0; i < MAX_GREENHOUSES; i++) gGreenhouseUsed[i] = false;
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gPlayerGreenhouseCount[p] = 0;
        for (new s = 0; s < MAX_GREENHOUSES_PER_PLAYER; s++)
            gPlayerGreenhouses[p][s] = -1;
    }
    GH_CreateTable();

    if (gGreenhouseTimer == -1)
        gGreenhouseTimer = SetTimer("Greenhouse_Tick", GH_TIMER_INTERVAL, true);
}

stock Greenhouse_OnPlayerConnect(playerid)
{
    gPlayerGreenhouseCount[playerid] = 0;
    for (new s = 0; s < MAX_GREENHOUSES_PER_PLAYER; s++)
        gPlayerGreenhouses[playerid][s] = -1;

    GH_LoadForPlayer(playerid);
}

stock Greenhouse_OnPlayerDisconnect(playerid)
{
    new cnt = gPlayerGreenhouseCount[playerid];
    for (new i = 0; i < cnt; i++)
    {
        new slot = gPlayerGreenhouses[playerid][i];
        if (slot < 0 || slot >= MAX_GREENHOUSES) continue;
        if (!gGreenhouseUsed[slot]) continue;

        // persist progress so growth can resume next session
        GH_Save(slot);

        // tear down visuals
        GH_DestroyAllVisuals(slot);

        // free pool slot
        GH_FreeSlot(slot);
        gPlayerGreenhouses[playerid][i] = -1;
    }
    gPlayerGreenhouseCount[playerid] = 0;
}

forward Greenhouse_Tick();
public Greenhouse_Tick()
{
    new now = gettime();

    for (new playerid = 0; playerid < MAX_PLAYERS; playerid++)
    {
        if (gPlayerGreenhouseCount[playerid] == 0) continue;
        if (!IsPlayerConnected(playerid)) continue;

        new cnt = gPlayerGreenhouseCount[playerid];
        if (cnt > MAX_GREENHOUSES_PER_PLAYER)
        {
            cnt = MAX_GREENHOUSES_PER_PLAYER;
        }

        for (new i = 0; i < cnt; i++)
        {
            new slot = gPlayerGreenhouses[playerid][i];

            if (slot < 0 || slot >= MAX_GREENHOUSES)
            {
                continue;
            }
            if (!gGreenhouseUsed[slot])
            {
                continue;
            }

            new gh_st = gGreenhouse[slot][gh_state];
            new vstage = gGreenhouse[slot][gh_visual_stage];
            new ptime = gGreenhouse[slot][gh_planted_time];
           
            if (gh_st != GH_STATE_GROWING) continue;

            new total = gGreenhouse[slot][gh_upgraded] ? (GH_GROWTH_TIME / 2) : GH_GROWTH_TIME;
            new elapsed = now - ptime;
           
            if (elapsed >= total)
            {
                gGreenhouse[slot][gh_state] = GH_STATE_READY;
                GH_ApplyVisualStage(slot, GH_TOTAL_STAGES);
                GH_RefreshLabel(slot);
                GH_Save(slot);
            }
            else
            {
                new newStage = GH_GetTargetStage(slot);
                if (newStage != vstage)
                {
                    GH_ApplyVisualStage(slot, newStage);
                    GH_RefreshLabel(slot);
                }
                else if ((elapsed % 5) == 0)
                {
                    GH_RefreshLabel(slot);
                }
            }
        }
    }
    return 1;
}

CMD:createteplica(playerid)
{
    if (gPlayerGreenhouseCount[playerid] >= MAX_GREENHOUSES_PER_PLAYER)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] У вас уже максимум 5 теплиц.");
        return 1;
    }

    new slot = GH_AllocSlot();
    if (slot == -1)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Серверный пул теплиц переполнен.");
        return 1;
    }

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);

    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof(name));

    gGreenhouse[slot][gh_owner_id] = playerid;
    format(gGreenhouse[slot][gh_owner_name], MAX_PLAYER_NAME, "%s", name);
    gGreenhouse[slot][gh_x] = x;
    gGreenhouse[slot][gh_y] = y;
    gGreenhouse[slot][gh_z] = z;
    gGreenhouse[slot][gh_a] = a;
    gGreenhouse[slot][gh_state] = GH_STATE_EMPTY;
    gGreenhouse[slot][gh_upgraded] = false;
    gGreenhouse[slot][gh_planted_time] = 0;

    gPlayerGreenhouses[playerid][gPlayerGreenhouseCount[playerid]++] = slot;

    GH_CreateBaseAndLabel(slot);
    GH_Insert(slot);

    SendClientMessage(playerid, 0x80FF80FF, "[Теплицы] Теплица создана. Подойдите к ней и используйте /plant.");
    return 1;
}

CMD:plant(playerid)
{
    new slot = GH_FindNearestForPlayer(playerid);
    if (slot == -1)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Вы не находитесь рядом со своей теплицей.");
        return 1;
    }
    if (gGreenhouse[slot][gh_state] != GH_STATE_EMPTY)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Эта теплица уже используется.");
        return 1;
    }

    gGreenhouse[slot][gh_state] = GH_STATE_GROWING;
    gGreenhouse[slot][gh_planted_time] = gettime();
    gGreenhouse[slot][gh_visual_stage] = -1; 
    GH_ApplyVisualStage(slot, 0);
    GH_RefreshLabel(slot);
    GH_Save(slot);

    SendClientMessage(playerid, 0x80FF80FF, "[Теплицы] Помидоры посажены. Урожай созреет через 10 минут (5 минут с улучшением).");
    return 1;
}

CMD:harvest(playerid)
{
    new slot = GH_FindNearestForPlayer(playerid);
    if (slot == -1)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Вы не находитесь рядом со своей теплицей.");
        return 1;
    }
    if (gGreenhouse[slot][gh_state] != GH_STATE_READY)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] В этой теплице ещё нечего собирать.");
        return 1;
    }

    gGreenhouse[slot][gh_state] = GH_STATE_EMPTY;
    gGreenhouse[slot][gh_planted_time] = 0;
    GH_ApplyVisualStage(slot, 0);
    GH_RefreshLabel(slot);
    GH_Save(slot);

    SendClientMessage(playerid, 0x80FF80FF, "[Теплицы] Вы собрали ящик помидоров.");

    return 1;
}

CMD:upgrade(playerid)
{
    new slot = GH_FindNearestForPlayer(playerid);
    if (slot == -1)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Вы не находитесь рядом со своей теплицей.");
        return 1;
    }
    if (gGreenhouse[slot][gh_upgraded])
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Эта теплица уже улучшена.");
        return 1;
    }

    gGreenhouse[slot][gh_upgraded] = true;

    if (gGreenhouse[slot][gh_state] == GH_STATE_GROWING)
    {
        new now = gettime();
        new elapsed = now - gGreenhouse[slot][gh_planted_time];
        if (elapsed < 0) elapsed = 0;
        gGreenhouse[slot][gh_planted_time] = now - (elapsed / 2);
    }

    GH_RefreshLabel(slot);
    GH_Save(slot);
    SendClientMessage(playerid, 0x80FF80FF, "[Теплицы] Теплица улучшена — скорость роста x2.");
    return 1;
}

CMD:removeteplica(playerid)
{
    new slot = GH_FindNearestForPlayer(playerid);
    if (slot == -1)
    {
        SendClientMessage(playerid, 0xFF6060FF, "[Теплицы] Вы не находитесь рядом со своей теплицей.");
        return 1;
    }

    GH_Delete(slot);
    GH_DestroyAllVisuals(slot);
    GH_DetachFromPlayer(playerid, slot);
    GH_FreeSlot(slot);

    SendClientMessage(playerid, 0x80FF80FF, "[Теплицы] Теплица удалена.");
    return 1;
}

CMD:myteplicy(playerid)
{
    new cnt = gPlayerGreenhouseCount[playerid];
    new line[160];
    format(line, sizeof(line), "[Теплицы] У вас %d / %d теплиц:", cnt, MAX_GREENHOUSES_PER_PLAYER);
    SendClientMessage(playerid, 0xCCCCCCFF, line);

    for (new i = 0; i < cnt; i++)
    {
        new slot = gPlayerGreenhouses[playerid][i];
        new stateText[16];
        switch (gGreenhouse[slot][gh_state])
        {
            case GH_STATE_EMPTY:   format(stateText, sizeof(stateText), "Пусто");
            case GH_STATE_GROWING: format(stateText, sizeof(stateText), "Растёт %d%%", GH_GetGrowthPercent(slot));
            case GH_STATE_READY:   format(stateText, sizeof(stateText), "Готово");
        }
        format(line, sizeof(line), " - #%d  [%s]%s  на %.1f, %.1f, %.1f",
            gGreenhouse[slot][gh_db_id], stateText,
            gGreenhouse[slot][gh_upgraded] ? " (x2)" : "",
            gGreenhouse[slot][gh_x], gGreenhouse[slot][gh_y], gGreenhouse[slot][gh_z]);
        SendClientMessage(playerid, 0xAAAAAAFF, line);
    }
    return 1;
}
