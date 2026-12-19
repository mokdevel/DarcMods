//Helpers SDRC_DeathMarkerConfig.c

// For readable jsons, use https://jsonformatter.org
// NOTE: View .json in Notepad++ - press Ctrl+Alt+Shift+J

//------------------------------------------------------------------------------------------------
//! Who can see a player's death marker. Stored in the json as the number.
enum SDRC_EDeathMarkerVisibility
{
	NONE = 0,		//0: No death marker is created
	EVERYONE = 1,	//1: Everyone sees the marker
	FACTION = 2,	//2: Only players in the same faction as the dead player
	PLAYER = 3		//3: Only the player who died
}

//------------------------------------------------------------------------------------------------
class SDRC_DeathMarkerConfig : SDRC_Config
{
	int version = 1;
	string author = "darc";
	string comment = "";
	//Spawner specific
	int markerLifeTime;				//(seconds) The lifetime of the marker since the player died.
	SDRC_EDeathMarkerVisibility visibility;	//Who sees the marker: 0 = NONE, 1 = EVERYONE, 2 = FACTION, 3 = PLAYER
	
	//------------------------------------------------------------------------------------------------
	override bool DoSave(SaveContainerContext saveContext, Class T)
	{
		SDRC_DeathMarkerConfig data = SDRC_DeathMarkerConfig.Cast(T);
		return saveContext.WriteValue("", data);
	}		

	//------------------------------------------------------------------------------------------------

	override void SetDefaults()
	{		
		super.SetDefaults();	

		#ifdef SDRC_RELEASE
			markerLifeTime = 900;
			visibility = SDRC_EDeathMarkerVisibility.EVERYONE;
		#endif
		#ifndef SDRC_RELEASE
			markerLifeTime = 20;
			visibility = SDRC_EDeathMarkerVisibility.FACTION;
		#endif
	}	
}
