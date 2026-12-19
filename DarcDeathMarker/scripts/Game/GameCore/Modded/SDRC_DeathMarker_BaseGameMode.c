//SDRC_DeathMarker_BaseGameMode.c

//------------------------------------------------------------------------------------------------

const string DC_CONFIG_FILE_DEATHMARKER = "dc_deathMarkerConfig.json";
const int DC_CONFIG_FILE_DEATHMARKER_JSONVER = 3;
const string DC_DEATHMARKER_ID_PREFIX = "DM_";
const ResourceName DC_DEATHMARKER_HELPER_PREFAB = "{6B1D4E8A2C7F9035}Prefabs/Helpers/RPLDeathMarkerHelper.et";

//------------------------------------------------------------------------------------------------
modded class SCR_BaseGameMode
{
	private ref SDRC_JsonApi2 m_JsonApi = null;
	private ref SDRC_DeathMarkerConfig m_DeathMarkerConfig = new SDRC_DeathMarkerConfig();
	private IEntity m_DeathMarkerHelperEntity;		//Replicated helper used for PLAYER visibility markers

	//------------------------------------------------------------------------------------------------
    override void OnGameModeStart()
    {
        super.OnGameModeStart();
		
		if (SDRC_Conf.SDRC_ENABLE_DARCDEATHMARKER)
		{
			SDRC_Log.Add("[SDRC_DeathMarker] Starting..", LogLevel.NORMAL);		
			SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:OnGameModeStart]", LogLevel.DEBUG);
	
			if (!SDRC_Conf.RELEASE)
			{
				SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode] SDRC_RELEASE not defined. This is a DEVELOPMENT build.", LogLevel.WARNING);
			}
			
			if (IsMaster())
			{			
				GetGame().GetCallqueue().CallLater(InitDeathMarker, 5000, false);
			}
		}
		else
		{
			SDRC_Log.Add("[SDRC_DeathMarker] Not started. Development build?", LogLevel.ERROR);
		}		
    }
			
	//------------------------------------------------------------------------------------------------
	private void InitDeathMarker()
	{
		if (SDRC_Conf.coreHasStarted)	//Wait for core to be available
		{		
			//Load config
			m_JsonApi = new SDRC_JsonApi2(DC_CONFIG_FILE_DEATHMARKER);	
			bool success = m_JsonApi.Load(m_DeathMarkerConfig, SDRC_DeathMarkerConfig.Cast(m_DeathMarkerConfig), DC_CONFIG_FILE_DEATHMARKER_JSONVER, safeUpdate: true);
			
			if (!success)
			{
				SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:InitDeathMarker] Error loading " + DC_CONFIG_FILE_DEATHMARKER + ". SDRC_DeathMarker not started.", LogLevel.ERROR);
				return;
			}

			SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:InitDeathMarker] Visibility: " + SCR_Enum.GetEnumName(SDRC_EDeathMarkerVisibility, m_DeathMarkerConfig.visibility), LogLevel.NORMAL);
			
			if (m_DeathMarkerConfig.visibility == SDRC_EDeathMarkerVisibility.PLAYER)
			{
				CreateDeathMarkerHelper();
			}
		}
		else
		{
			GetGame().GetCallqueue().CallLater(InitDeathMarker, 2000, false);	
			SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:InitDeathMarker] Core not running. Waiting...", LogLevel.DEBUG);
		}
	}
	
	//------------------------------------------------------------------------------------------------
	/*!
	Spawn the replicated helper entity that sends owner-only markers to clients. Server only.
	*/
	private void CreateDeathMarkerHelper()
	{
		Resource resource = Resource.Load(DC_DEATHMARKER_HELPER_PREFAB);
		if (!resource.IsValid())
		{
			SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:CreateDeathMarkerHelper] Failed to load " + DC_DEATHMARKER_HELPER_PREFAB + ". PLAYER visibility markers will not be shown.", LogLevel.ERROR);
			return;
		}

		m_DeathMarkerHelperEntity = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld());
		SDRC_SpawnHelper.SetPersistence(m_DeathMarkerHelperEntity, false);
		
		SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:CreateDeathMarkerHelper] PLAYER visibility marker helper created.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerKilled(int playerId, IEntity playerEntity, IEntity killerEntity, notnull Instigator killer)
	{
		if (SDRC_Conf.SDRC_ENABLE_DARCDEATHMARKER && m_DeathMarkerConfig)
		{
			string playername = SDRC_PlayerHelper.GetPlayerName(playerId);
			
			if (playername != "")
			{
				switch (m_DeathMarkerConfig.visibility)
				{
					case SDRC_EDeathMarkerVisibility.NONE:
					{
						//No marker
						break;
					}

					case SDRC_EDeathMarkerVisibility.PLAYER:
					{
						//Only the player who died sees the marker. Created as a local marker on that player's machine.
						SDRC_RplDeathMarkerComp ownerComp = SDRC_RplDeathMarkerComp.GetInstance();
						if (ownerComp)
						{
							ownerComp.ShowOwnerMarker(playerId, playerEntity.GetOrigin(), playername, m_DeathMarkerConfig.markerLifeTime);
						}
						else
						{
							SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:OnPlayerKilled] SDRC_RplDeathMarkerComp not found. Player marker not shown.", LogLevel.ERROR);
						}
						break;
					}

					case SDRC_EDeathMarkerVisibility.EVERYONE:
					case SDRC_EDeathMarkerVisibility.FACTION:
					{
						Faction faction = null;				//null = visible for everyone
						if (m_DeathMarkerConfig.visibility == SDRC_EDeathMarkerVisibility.FACTION)
						{
							faction = SDRC_PlayerHelper.GetPlayerFaction(playerEntity);
							if (!faction)
							{
								faction = SDRC_PlayerHelper.GetPlayerFaction(playerId);
							}
							if (!faction)
							{
								SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:OnPlayerKilled] No faction found for " + playername + ". Marker is visible to everyone.", LogLevel.WARNING);
							}
						}

						//Marker id is based on the player ID so that players with the same name do not replace each other's markers
						string markerId = DC_DEATHMARKER_ID_PREFIX + playerId;
						SDRC_MapMarkerHelper.DeleteMarker(markerId, true);
						SDRC_MapMarkerHelper.CreateMapMarker(playerEntity.GetOrigin(), SDRC_EMissionIcon.ICON_DEATHMARKER_SMALL_MAP, markerId, playername, m_DeathMarkerConfig.markerLifeTime, faction: faction);
						break;
					}
				}

				SDRC_Log.Add("[SDRC_DeathMarker_BaseGameMode:OnPlayerKilled] Player died: " + playername, LogLevel.DEBUG);        				
			}			
		}
		
		super.OnPlayerKilled(playerId, playerEntity, killerEntity, killer);		
	}
};
