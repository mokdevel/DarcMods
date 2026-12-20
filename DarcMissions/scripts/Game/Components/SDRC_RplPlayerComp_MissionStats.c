//SDRC_RplPlayerComp_MissionStats.c

//------------------------------------------------------------------------------------------------
/*!
Mission stats (SDRC_MissionStats) for the GM map view (SDRC_MapMissionStatsUI).
SDRC_MissionStats exists only on the server. A GM client asks for the stats and the server sends them
back to that client only. The server checks that the asking player has the Game Master role.

NOTE: SDRC_RplPlayerComp is in {}}Prefabs/Characters/DarcMissions/DefaultPlayerController.et
*/

//------------------------------------------------------------------------------------------------
//! Client copy of one SDRC_MissionStat
class SDRC_MissionStatView : Managed
{
	string id;
	SDRC_EMissionType type;
	SDRC_EMissionState state;
	SDRC_EMissionSuccess success;
}

//------------------------------------------------------------------------------------------------
modded class SDRC_RplPlayerComp
{
	protected const int MISSIONSTATS_MAX = 200;		//Max amount of stats sent. The newest ones are sent.

	//Client side copy of the stats. Filled in via RPL.
	protected ref array<ref SDRC_MissionStatView> m_aMissionStats = {};
	protected ref ScriptInvokerVoid m_OnMissionStatsReceived;

	//------------------------------------------------------------------------------------------------
	//! [Client] Stats received with the last RequestMissionStats()
	array<ref SDRC_MissionStatView> GetMissionStats()
	{
		return m_aMissionStats;
	}

	//------------------------------------------------------------------------------------------------
	//! [Client] Invoked when new stats have been received
	ScriptInvokerVoid GetOnMissionStatsReceived()
	{
		if (!m_OnMissionStatsReceived)
		{
			m_OnMissionStatsReceived = new ScriptInvokerVoid();
		}

		return m_OnMissionStatsReceived;
	}

	//------------------------------------------------------------------------------------------------
	//! [Client] Ask the server for the mission stats
	void RequestMissionStats()
	{
		//Hosting player (listen server / Workbench): run directly
		if (Replication.IsServer())
		{
			RpcAsk_MissionStats();
			return;
		}

		Rpc(RpcAsk_MissionStats);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_MissionStats()
	{
		PlayerController playerController = PlayerController.Cast(GetOwner());
		if (!playerController)
			return;

		int playerId = playerController.GetPlayerId();
		if (!GetGame().GetPlayerManager().HasPlayerRole(playerId, EPlayerRole.GAME_MASTER))
		{
			SDRC_Log.Add("[SDRC_RplPlayerComp:RpcAsk_MissionStats] Player " + playerId + " is not a GM. Ignored.", LogLevel.WARNING);
			return;
		}

		array<string> ids = {};
		array<int> types = {};
		array<int> states = {};
		array<int> successes = {};

		array<ref SDRC_MissionStat> stats = SDRC_MissionStats.GetAll();
		int first = stats.Count() - MISSIONSTATS_MAX;
		if (first < 0)
		{
			first = 0;
		}
		
		for (int i = first; i < stats.Count(); i++)
		{
			SDRC_MissionStat stat = stats[i];
			ids.Insert(stat.id);
			types.Insert(stat.type);
			states.Insert(stat.state);
			successes.Insert(stat.success);
		}

		SDRC_Log.Add("[SDRC_RplPlayerComp:RpcAsk_MissionStats] Sending " + ids.Count() + " mission stats to player " + playerId, LogLevel.DEBUG);
		//Hosting player's own controller: run directly
		if (playerController == GetGame().GetPlayerController())
		{
			RpcDo_MissionStats(ids, types, states, successes);
			return;
		}

		Rpc(RpcDo_MissionStats, ids, types, states, successes);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_MissionStats(array<string> ids, array<int> types, array<int> states, array<int> successes)
	{
		m_aMissionStats.Clear();

		int count = ids.Count();
		
		if (types.Count() < count)
		{
			count = types.Count();
		}
		
		if (states.Count() < count)
		{
			count = states.Count();
		}
		
		if (successes.Count() < count)
		{
			count = successes.Count();
		}
		
		for (int i = 0; i < count; i++)
		{
			SDRC_MissionStatView stat = new SDRC_MissionStatView();
			stat.id = ids[i];
			stat.type = types[i];
			stat.state = states[i];
			stat.success = successes[i];
			m_aMissionStats.Insert(stat);
		}

		if (m_OnMissionStatsReceived)
			m_OnMissionStatsReceived.Invoke();
	}
}
