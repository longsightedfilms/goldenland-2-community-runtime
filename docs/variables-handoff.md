# Server.dll

## Функции

- FUN_14042464 → RegisterScriptApiFunctions
- FUN_14004a20 → SortedArray_FindKey (param_1 → key, param_2 → out_index)
- FUN_14005e78 → StringHashMap_Set
- FUN_14005834 → StringHashMap_HashKey
- FUN_14005F88 → StringHashMap_Init
- FUN_14004F64 → SortedArray_Init
- FUN_14005d94 → StringHashMap_Remove
- FUN_14006014 → StringHashMap_TryGetValue
- FUN_14007334 → StringHashMap_FindNode
- FUN_14001fd4 → StringHashMap_RemoveAndDestroyValue
- FUN_14002118 → Variable_GetType
- FUN_1400214c → Variable_Create
- FUN_14002248 → Variable_SetString
- FUN_140021CC → Variable_SetValue
- FUN_14002528 → VariableTable_DestroyContents
- FUN_1400258C → VariableTable_Destroy
- FUN_14001750 → VariableTable_Clear
- FUN_14005fe4 → StringHashMap_Destroy
- FUN_140059B4 → StringHashMap_Clear
- FUN_1400579c → Memory_FreeIfUnmanaged
- FUN_1406bf64 → Memory_Free
- FUN_1404c1a0 → BitSet_FindNextSetBit
- FUN_14003884 → Register_ConVars
- FUN_1404dbec → ObjectCollection_FindById
- FUN_14041320 → RS_PersonAddItem
- FUN_14041400 → RS_PersonRemoveItemToTrade
- FUN_1400e22c → InitializeActorsFromDefinitions
- FUN_14007FB0 → CharacterStat_ApplyModifiers
- FUN_1400C280 → CharacterStat_ClampCurrentToMaximum
- FUN_1400CA4C → CharacterStat_ArmorClass
- FUN_1400df94 → ClampInt
- FUN_1400a014 → CharacterStat_GetAPCostPerAttack
- FUN_1404cd28 → ObjectCollection_AddItem
- FUN_1404cae8 → ObjectCollection_RemoveItem
- FUN_1400c304 → CharacterStat_GetMaxHP
- FUN_1400c3b0 → CharacterStat_GetMaxEP
- FUN_1400c458 → CharacterStat_GetMaxAP
- FUN_1400cbc0 → Character_GetLevelFromExperience
- FUN_1400cc84 → CharacterStat_GetExperience
- FUN_14024af0 → Character_DebugPrintStats
- FUN_1404b1c0 → Inventory_GenerateFromTemplate
- FUN_140489ec → Inventory_GenerateSingle
- FUN_140471cc → Inventory_ResetParserState
- FUN_14047784 → Inventory_ParseTemplate
- FUN_1400d6e0 → CharacterStat_CalculateCompositeValue
- FUN_140182f4 → Character_UpdateDerivedStats
- FUN_14017528 → Character_RecalculateDerivedStats
- FUN_1400A870 → CharacterStat_GetCrushingResistance
- FUN_1400A6B4 → CharacterStat_GetPiercingResistance
- FUN_1400A4F8 → CharacterStat_GetHackingResistance
- FUN_1400d0a8 → CharacterStat_GetShadowResistance
- FUN_1400d130 → CharacterStat_GetNatureResistance
- FUN_1400d1b8 → CharacterStat_GetGodsResistance
- FUN_1400d240 → CharacterStat_GetElementalMagicResistance
- FUN_1400d2c8 → CharacterStat_GetLightResistance
- FUN_1400d350 → CharacterStat_GetDarkResistance
- FUN_1405b140 → CalendarDate_ToDayNumber
- FUN_1405b278 → CalendarDateTime_Subtract
- FUN_1405bc84 → Calendar_UpdateFromRealTime

## Глобальные переменные

- DAT_14088de0 → g_scriptApiNames
- DAT_14088ddc → g_scriptApiHandlers
- DAT_1408dae0 → g_weaponSkillAttackCostReduction (float)
- DAT_140925d4 → g_magicImmunityChanceReduction (float)
- DAT_1407fc64 → g_conVarAddon

## Известные поля структур

```c
struct StringHashMapNode {
    char *key;                    // +0x00
    void *value;                  // +0x04
    StringHashMapNode *next;      // +0x08
};

struct Variable {
    uint64_t value;       // +0x00
    int32_t type;         // +0x08
    char *string_value;   // +0x0C, используется при type == 3
};
```

## Структуры и типы

- this + 0x70 — накопленный опыт персонажа.
- this + 0xF8 — битовые флаги состояния, используемые в расчётах характеристик и стоимости атаки.
- this + 0x1504 — текущее значение AP в объекте персонажа.
- this + 0x38 в структуре, которую использует FUN_140182f4, — максимальное HP.
- this + 0x3C в той же структуре — максимальное EP.
- 0x140926E0 — коэффициент 0.085f для одного из проверенных боевых расчётов.
- FUN_14007FB0: применение модификаторов характеристики с проверкой условий, включая специальный режим выбора значения по максимальному модулю.
- FUN_14007FB0: она не только рассчитывает числовые модификаторы, но и работает с битовыми масками, вероятно отслеживая отдельные слоты или состояния эффектов.
- StringHashMap_HashKey - this + 8 как параметр сдвига, а не как размер таблицы напрямую

## Непроверенные гипотезы

- FUN_1400BB04 → CharacterStat_ChanceToHit (**требует проверки**)
- int __thiscall FUN_1400a870(param_1 → int characterId)
- int __thiscall FUN_1400a6b4(void *this,int characterId)

```c
        FUN_1400c88c(DAT_14088e00,characterId,&local_44,(int)&local_48);
        FUN_1400c704(DAT_14088e00,characterId,(int)&local_3c,(int)&local_40);
        FUN_1400c57c(DAT_14088e00,characterId,(int)&local_34,(int)local_38);
        iVar2 = (**(code **)(DAT_140891bc + 0xcc))();
        if (*(int *)(iVar2 + 0x48) != 0) {
          iVar2 = (**(code **)(DAT_140891bc + 0xcc))();
          (**(code **)(iVar2 + 0x48))
                    (s_Damage:_C:%d-%d,_P:%d-%d,_H:%d-%_1408fb54,local_44,local_48,local_3c,local_40
                     ,local_34);
        }
```
Это скорее всего функции расчета мин-макс урона дробящим, колющим и режущим
```c
  if (*(int *)(DAT_1407fc0c + 0x8c) == 0) {
    FUN_1406ad5a(local_5a8,(byte *)s_levels\single\%s\%s.sef_1408fecc,param_1);
  }
  else {
    FUN_1406ad5a(local_5a8,(byte *)s_levels\multiplayer\%s\%s.sef_1408feac,param_1);
  }
```
А это что-то связанное с кодом мультиплеера

- FUN_1400ccb8–FUN_1400d000 — вероятные расчёты магического иммунитета. (CharacterStat_GetMagicImmunity_*)
- FUN_1405b490 пока можно предварительно назвать TimeStruct_Compare — с пометкой, что семантика структуры ещё не подтверждена.
- FUN_140368d4 окончательно, но рабочее имя ObjectRegistry_Add уже хорошо подтверждено
- FUN_140222d0 — кандидат на имя Character_SetGridPosition (предлагаю, пока не переименовывай)
- FUN_14020cc4 - Character_RegisterOccupiedTiles (предлагаю, пока не переименовывай)

# Goldenland.exe

## Функции

- FUN_004203f4 → ItemClassSpecials_FindById
- FUN_00422398 → ItemClassSpecials_Constructor
- FUN_00408a00 → SDB_Load
- FUN_00408eb0 → SDB_Initialize
- FUN_00408808 → SDB_AddRecord
- FUN_00408f80 → SDB_AddRecordChecked
- FUN_00403044 → SDB_HashString
- FUN_00408778 → SDB_RemoveRecordById
- FUN_00408684 → SDB_FindNodeById
- FUN_0040844c → SDB_RemoveIndexEntry
- FUN_00408524 → SDB_FindIndexEntryById
- FUN_004085d8 → SDB_FindNodeByString
- FUN_004086e4 → SDB_RemoveRecordByString
- FUN_00408d44 → SDB_GetStringLengthById
- FUN_00408d7c → SDB_GetNextRecord
- FUN_00408f18 → SDB_Destroy
- FUN_00408ca8 → SDB_Clear
- FUN_0041fd20 → ItemClassSpecials_InitSpecIds
- FUN_0042016c → ItemClassSpecials_InitSpecFlags
- FUN_00420208 → ItemClassSpecials_InitItemTypes
- FUN_00403470 → SDB_GetRecordCount
- FUN_00408fa0 → SDB_ResetIterator
- FUN_00408fb8 → SDB_GetStringById
- FUN_00408e28 → SDB_CopyStringById
- FUN_00408e84 → SDB_GetIdByString
- FUN_004031c4 → SDB_FindNodeByStringSimple
- FUN_00408f64 → SDB_RemoveRecordByIdChecked
- FUN_00408c04 → SDB_GetRecordsAsArrays
- FUN_0042e344 → LoadRegistrySettings
- FUN_0041de24 → RegisterGameCommands
- FUN_0041e198 → Command_Restart
- FUN_0041d8b0 → Command_SingleStart
- FUN_00436834 → StringToInteger
- FUN_0043640e → StringToInt
- FUN_00439913 → ParseNumericLiteral
- FUN_0043dce5 → ParseFloatingPoint
- FUN_0043ef59 → UInt96_ShiftLeft1
- FUN_0043f454 → Extended80_Multiply
- FUN_0043f674 → Extended80_ScaleByPowerOf10
- FUN_0043f07b → Extended80_ToDecimalString
- FUN_0043d3ec → DoubleToExtended80
- FUN_0043d388 → DoubleToDecimalString
- FUN_00437e54 → FormatDoubleScientific
- FUN_00437f58 → FormatDoubleFixed
- FUN_00438036 → FormatDoubleGeneral
- FUN_004380d1 → FormatDoubleGeneralScientific
- FUN_004380f8 → FormatDoubleGeneralFixed
- FUN_00438dfc → CRT_FormatString
- FUN_004362b8 → CRT_Sprintf
- FUN_0043848e → CRT_Write
- FUN_00438676 → CRT_FlushStream
- FUN_00438379 → CRT_FlushBufferAndWriteChar

- UndefinedFunction_00408bbc - SDB_ReleaseResources (?)
- UndefinedFunction_0041e198 - RequestGameRestart (?)
- FUN_0043d11f - ConvertFloatFormat (?)
- FUN_0043efb4 → DecimalToExtended (?)
- FUN_00436613 → CRT_Printf (?)
- FUN_00436bec - CRT_Vsprintf (?)

## Глобальные переменные

- DAT_00469d54 → g_ItemClassSpecials
- PTR_LAB_004839b0 → ItemClassSpecials_VTable

## Известные поля структур

## Структуры и типы

```c
struct IndexEntry {
    uint32_t id;
    uint32_t hash;
};

struct Node {
    char *string;          // +0x00
    uint32_t id;           // +0x04
    Node *next;            // +0x08
};

struct SDB {
    void *vtable;          // +0x00
    uint32_t bucket_count; // +0x04
    uint32_t hash_shift;   // +0x08
    Node **buckets;        // +0x0C
    uint32_t iter_index;   // +0x10
    Node *iter_node;       // +0x14
    uint32_t record_count; // +0x18
    IndexEntry *index;     // +0x1C
};

struct UnknownCollection
{
    void *elements;       // массив элементов по 0x3C
    void *bitset_info;    // вспомогательная структура
    int capacity;         // param_1
    int unknown;
};

struct BitsetInfo
{
    void *bits;
    int element_count;
    int byte_count;
    int unknown;
};
```

## Непроверенные гипотезы

Но прежде чем туда идти, отмечу: общие поля +0x847 и +0x848 у клиента и сервера — уже полезная зацепка. Их стоит запомнить, не присваивая пока им значения вроде «сетевой буфер» или «состояние соединения».

# Client.dll

Пока не разобрано