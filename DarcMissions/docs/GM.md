# GM functionality
Some mod functionality is available for GM use. In order for this to work correctly, make sure you have ``admin`` permission in your server conf.

```
	"rcon": {
		"permission": "admin",
	},
```

## Drop entities on the map
From the entity browser, you can drop..
- Missions to the world. They will be started after a while. For details on how mission will be spawned, is described in the different mission type documentation.
- NonValidAreas to the world. They will be activated after a while and the icon disappears from the world.
- DarcChopper helicopters. The spawned helicopters will use the defined ``enemyFactions`` values. For example, if you have ``US`` as the enemy, all USSR choppers spawned with GM will be of US faction. This makes it possible to spawn helis with right enemies.

<img src="https://github.com/mokdevel/DarcMods/blob/main/pics/s_gm_entitylist.jpg" width=30% height=30%>

## Map information
Show information by clicking on a symbol
- Missions that are in ACTIVE state. Missions that are still spawning are not shown.
- NonValidAreas.

## Map functionality

### Mission markers
- Click on an icon, to get some intel about the mission
- Keep cursor on top of the icon and press delete-key. The mission will end and despawn.

### Non Valid Areas
These are shown as red circles on the map.
- Click on an icon, to get some intel about the area.
- Edit the size of a NonValidArea in GM view. Hover on top of the red circle on map. Hold Left Control and use scroll wheel to change size. 
  - Known issue: You need to re-press Left Control if you change the mouse wheel direction. 
- You can delete a NonValidArea in GM view. Hover on top of the red circle and press DELETE on keyboard.
- Once you leave the map view, the file is saved on the server folder.

<img src="https://github.com/mokdevel/DarcMods/blob/main/pics/s_gm_nva01.jpg" width=30% height=30%>

## Scenario properties - DarcMods tab
Some of the ``dc_missionConfig.json`` parameters can be changed while the game is running. Open ``Scenario properties`` in GM and select the ``DarcMods`` tab. The values are changed on the server.

| Setting | Parameter | Values |
| --- | --- | --- |
| Enemy Factions | ``enemyFactions`` | 0-10 per faction |
| Dynamic missions | ``missionDynamic.count`` | -1 - 50 |
| Delay between dynamic missions | ``missionDynamic.delayBetween`` | 0 - 30 min |
| Static missions | ``missionStatic.count`` | -1 - 50 |
| Delay between static missions | ``missionStatic.delayBetween`` | 0 - 30 min |

<img src="https://github.com/mokdevel/DarcMods/blob/main/pics/gm_scenarioproperties.jpg" width=30% height=30%>

### Enemy Factions
``Enemy Factions`` is a header row. It always shows ``Yes`` and can't be edited. Under it is a slider for each faction in the scenario, named ``Faction name (KEY)``, e.g. ``FIA (FIA)``.

The slider value is the weight of the faction: how many times the faction key is in ``enemyFactions``. The mission AI faction is picked randomly from the list, so a higher weight means more missions with that faction. For example:
- FIA 1, USSR 2 → ``["FIA", "USSR", "USSR"]``. 33% of missions with FIA, 66% with USSR.
- FIA 0, USSR 1 → ``["USSR"]``. All missions with USSR.

Notes
- At least one faction must have a weight above 0. If all are set to 0, the change is ignored and the old values are kept.
- Factions in ``enemyFactions`` that are not in the scenario (e.g., from a mod that is not loaded) are kept as they are.
- The change affects missions spawned after the change. Running missions are not changed.

Details on factions is here: [Factions](./MISSIONCONFIG.md#factions)

### Mission count
``Dynamic missions`` and ``Static missions`` set the maximum amount of missions. For more details on mission count, see: [Mission count](./MISSIONFRAME.md#mission-count)).
- Dynamic missions: the new maximum is used immediately. If you lower the count, running missions are not removed but new ones are not spawned until the count is below the maximum.
- Static missions: the static mission spawning is restarted with the new maximum, so raising the count spawns more static missions.

### Delay between missions
The delays are shown in minutes (0-30 min, 0.5 min steps) and saved in seconds.
- ``Delay between dynamic missions`` is the minimum time between dynamic mission spawns.
- ``Delay between static missions`` is the time between static mission spawns. 0 means as fast as possible (1 second).

The new delay is used for the next mission spawn. For details, see: [Mission type](./MISSIONCONFIG.md#mission-type)

### Saving
When you close ``Scenario properties`` with ``Confirm``, the changed values are applied and ``dc_missionConfig.json`` is saved on the server. The values are used also after a server restart. If you close with ``Cancel`` or nothing was changed, the file is not saved.
- The whole file is written again, so the formatting and the order of the values may change. The values themselves are kept.
- The order of ``enemyFactions`` follows the faction order of the scenario, e.g. ``["USSR", "FIA"]`` may be saved as ``["FIA", "USSR"]``. The weights stay the same.
