//SDRC_RplDeathMarkerComp.c

//------------------------------------------------------------------------------------------------
/*!
Replication component for death markers that only the dead player sees (visibility = PLAYER).

The server broadcasts the death position with the player ID. Only the client whose local player ID
matches creates the marker, and creates it as a LOCAL marker, so it is never synced to other players.

Attached to {6B1D4E8A2C7F9035}Prefabs/Helpers/RPLDeathMarkerHelper.et, which the server spawns in
SDRC_DeathMarker_BaseGameMode.InitDeathMarker(). The entity is not streamed so every client gets the RPC.
*/

[ComponentEditorProps(category: "GameScripted/DarcDeathMarker", description: "DarcDeathMarker owner-only marker component")]
class SDRC_RplDeathMarkerCompClass : ScriptComponentClass { }

//------------------------------------------------------------------------------------------------
class SDRC_RplDeathMarkerComp : ScriptComponent
{
	private static SDRC_RplDeathMarkerComp s_Instance;

	//Client side: the local marker currently shown for the local player
	private SCR_MapMarkerBase m_LocalMarker;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		s_Instance = this;
	}

	//------------------------------------------------------------------------------------------------
	/*!
	Return instance to component
	*/
	static SDRC_RplDeathMarkerComp GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	/*!
	Server: show a death marker only to the player who died.
	\param playerId Player that died
	\param pos Position of the death
	\param title Text shown with the marker
	\param lifetime Seconds the marker is shown. 0 = never removed.
	*/
	void ShowOwnerMarker(int playerId, vector pos, string title, int lifetime)
	{
		Rpc(RpcDo_ShowOwnerMarker, playerId, pos, title, lifetime);		//To clients
		RpcDo_ShowOwnerMarker(playerId, pos, title, lifetime);			//Listen server host / single player
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowOwnerMarker(int playerId, vector pos, string title, int lifetime)
	{
		//Only the dead player's own machine creates the marker. A dedicated server has no local player and returns here.
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
		{
			return;
		}

		SCR_MapMarkerManagerComponent mapMarkerMgr = SCR_MapMarkerManagerComponent.Cast(GetGame().GetGameMode().FindComponent(SCR_MapMarkerManagerComponent));
		if (!mapMarkerMgr)
		{
			SDRC_Log.Add("[SDRC_RplDeathMarkerComp:RpcDo_ShowOwnerMarker] SCR_MapMarkerManagerComponent not found.", LogLevel.ERROR);
			return;
		}

		//Replace the previous death marker
		RemoveLocalMarker();

		//NOTE: An empty text would show the default text of the marker type
		if (title == "")
		{
			title = " ";
		}

		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(typename.StringToEnum(SCR_EMapMarkerType, "DARC_MISSION"));
		marker.SetCustomText(title);
		marker.SetWorldPos(pos[0], pos[2]);
		marker.SetIconEntry(SDRC_EMissionIcon.ICON_DEATHMARKER_SMALL_MAP);
		marker.SetMarkerFactionFlags(0);
		mapMarkerMgr.InsertStaticMarker(marker, true);	//Local marker: not synced to anyone else
		m_LocalMarker = marker;

		GetGame().GetCallqueue().Remove(RemoveLocalMarker);
		if (lifetime > 0)
		{
			GetGame().GetCallqueue().CallLater(RemoveLocalMarker, lifetime * 1000, false);
		}

		SDRC_Log.Add("[SDRC_RplDeathMarkerComp:RpcDo_ShowOwnerMarker] Owner marker created for player " + playerId, LogLevel.DEBUG);
	}

	//------------------------------------------------------------------------------------------------
	/*!
	Client: remove the local death marker, if any.
	*/
	private void RemoveLocalMarker()
	{
		if (!m_LocalMarker)
		{
			return;
		}

		SCR_MapMarkerManagerComponent mapMarkerMgr = SCR_MapMarkerManagerComponent.Cast(GetGame().GetGameMode().FindComponent(SCR_MapMarkerManagerComponent));
		if (mapMarkerMgr)
		{
			mapMarkerMgr.RemoveStaticMarker(m_LocalMarker);
		}

		m_LocalMarker = null;
	}
}
